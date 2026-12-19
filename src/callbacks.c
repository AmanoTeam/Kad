#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>

#include <curl/curl.h>
#include <event2/util.h>

#include "callbacks.h"
#include "client.h"
#include "constants.h"
#include "transferdata.h"
#include "errors.h"

size_t read_callback(char* dest, size_t size, size_t nmemb, void* userp) {

	transferdata_t* const data = (transferdata_t*) userp;

	size_t buffered = 0;

	const size_t requested = size * nmemb;

	int status = (data->flags & TD_CHUNKED_REQUEST) != 0;

	if (!status && data->remaining == 0) {
		return 0;
	}

	if (data->request.body.size > 0) {
		buffered = data->request.body.size;

		if (buffered > requested) {
			buffered = requested;
		}

		if (!status && buffered > data->remaining) {
			buffered = data->remaining;
		}

		memcpy(dest, data->request.body.content, buffered);

		data->retryable = false;

		memmove(data->request.body.content, data->request.body.content + buffered, data->request.body.size - buffered);
		data->request.body.size -= buffered;

		if (!status) {
			data->remaining -= buffered;
		}

		return buffered;
	}

	if (status && (data->flags & TD_CHUNKED_REQUEST_DONE) != 0) {
		return 0;
	}

	/* the rest of the request body has not been received yet; pause the
	   transfer until the client sends more data */

	data->flags |= TD_PAUSE_UP;

	return CURL_READFUNC_PAUSE;

}

size_t read_callback_empty(char* dest, size_t size, size_t nmemb, void* userp) {

	(void) dest;
	(void) size;
	(void) nmemb;
	(void) userp;

	return 0;

}

size_t write_callback(char* ptr, size_t size, size_t nmemb, void* userp) {

	transferdata_t* const data = (transferdata_t*) userp;

	const size_t chunk_size = size * nmemb;

	data->retryable = false;

	if ((data->flags & TD_CHUNKED_RESPONSE) != 0) {
		if (client_write_chunked(data, ptr, chunk_size) != 0) {
			return CURL_WRITEFUNC_ERROR;
		}
	} else if (client_write(data, ptr, chunk_size) != 0) {
		return CURL_WRITEFUNC_ERROR;
	}

	return chunk_size;

}

static int check_skip_header(
	const http_object_t* const response,
	const http_header_t* const header,
	const int chunked
) {

	const http_header_t* item = NULL;
	const http_header_t* subitem = NULL;

	/* cURL already performs content decoding, so there is no need for these headers */
	if (evutil_ascii_strcasecmp(header->key, "Content-Encoding") == 0) {
		return 1;
	}

	if (evutil_ascii_strcasecmp(header->key, "Transfer-Encoding") == 0) {
		return 1;
	}

	if (evutil_ascii_strcasecmp(header->key, "Connection") == 0) {
		return 1;
	}

	if (chunked && evutil_ascii_strcasecmp(header->key, "Trailer") == 0) {
		return 1;
	}

	/* This header will report an incorrect value for compressed/chunked responses, so let's just remove it */
	if (evutil_ascii_strcasecmp(header->key, "Content-Length") != 0) {
		return 0;
	}

	if (chunked || (response->status >= 100 && response->status < 200 && response->status != 101) || response->status == 204) {
		return 1;
	}

	item = http_headers_get(&response->headers, "Transfer-Encoding");

	if (item != NULL && strcmp(item->value, "chunked") == 0) {
		return 1;
	}

	subitem = http_headers_get(&response->headers, "Content-Encoding");

	return subitem != NULL;

}

