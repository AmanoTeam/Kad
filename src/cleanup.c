#include <curl/curl.h>

#include <event2/event.h>

#include "cleanup.h"
#include "http.h"
#include "ssl.h"
#include "transferdata.h"
#include "buffer.h"

void transferdata_close(transferdata_t* const data) {

	if (data == NULL) {
		return;
	}

	curl_slist_free_all(data->headers);

	if (data->event != NULL) {
		event_del(data->event);
		event_free(data->event);

		data->event = NULL;
	}

	ssl_close(&data->context);

	if (data->fd > 0) {
		evutil_closesocket(data->fd);
	}

	http_object_free(&data->request);
	buffer_free(&data->buffer);
	buffer_free(&data->in);
	buffer_free(&data->out);
	buffer_free(&data->ws_pending);

	free(data->hostname);

	free(data);

}