size_t header_callback(char* buffer, size_t size, size_t nitems, void* userdata) {

	transferdata_t* const data = (transferdata_t*) userdata;

	http_object_t response = {0};

	int status = 0;

	const char* http_version = NULL;

	const http_header_t* header = NULL;

	const char* connection = NULL;

	char* line = NULL;
	char* start = NULL;

	unsigned char ch;

	size_t index = 0;

	size_t length = nitems * size;

	int code = 0;
	int chunked = 0;

	const size_t slength = data->buffer.slength + length;

	char* const resized = realloc(data->buffer.s, slength + 1);

	if (resized == NULL) {
		status = -1;
		goto end;
	}

	data->buffer.s = resized;

	memcpy(data->buffer.s + data->buffer.slength, buffer, length);

	data->buffer.s[slength] = '\0';
	data->buffer.slength = slength;

	length = strlen(CRLFCRLF);

	if (data->buffer.slength <= length || memcmp(data->buffer.s + (data->buffer.slength - length), CRLFCRLF, length) != 0) {
		goto end;
	}

	http_object_init(&response, HTTP_RESPONSE);

	code = http_object_parse(&response, data->buffer.s, data->buffer.slength);

	if (code != KADERR_SUCCESS) {
		status = -1;
		goto end;
	}

	if (response.status == 101 && (data->flags & TD_WEBSOCKET) == 0) {
		data->flags &= ~TD_KEEP_ALIVE;
	}

	chunked = (data->flags & TD_KEEP_ALIVE) != 0 &&
		!(response.status == 101 && (data->flags & TD_WEBSOCKET) != 0) &&
		data->request.method != HEAD &&
		response.status != 204 && response.status != 304 && response.status != 205 &&
		!(response.status >= 100 && response.status < 200 && response.status != 101);

	http_version = http_version_stringify(HTTP11);

	line = curl_maprintf("%s%s%s %i %s", PROTOCOL_NAME, SLASH, http_version, response.status, CRLF);

	if (line == NULL) {
		status = -1;
		goto end;
	}

	length = strlen(line);

	data->retryable = false;

	if (client_write(data, line, length) != 0) {
		status = -1;
		goto end;
	}

	free(line);
	line = NULL;

	/* the upstream's Connection header is stripped below, so the
	   connection policy is set explicitly here. A websocket upgrade
	   keeps the connection alive instead */

	if (response.status == 101 && (data->flags & TD_WEBSOCKET) != 0) {
		if (client_write(data, "Connection: upgrade\r\n", 21) != 0) {
			status = -1;
			goto end;
		}

		data->flags |= TD_WS_ESTABLISHED;
	} else if (!(response.status >= 100 && response.status < 200 && response.status != 101)) {
		connection = ((data->flags & TD_KEEP_ALIVE) != 0) ? "Connection: keep-alive\r\n" : "Connection: close\r\n";

		if (client_write(data, connection, strlen(connection)) != 0) {
			status = -1;
			goto end;
		}
	}

	if (chunked) {
		if (client_write(data, "Transfer-Encoding: chunked\r\n", 28) != 0) {
			status = -1;
			goto end;
		}

		data->flags |= TD_CHUNKED_RESPONSE;
	}

	for (index = 0; index < response.headers.offset; index++) {
		header = &response.headers.items[index];

		if (check_skip_header(&response, header, chunked) != 0) {
			continue;
		}

		line = curl_maprintf("%s%s%s%s", header->key, HEADER_SEPARATOR, header->value, CRLF);

		if (line == NULL) {
			status = -1;
			goto end;
		}

		if (response.version >= HTTP2) {
			length = strlen(header->key);
			ch = line[0];

			*line = (char) toupper(ch);

			for (start = line; start < line + length; start++) {
				if (*start != '-') {
					continue;
				}

				ch = start[1];

				start[1] = (char) toupper(ch);
			}
		}

		length = strlen(line);

		if (client_write(data, line, length) != 0) {
			status = -1;
			goto end;
		}

		free(line);
		line = NULL;
	}

	length = strlen(CRLF);

	if (client_write(data, CRLF, length) != 0) {
		status = -1;
		goto end;
	}

	buffer_free(&data->buffer);

	end:;

	free(line);

	http_object_free(&response);

	if (status != 0) {
		return CURL_WRITEFUNC_ERROR;
	}

	return nitems * size;

}
