cmake_minimum_required(VERSION 3.22 FATAL_ERROR)

project(
	Kad
	VERSION 0.3
	DESCRIPTION "Kad is a simple HTTP proxy server that forwards all requests through curl-impersonate"
	HOMEPAGE_URL "https://github.com/AmanoTeam/Kad"
	LANGUAGES C CXX
)

option(KAD_LTO "Turn on compiler link-time optimizations" OFF)
option(KAD_UNICODE "Enable Unicode support for Windows builds" ON)
option(KAD_ASAN "Build with AddressSanitizer" OFF)
option(KAD_PROFILE "Build with gprof instrumentation (-pg)" OFF)
option(KAD_LIBRARY "Build the project as a shared library" OFF)

set(CMAKE_POLICY_DEFAULT_CMP0048 NEW)
set(CMAKE_POLICY_DEFAULT_CMP0069 NEW)
set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)
set(CMAKE_POLICY_DEFAULT_CMP0126 NEW)

add_compile_options(
	-ffunction-sections
	-fdata-sections
	-fno-stack-protector
	-fno-ident
	-fcf-protection=none
	-fvisibility=hidden
	-fno-semantic-interposition
	-fno-plt
	-fno-math-errno
	-fno-trapping-math
	-fmerge-all-constants
)

if (NOT WIN32 AND NOT APPLE)
	add_compile_options(
		"$<$<COMPILE_LANGUAGE:C>:-fno-unwind-tables>"
		"$<$<COMPILE_LANGUAGE:C>:-fno-asynchronous-unwind-tables>"
	)
endif()

if (APPLE)
	add_link_options(
		"SHELL:-Xlinker -dead_strip"
		"SHELL:-Xlinker -x"
	)
else()
	add_link_options(
		"SHELL:-Xlinker --gc-sections"
		"SHELL:-Xlinker --strip-all"
		"SHELL:-Xlinker --build-id=none"
	)
endif()

find_program(KAD_GOLD_LINKER ld.gold)
if (NOT CMAKE_CROSSCOMPILING AND KAD_GOLD_LINKER AND CMAKE_C_COMPILER_ID STREQUAL "GNU")
	add_link_options(
		-fuse-ld=gold
		"SHELL:-Xlinker --icf=safe"
	)
	if (CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_SYSTEM_PROCESSOR MATCHES "x86_64|AMD64")
		add_link_options(-no-pie)
	endif()
endif()

set(CMAKE_POSITION_INDEPENDENT_CODE ON)

set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")

set(CURL_SOURCE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/submodules/curl")
set(BORINGSSL_SOURCE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/submodules/boringssl")
set(NGTCP2_SOURCE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/submodules/ngtcp2")
set(NGHTTP2_SOURCE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/submodules/nghttp2")
set(NGHTTP3_SOURCE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/submodules/nghttp3")
set(ZLIB_SOURCE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/submodules/zlib")
set(BROTLI_SOURCE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/submodules/brotli")
set(CARES_SOURCE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/submodules/c-ares")
set(CURL_IMPERSONATE_SOURCE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/submodules/curl-impersonate")
set(PICOHTTPPARSER_SOURCE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/submodules/picohttpparser")
set(ZSTD_SOURCE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/submodules/zstd")
set(LIBEVENT_SOURCE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/submodules/libevent")
set(UNBOUND_SOURCE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/submodules/unbound")
set(WHEREAMI_SOURCE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/submodules/whereami")
set(JEMALLOC_SOURCE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/submodules/jemalloc")

set(
	INCLUDE_DIRECTORIES
	"${CMAKE_CURRENT_SOURCE_DIR}/src"
	"${BORINGSSL_SOURCE_DIRECTORY}/include"
	"${PICOHTTPPARSER_SOURCE_DIRECTORY}"
	"${CARES_SOURCE_DIRECTORY}/include"
	"${CMAKE_CURRENT_BINARY_DIR}/submodules/c-ares"
	"${WHEREAMI_SOURCE_DIRECTORY}/src"
)

set(
	KAD_SOURCE_FILES
	"${CMAKE_CURRENT_SOURCE_DIR}/src/buffer.c"
	"${CMAKE_CURRENT_SOURCE_DIR}/src/errors.c"
	"${CMAKE_CURRENT_SOURCE_DIR}/src/systemerror.c"
	"${CMAKE_CURRENT_SOURCE_DIR}/src/resources.c"
	"${CMAKE_CURRENT_SOURCE_DIR}/src/ssl.c"
	"${CMAKE_CURRENT_SOURCE_DIR}/src/callbacks.c"
	"${CMAKE_CURRENT_SOURCE_DIR}/src/http.c"
	"${CMAKE_CURRENT_SOURCE_DIR}/src/cleanup.c"
	"${CMAKE_CURRENT_SOURCE_DIR}/src/main.c"
	"${CMAKE_CURRENT_SOURCE_DIR}/src/argparse.c"
	"${CMAKE_CURRENT_SOURCE_DIR}/src/logging.c"
	"${CMAKE_CURRENT_SOURCE_DIR}/src/fs/fstream.c"
	"${CMAKE_CURRENT_SOURCE_DIR}/src/fs/getexec.c"
	"${CMAKE_CURRENT_SOURCE_DIR}/src/fs/absrel.c"
	"${CMAKE_CURRENT_SOURCE_DIR}/src/fs/exists.c"
	"${CMAKE_CURRENT_SOURCE_DIR}/src/sslcerts.c"
	"${CMAKE_CURRENT_SOURCE_DIR}/src/unboundshim.c"
	"${WHEREAMI_SOURCE_DIRECTORY}/src/whereami.c"
	"${PICOHTTPPARSER_SOURCE_DIRECTORY}/picohttpparser.c"
)

set(
	KAD_JNI_SOURCE_FILES
	"${CMAKE_CURRENT_SOURCE_DIR}/src/kad-jni.c"
)

if (NOT WIN32)
	list(APPEND KAD_SOURCE_FILES "${CMAKE_CURRENT_SOURCE_DIR}/src/strdupshim.c")
endif()

set(
	TARGETS
	kad
	libcurl_static
	zlib-ng
	crypto
	ssl
	ngtcp2_static
	nghttp2_static
	nghttp3_static
	libzstd_static
	brotlidec
	c-ares
)

set(
	CURL_LIBRARY_DEPENDENCIES
	zlib-ng
	crypto
	ssl
	nghttp2_static
	ngtcp2_static
	ngtcp2_crypto_boringssl_static
	nghttp3_static
	brotlidec
	libzstd_static
	c-ares
)

# curl
set(PICKY_COMPILER OFF)
set(BUILD_CURL_EXE OFF)
set(BUILD_EXAMPLES OFF)
set(HTTP_ONLY ON)
set(ENABLE_THREADED_RESOLVER OFF)
set(CURL_USE_OPENSSL ON)
set(USE_NGHTTP2 ON)
set(USE_NGTCP2 ON)
set(USE_ECH ON)
set(CURL_BROTLI ON)
set(CURL_ZSTD ON)
set(ENABLE_ARES ON)
set(CURL_USE_LIBPSL OFF)
set(CURL_DISABLE_AWS ON)
set(CURL_DISABLE_BINDLOCAL ON)
set(CURL_DISABLE_CRYPTO_AUTH ON)
set(CURL_DISABLE_DICT ON)
set(CURL_DISABLE_DIGEST_AUTH ON)
set(CURL_DISABLE_FILE ON)
set(CURL_DISABLE_FTP ON)
set(CURL_DISABLE_GETOPTIONS ON)
set(CURL_DISABLE_GOPHER ON)
set(CURL_DISABLE_HEADERS_API ON)
set(CURL_DISABLE_HSTS ON)
set(CURL_DISABLE_HTTP_AUTH ON)
set(CURL_DISABLE_HTTPSIG ON)
set(CURL_DISABLE_IMAP ON)
set(CURL_DISABLE_IPFS ON)
set(CURL_DISABLE_KERBEROS_AUTH ON)
set(CURL_DISABLE_LDAP ON)
set(CURL_DISABLE_LDAPS ON)
set(CURL_DISABLE_MIME ON)
set(CURL_DISABLE_FORM_API ON)
set(CURL_DISABLE_MQTT ON)
set(CURL_DISABLE_NEGOTIATE_AUTH ON)
set(CURL_DISABLE_NETRC ON)
set(CURL_DISABLE_PARSEDATE ON)
set(CURL_DISABLE_POP3 ON)
set(CURL_DISABLE_PROGRESS_METER ON)
set(CURL_DISABLE_RTSP ON)
set(CURL_DISABLE_SHA512_256 ON)
set(CURL_DISABLE_SMTP ON)
set(CURL_DISABLE_SOCKETPAIR ON)
set(CURL_DISABLE_TELNET ON)
set(CURL_DISABLE_TFTP ON)
set(CURL_DISABLE_TYPECHECK ON)
set(CURL_DROP_UNUSED ON)
set(USE_LIBIDN2 OFF)
set(ENABLE_UNIX_SOCKETS OFF)
set(CURL_USE_LIBSSH2 OFF)
set(CURL_CA_BUNDLE "none")
set(CURL_CA_PATH "none")
set(CURL_WERROR OFF)
set(HAVE_BORINGSSL ON)
set(HAVE_SSL_SET_QUIC_TLS_CBS ON)
set(HAVE_SSL_SET1_ECH_CONFIG_LIST ON)

if (WIN32)
	set(ENABLE_UNICODE ON)
	set(OPENSSL_NO_ASM ON)
endif()

add_compile_definitions(NGHTTP2_STATICLIB NGTCP2_STATICLIB NGHTTP3_STATICLIB)

# nghttp2
set(ENABLE_LIB_ONLY ON CACHE BOOL "")

# ngtcp2
set(ENABLE_OPENSSL OFF)
set(ENABLE_BORINGSSL ON)
set(ENABLE_STATIC_LIB ON)

# zstd
set(ZSTD_BUILD_PROGRAMS OFF)
set(ZSTD_BUILD_TESTS OFF)
set(ZSTD_BUILD_STATIC ON)
set(ZSTD_BUILD_SHARED OFF)
set(ZSTD_BUILD_COMPRESSION OFF)
set(ZSTD_BUILD_DICTBUILDER OFF)

# BoringSSL
set(BUILD_SHARED_LIBS OFF)
set(BUILD_STATIC_LIBS ON)
set(ENABLE_SHARED_LIB OFF)
set(CARES_SHARED OFF)
set(CARES_STATIC ON)
set(CARES_STATIC_PIC OFF)
set(CARES_BUILD_TOOLS OFF)
set(BROTLI_BUILD_TOOLS OFF)

if (CMAKE_SYSTEM_PROCESSOR MATCHES "^i[3-6]86$")
	add_compile_options("$<$<COMPILE_LANGUAGE:C,CXX>:-msse2>")
endif()

# zlib-ng
set(ZLIB_COMPAT ON)
set(BUILD_TESTING OFF)

# libevent
set(EVENT__LIBRARY_TYPE STATIC)
set(EVENT__DISABLE_OPENSSL ON)
set(EVENT__DISABLE_MBEDTLS ON)
set(EVENT__DISABLE_THREAD_SUPPORT ON)
set(EVENT__DISABLE_BENCHMARK ON)
set(EVENT__DISABLE_SAMPLES ON)
set(EVENT__DISABLE_TESTS ON)
set(EVENT__DISABLE_REGRESS ON)

file(LOCK "${CMAKE_CURRENT_SOURCE_DIR}/lock")

execute_process(
	COMMAND git submodule update --init --depth=1
	WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
	COMMAND_ERROR_IS_FATAL ANY
)

execute_process(
	COMMAND git submodule update --init --depth=1 --recursive
		submodules/ngtcp2
		submodules/nghttp3
	WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
	COMMAND_ERROR_IS_FATAL ANY
)

file(READ "${NGTCP2_SOURCE_DIRECTORY}/CMakeLists.txt" FILE_CONTENTS)
string(REPLACE "(check" "(check_v1" FILE_CONTENTS "${FILE_CONTENTS}")
file(WRITE "${NGTCP2_SOURCE_DIRECTORY}/CMakeLists.txt" "${FILE_CONTENTS}")

file(READ "${NGHTTP3_SOURCE_DIRECTORY}/CMakeLists.txt" FILE_CONTENTS)
string(REPLACE "(check" "(check_v2" FILE_CONTENTS "${FILE_CONTENTS}")
file(WRITE "${NGHTTP3_SOURCE_DIRECTORY}/CMakeLists.txt" "${FILE_CONTENTS}")

file(READ "${NGHTTP2_SOURCE_DIRECTORY}/lib/CMakeLists.txt" FILE_CONTENTS)
string(REPLACE "add_library(nghttp2 ALIAS \${LIB_SELECTED})" "" FILE_CONTENTS "${FILE_CONTENTS}")
file(WRITE "${NGHTTP2_SOURCE_DIRECTORY}/lib/CMakeLists.txt" "${FILE_CONTENTS}")

file(READ "${CURL_SOURCE_DIRECTORY}/CMakeLists.txt" FILE_CONTENTS)
string(REPLACE "set(CURL_DISABLE_WEBSOCKETS ON)" "set(CURL_DISABLE_WEBSOCKETS OFF)" FILE_CONTENTS "${FILE_CONTENTS}")
file(WRITE "${CURL_SOURCE_DIRECTORY}/CMakeLists.txt" "${FILE_CONTENTS}")

if (NOT EXISTS "${CURL_SOURCE_DIRECTORY}/.patched")
	message("-- Patching cURL")

	execute_process(
		COMMAND patch
		--directory=${CURL_SOURCE_DIRECTORY}
		--strip=1
		--input=${CMAKE_CURRENT_SOURCE_DIR}/patches/curl.patch
		COMMAND_ERROR_IS_FATAL ANY
	)
	
	execute_process(
		COMMAND patch
		--directory=${CURL_SOURCE_DIRECTORY}
		--strip=1
		--input=${CMAKE_CURRENT_SOURCE_DIR}/patches/curl-chrome131-android.patch
		COMMAND_ERROR_IS_FATAL ANY
	)
	
	execute_process(
		COMMAND patch
		--directory=${CURL_SOURCE_DIRECTORY}
		--strip=1
		--input=${CMAKE_CURRENT_SOURCE_DIR}/patches/http3.patch
		COMMAND_ERROR_IS_FATAL ANY
	)
	
	file(WRITE "${CURL_SOURCE_DIRECTORY}/.patched" "")
endif()

if (NOT EXISTS "${BORINGSSL_SOURCE_DIRECTORY}/.patched")
	message("-- Patching BoringSSL")

	execute_process(
		COMMAND patch
		--directory=${BORINGSSL_SOURCE_DIRECTORY}
		--strip=1
		--input=${CURL_IMPERSONATE_SOURCE_DIRECTORY}/patches/boringssl.patch
		COMMAND_ERROR_IS_FATAL ANY
	)

	file(WRITE "${BORINGSSL_SOURCE_DIRECTORY}/.patched" "")
endif()

if (NOT EXISTS "${NGTCP2_SOURCE_DIRECTORY}/.patched")
	message("-- Patching ngtcp2")

	execute_process(
		COMMAND patch
		--directory=${NGTCP2_SOURCE_DIRECTORY}
		--strip=1
		--input=${CURL_IMPERSONATE_SOURCE_DIRECTORY}/patches/ngtcp2.patch
		COMMAND_ERROR_IS_FATAL ANY
	)
	
	file(WRITE "${NGTCP2_SOURCE_DIRECTORY}/.patched" "")
endif()

if (NOT EXISTS "${NGHTTP3_SOURCE_DIRECTORY}/.patched")
	message("-- Patching nghttp3")

	execute_process(
		COMMAND patch
		--directory=${NGHTTP3_SOURCE_DIRECTORY}
		--strip=1
		--input=${CURL_IMPERSONATE_SOURCE_DIRECTORY}/patches/nghttp3.patch
		COMMAND_ERROR_IS_FATAL ANY
	)

	file(WRITE "${NGHTTP3_SOURCE_DIRECTORY}/.patched" "")
endif()

if (NOT EXISTS "${CARES_SOURCE_DIRECTORY}/.patched")
	message("-- Patching c-ares")

	execute_process(
		COMMAND patch
		--directory=${CARES_SOURCE_DIRECTORY}
		--strip=1
		--input=${CMAKE_CURRENT_SOURCE_DIR}/patches/0001-hosts-skip-parsing-hosts-file.patch
		COMMAND_ERROR_IS_FATAL ANY
	)

	file(WRITE "${CARES_SOURCE_DIRECTORY}/.patched" "")
endif()

if (NOT EXISTS "${PICOHTTPPARSER_SOURCE_DIRECTORY}/.patched")
	message("-- Patching picohttpparser")

	execute_process(
		COMMAND patch
		--directory=${PICOHTTPPARSER_SOURCE_DIRECTORY}
		--strip=1
		--input=${CMAKE_CURRENT_SOURCE_DIR}/patches/picohttpparser.patch
		COMMAND_ERROR_IS_FATAL ANY
	)

	file(WRITE "${PICOHTTPPARSER_SOURCE_DIRECTORY}/.patched" "")
endif()

file(LOCK "${CMAKE_CURRENT_SOURCE_DIR}/lock" RELEASE)

if (CMAKE_C_COMPILER_ID STREQUAL "GNU")
	add_compile_options($<$<COMPILE_LANGUAGE:C,CXX>:$<$<CONFIG:Release>:-fipa-pta>>)
	add_link_options($<$<CONFIG:Release>:-fipa-pta>)
endif()

set(OPENSSL_INCLUDE_DIR "${BORINGSSL_SOURCE_DIRECTORY}/include")

set(OPENSSL_CRYPTO_LIBRARY "${CMAKE_LIBRARY_OUTPUT_DIRECTORY}/${CMAKE_STATIC_LIBRARY_PREFIX}crypto${CMAKE_STATIC_LIBRARY_SUFFIX}")
set(OPENSSL_SSL_LIBRARY "${CMAKE_LIBRARY_OUTPUT_DIRECTORY}/${CMAKE_STATIC_LIBRARY_PREFIX}ssl${CMAKE_STATIC_LIBRARY_SUFFIX}")

file(WRITE "${OPENSSL_SSL_LIBRARY}" "")
file(WRITE "${OPENSSL_CRYPTO_LIBRARY}" "")

set(OPENSSL_INCLUDE_DIR "${BORINGSSL_SOURCE_DIRECTORY}/include" CACHE FILEPATH "BoringSSL include directory")
set(OPENSSL_CRYPTO_LIBRARY "${OPENSSL_CRYPTO_LIBRARY}" CACHE FILEPATH "BoringSSL crypto library")
set(OPENSSL_SSL_LIBRARY "${OPENSSL_SSL_LIBRARY}" CACHE FILEPATH "BoringSSL ssl library")
set(LIB_EAY "${OPENSSL_CRYPTO_LIBRARY}" CACHE FILEPATH "BoringSSL crypto library")
set(SSL_EAY "${OPENSSL_SSL_LIBRARY}" CACHE FILEPATH "BoringSSL ssl library")

set(
	NGHTTP2_INCLUDE_DIR
	"${NGHTTP2_SOURCE_DIRECTORY}/lib/includes"
	"${CMAKE_CURRENT_BINARY_DIR}/submodules/nghttp2/lib/includes"
)

set(NGHTTP2_LIBRARY "${CMAKE_LIBRARY_OUTPUT_DIRECTORY}/${CMAKE_STATIC_LIBRARY_PREFIX}nghttp2${CMAKE_STATIC_LIBRARY_SUFFIX}")

set(
	ZLIB_INCLUDE_DIR
	"${ZLIB_SOURCE_DIRECTORY}"
	"${CMAKE_CURRENT_BINARY_DIR}/submodules/zlib"
)

set(ZLIB_LIBRARY "${CMAKE_LIBRARY_OUTPUT_DIRECTORY}/${CMAKE_STATIC_LIBRARY_PREFIX}z${CMAKE_STATIC_LIBRARY_SUFFIX}")

set(BROTLI_INCLUDE_DIR "${BROTLI_SOURCE_DIRECTORY}/c/include")

set(BROTLICOMMON_LIBRARY "${CMAKE_LIBRARY_OUTPUT_DIRECTORY}/${CMAKE_STATIC_LIBRARY_PREFIX}brotlicommon${CMAKE_STATIC_LIBRARY_SUFFIX}")
set(BROTLIDEC_LIBRARY "${CMAKE_LIBRARY_OUTPUT_DIRECTORY}/${CMAKE_STATIC_LIBRARY_PREFIX}brotlidec${CMAKE_STATIC_LIBRARY_SUFFIX}")

set(
	ZSTD_INCLUDE_DIR
	"${ZSTD_SOURCE_DIRECTORY}/lib"
)

set(ZSTD_LIBRARY "${CMAKE_LIBRARY_OUTPUT_DIRECTORY}/${CMAKE_STATIC_LIBRARY_PREFIX}zstd${CMAKE_STATIC_LIBRARY_SUFFIX}")

set(
	CARES_INCLUDE_DIR
	"${CARES_SOURCE_DIRECTORY}/include"
	"${CMAKE_CURRENT_BINARY_DIR}/submodules/c-ares"
)

set(CARES_LIBRARY "${CMAKE_LIBRARY_OUTPUT_DIRECTORY}/${CMAKE_STATIC_LIBRARY_PREFIX}cares${CMAKE_STATIC_LIBRARY_SUFFIX}")

set(BORINGSSL_LIBRARIES "${OPENSSL_SSL_LIBRARY};${OPENSSL_CRYPTO_LIBRARY}")
set(BORINGSSL_INCLUDE_DIR "${OPENSSL_INCLUDE_DIR}")

set(
	NGTCP2_INCLUDE_DIR
	"${NGTCP2_SOURCE_DIRECTORY}/lib/includes"
	"${CMAKE_CURRENT_BINARY_DIR}/submodules/ngtcp2/lib/includes"
	"${NGTCP2_SOURCE_DIRECTORY}/crypto/includes"
)

set(NGTCP2_LIBRARY "${CMAKE_LIBRARY_OUTPUT_DIRECTORY}/${CMAKE_STATIC_LIBRARY_PREFIX}ngtcp2${CMAKE_STATIC_LIBRARY_SUFFIX}")

set(NGTCP2_CRYPTO_BORINGSSL_LIBRARY "${CMAKE_ARCHIVE_OUTPUT_DIRECTORY}/${CMAKE_STATIC_LIBRARY_PREFIX}ngtcp2_crypto_boringssl${CMAKE_STATIC_LIBRARY_SUFFIX}")

set(
	NGHTTP3_INCLUDE_DIR
	"${NGHTTP3_SOURCE_DIRECTORY}/lib/includes"
	"${CMAKE_CURRENT_BINARY_DIR}/submodules/nghttp3/lib/includes"
)

set(NGHTTP3_LIBRARY "${CMAKE_LIBRARY_OUTPUT_DIRECTORY}/${CMAKE_STATIC_LIBRARY_PREFIX}nghttp3${CMAKE_STATIC_LIBRARY_SUFFIX}")

file(WRITE "${NGTCP2_LIBRARY}" "")
file(WRITE "${NGTCP2_CRYPTO_BORINGSSL_LIBRARY}" "")
file(WRITE "${NGHTTP3_LIBRARY}" "")
file(WRITE "${ZSTD_LIBRARY}" "")

file(MAKE_DIRECTORY
	"${CMAKE_CURRENT_BINARY_DIR}/submodules/zlib"
	"${CMAKE_CURRENT_BINARY_DIR}/submodules/nghttp2/lib/includes"
	"${CMAKE_CURRENT_BINARY_DIR}/submodules/c-ares"
	"${CMAKE_CURRENT_BINARY_DIR}/submodules/nghttp3/lib/includes"
	"${CMAKE_CURRENT_BINARY_DIR}/submodules/ngtcp2/lib/includes"
)

add_subdirectory(
	"${CURL_SOURCE_DIRECTORY}"
	"${CMAKE_CURRENT_BINARY_DIR}/submodules/curl"
	EXCLUDE_FROM_ALL
)

add_subdirectory(
	"${ZLIB_SOURCE_DIRECTORY}"
	"${CMAKE_CURRENT_BINARY_DIR}/submodules/zlib"
	EXCLUDE_FROM_ALL
)

add_subdirectory(
	"${BORINGSSL_SOURCE_DIRECTORY}"
	"${CMAKE_CURRENT_BINARY_DIR}/submodules/boringssl"
	EXCLUDE_FROM_ALL
)

if (CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
	target_compile_options(
		ssl
		PRIVATE
		-Wno-error=stringop-overflow
	)
	target_compile_options(
		crypto
		PRIVATE
		-Wno-error=stringop-overflow
	)
endif()

add_subdirectory(
	"${NGHTTP2_SOURCE_DIRECTORY}"
	"${CMAKE_CURRENT_BINARY_DIR}/submodules/nghttp2"
	EXCLUDE_FROM_ALL
)

add_subdirectory(
	"${NGTCP2_SOURCE_DIRECTORY}"
	"${CMAKE_CURRENT_BINARY_DIR}/submodules/ngtcp2"
	EXCLUDE_FROM_ALL
)

add_subdirectory(
	"${NGHTTP3_SOURCE_DIRECTORY}"
	"${CMAKE_CURRENT_BINARY_DIR}/submodules/nghttp3"
	EXCLUDE_FROM_ALL
)

add_subdirectory(
	"${BROTLI_SOURCE_DIRECTORY}"
	"${CMAKE_CURRENT_BINARY_DIR}/submodules/brotli"
	EXCLUDE_FROM_ALL
)

add_subdirectory(
	"${CARES_SOURCE_DIRECTORY}"
	"${CMAKE_CURRENT_BINARY_DIR}/submodules/c-ares"
	EXCLUDE_FROM_ALL
)

add_subdirectory(
	"${ZSTD_SOURCE_DIRECTORY}/build/cmake"
	"${CMAKE_CURRENT_BINARY_DIR}/submodules/zstd"
	EXCLUDE_FROM_ALL
)

add_subdirectory(
	"${LIBEVENT_SOURCE_DIRECTORY}"
	"${CMAKE_CURRENT_BINARY_DIR}/submodules/libevent"
	EXCLUDE_FROM_ALL
)

file(REMOVE "${OPENSSL_SSL_LIBRARY}")
file(REMOVE "${OPENSSL_CRYPTO_LIBRARY}")

file(REMOVE "${NGTCP2_LIBRARY}")
file(REMOVE "${NGTCP2_CRYPTO_BORINGSSL_LIBRARY}")

file(REMOVE "${NGHTTP3_LIBRARY}")

file(REMOVE "${ZSTD_LIBRARY}")

foreach(target ${CURL_LIBRARY_DEPENDENCIES})
	add_custom_command(
		OUTPUT ${target}
		COMMAND ${CMAKE_COMMAND} --build ./ --target ${target}
	)

	add_custom_target(
		"ensure_${target}" ALL DEPENDS ${target}
	)

	add_dependencies(
		libcurl_static
		"ensure_${target}"
	)
endforeach()

include_directories(${INCLUDE_DIRECTORIES})

if (KAD_LIBRARY)
	add_library(
		kad
		SHARED
		${KAD_SOURCE_FILES}
		${KAD_JNI_SOURCE_FILES}
	)
	
	target_compile_definitions(
		kad
		PRIVATE
		KAD_LIBRARY
	)
	
	if (NOT WIN32 AND NOT APPLE)
		target_link_options(
			kad
			PRIVATE
			"-Xlinker"
			"--version-script=${CMAKE_CURRENT_SOURCE_DIR}/src/version_script.map"
		)
	endif()
	
	if (NOT ANDROID AND DEFINED ENV{JAVA_HOME})
		set(KAD_JNI_PLATFORM "linux")
		
		if (CMAKE_SYSTEM_NAME STREQUAL "Darwin")
			set(KAD_JNI_PLATFORM "darwin")
		elseif (CMAKE_SYSTEM_NAME STREQUAL "Windows")
			set(KAD_JNI_PLATFORM "win32")
		endif()
		
		target_include_directories(
			kad
			PRIVATE
			"$ENV{JAVA_HOME}/include"
			"$ENV{JAVA_HOME}/include/${KAD_JNI_PLATFORM}"
		)
	endif()
else()
	add_executable(
		kad
		${KAD_SOURCE_FILES}
	)
endif()

set_target_properties(
	kad
	PROPERTIES
	LINKER_LANGUAGE CXX
)

include(CheckCSourceCompiles)

check_c_source_compiles(
	"#include <features.h>
	#if !defined(__linux__) || defined(__GLIBC__) || defined(__UCLIBC__) || defined(__BIONIC__)
		#error \"not musl\"
	#endif
	int main(void) {
		return 0;
	}"
	KAD_MUSL
)

if (WIN32 OR KAD_MUSL)
	target_link_options(
		kad
		PRIVATE
		-static
	)
elseif (NOT (APPLE AND CMAKE_CXX_COMPILER_ID MATCHES "Clang"))
	target_link_options(
		kad
		PRIVATE
		-static-libstdc++ -static-libgcc
	)
endif()

set(UNBOUND_BUILD_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/unbound-build")
set(UNBOUND_STAGING_DIRECTORY "${UNBOUND_BUILD_DIRECTORY}/staging")

if (NOT EXISTS "${UNBOUND_SOURCE_DIRECTORY}/.boringssl-patched")
	message("-- Patching unbound for BoringSSL")
	
	execute_process(
		COMMAND patch
		--directory=${UNBOUND_SOURCE_DIRECTORY}
		--strip=1
		--input=${CMAKE_CURRENT_SOURCE_DIR}/patches/unbound-boringssl.patch
		COMMAND_ERROR_IS_FATAL ANY
	)
	
	file(WRITE "${UNBOUND_SOURCE_DIRECTORY}/.boringssl-patched" "")
endif()

file(READ "${UNBOUND_SOURCE_DIRECTORY}/configure" UNBOUND_CONFIGURE_SOURCE)

string(
	REPLACE
	"\tas_fn_error $? \"Could not find libexpat, expat.h\" \"$LINENO\" 5"
	"\ttrue"
	UNBOUND_CONFIGURE_SOURCE
	"${UNBOUND_CONFIGURE_SOURCE}"
)

file(WRITE "${UNBOUND_SOURCE_DIRECTORY}/configure" "${UNBOUND_CONFIGURE_SOURCE}")

set(UNBOUND_LIBRARY "${UNBOUND_BUILD_DIRECTORY}/.libs/${CMAKE_STATIC_LIBRARY_PREFIX}unbound${CMAKE_STATIC_LIBRARY_SUFFIX}")

execute_process(
	COMMAND "${CMAKE_C_COMPILER}" -dumpmachine
	OUTPUT_VARIABLE CMAKE_HOST
	OUTPUT_STRIP_TRAILING_WHITESPACE
	COMMAND_ERROR_IS_FATAL ANY
)

execute_process(
	COMMAND cc -dumpmachine
	OUTPUT_VARIABLE CMAKE_BUILD
	OUTPUT_STRIP_TRAILING_WHITESPACE
	COMMAND_ERROR_IS_FATAL ANY
)

if (CMAKE_SYSTEM_NAME STREQUAL "Android")
	if (ANDROID_ABI STREQUAL "armeabi-v7a")
		set(CMAKE_HOST "arm-linux-androideabi")
	elseif (ANDROID_ABI STREQUAL "x86")
		set(CMAKE_HOST "i686-linux-android")
	elseif (ANDROID_ABI STREQUAL "x86_64")
		set(CMAKE_HOST "x86_64-linux-android")
	else()
		set(CMAKE_HOST "aarch64-linux-android")
	endif()
endif()

set(UNBOUND_CC_EXTRA "")

if (CMAKE_SYSTEM_NAME STREQUAL "Android")
	if (CMAKE_C_COMPILER_ID MATCHES "Clang")
		set(UNBOUND_CC_EXTRA "--target=${CMAKE_C_COMPILER_TARGET} --sysroot=${CMAKE_SYSROOT}")
	endif()
endif()

if (CMAKE_C_COMPILER_ID MATCHES "Clang")
	set(UNBOUND_PROBE_LIBS "-lcrypto -lc++")
else()
	set(UNBOUND_PROBE_LIBS "-lcrypto -lstdc++")
endif()

set(UNBOUND_PROBE_LIBS "${UNBOUND_PROBE_LIBS} -pthread")

set(
	UNBOUND_CONFIGURE_FLAGS
	"--host=${CMAKE_HOST}"
	"--build=${CMAKE_BUILD}"
	"--with-ssl=${UNBOUND_STAGING_DIRECTORY}/ssl"
	"--with-libevent=${UNBOUND_STAGING_DIRECTORY}/libevent"
	"--without-pthreads"
	"--enable-event-api"
	"--disable-shared"
	"--enable-static"
	"--disable-flto"
	"--disable-gost"
)

file(MAKE_DIRECTORY "${UNBOUND_BUILD_DIRECTORY}")

if (WIN32)
	set(UNBOUND_CFLAGS_EXTRA "-DWIN32_LEAN_AND_MEAN -DNOCRYPT -DNOMINMAX")
	set(UNBOUND_EXTRA_ENV "ac_cv_header_netioapi_h=no")
endif()

set(
	UNBOUND_ENV
	"CC=${CMAKE_C_COMPILER} ${UNBOUND_CC_EXTRA}"
	"CFLAGS=${CMAKE_C_FLAGS} -O3 -fPIC ${UNBOUND_CFLAGS_EXTRA}"
	"CPPFLAGS=-I${CMAKE_CURRENT_BINARY_DIR}/submodules/libevent/include"
	"LDFLAGS=-L${UNBOUND_STAGING_DIRECTORY}/ssl/lib"
	"LIBS=${UNBOUND_PROBE_LIBS}"
	${UNBOUND_EXTRA_ENV}
)

add_custom_command(
	OUTPUT
		"${UNBOUND_BUILD_DIRECTORY}/Makefile"
	COMMAND "${CMAKE_COMMAND}" -E make_directory
		"${UNBOUND_STAGING_DIRECTORY}/ssl/lib"
		"${UNBOUND_STAGING_DIRECTORY}/libevent/lib"
	COMMAND "${CMAKE_COMMAND}" -E rm -f
		"${UNBOUND_STAGING_DIRECTORY}/ssl/include"
		"${UNBOUND_STAGING_DIRECTORY}/ssl/lib/${CMAKE_STATIC_LIBRARY_PREFIX}ssl${CMAKE_STATIC_LIBRARY_SUFFIX}"
		"${UNBOUND_STAGING_DIRECTORY}/ssl/lib/${CMAKE_STATIC_LIBRARY_PREFIX}crypto${CMAKE_STATIC_LIBRARY_SUFFIX}"
		"${UNBOUND_STAGING_DIRECTORY}/libevent/include"
		"${UNBOUND_STAGING_DIRECTORY}/libevent/lib/${CMAKE_STATIC_LIBRARY_PREFIX}event${CMAKE_STATIC_LIBRARY_SUFFIX}"
	COMMAND "${CMAKE_COMMAND}" -E create_symlink
		"${BORINGSSL_SOURCE_DIRECTORY}/include"
		"${UNBOUND_STAGING_DIRECTORY}/ssl/include"
	COMMAND "${CMAKE_COMMAND}" -E create_symlink
		"$<TARGET_FILE:ssl>"
		"${UNBOUND_STAGING_DIRECTORY}/ssl/lib/${CMAKE_STATIC_LIBRARY_PREFIX}ssl${CMAKE_STATIC_LIBRARY_SUFFIX}"
	COMMAND "${CMAKE_COMMAND}" -E create_symlink
		"$<TARGET_FILE:crypto>"
		"${UNBOUND_STAGING_DIRECTORY}/ssl/lib/${CMAKE_STATIC_LIBRARY_PREFIX}crypto${CMAKE_STATIC_LIBRARY_SUFFIX}"
	COMMAND "${CMAKE_COMMAND}" -E create_symlink
		"${LIBEVENT_SOURCE_DIRECTORY}/include"
		"${UNBOUND_STAGING_DIRECTORY}/libevent/include"
	COMMAND "${CMAKE_COMMAND}" -E create_symlink
		"$<TARGET_FILE:event_core_static>"
		"${UNBOUND_STAGING_DIRECTORY}/libevent/lib/${CMAKE_STATIC_LIBRARY_PREFIX}event${CMAKE_STATIC_LIBRARY_SUFFIX}"
	COMMAND "${CMAKE_COMMAND}" -E env
		${UNBOUND_ENV}
		"${UNBOUND_SOURCE_DIRECTORY}/configure"
		${UNBOUND_CONFIGURE_FLAGS}
	WORKING_DIRECTORY
		"${UNBOUND_BUILD_DIRECTORY}"
	DEPENDS
		ssl
		crypto
		event_core_static
	COMMENT
		"-- Configuring unbound"
	VERBATIM
)

add_custom_command(
	OUTPUT "${UNBOUND_LIBRARY}"
	COMMAND make lib
	WORKING_DIRECTORY "${UNBOUND_BUILD_DIRECTORY}"
	DEPENDS "${UNBOUND_BUILD_DIRECTORY}/Makefile"
	COMMENT "-- Building unbound"
	VERBATIM
)

add_custom_target(
	unbound
	ALL
	DEPENDS "${UNBOUND_LIBRARY}"
)

add_dependencies(kad unbound)

target_include_directories(
	kad
	PRIVATE
	"${UNBOUND_SOURCE_DIRECTORY}/libunbound"
)

target_link_libraries(
	kad
	PRIVATE
	"${UNBOUND_LIBRARY}"
)

if (NOT WIN32)
	set(JEMALLOC_BUILD_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/jemalloc-build")

	set(JEMALLOC_CC_EXTRA "")

	if (CMAKE_SYSTEM_NAME STREQUAL "Android")
		if (CMAKE_C_COMPILER_ID MATCHES "Clang")
			set(JEMALLOC_CC_EXTRA "--target=${CMAKE_C_COMPILER_TARGET} --sysroot=${CMAKE_SYSROOT}")
		endif()
	endif()

	set(
		JEMALLOC_CONFIGURE_ENV
		"CC=${CMAKE_C_COMPILER} ${JEMALLOC_CC_EXTRA}"
		"CFLAGS=${CMAKE_C_FLAGS} -fvisibility=default"
	)

	file(MAKE_DIRECTORY "${JEMALLOC_BUILD_DIRECTORY}")

	add_custom_command(
		OUTPUT "${JEMALLOC_SOURCE_DIRECTORY}/configure"		
		COMMAND autoconf
		WORKING_DIRECTORY "${JEMALLOC_SOURCE_DIRECTORY}"
		COMMENT "-- Generating jemalloc configure"
		VERBATIM
	)

	set(
		JEMALLOC_CONFIGURE_FLAGS
		"--host=${CMAKE_HOST}"
		"--build=${CMAKE_BUILD}"
		"--with-jemalloc-prefix="
		"--enable-static"
		"--disable-shared"
		"--disable-cxx"
		"--disable-stats"
		"--disable-fill"
		"--disable-user-config"
	)

	if (CMAKE_SYSTEM_NAME STREQUAL "Darwin")
		set(JEMALLOC_CONFIGURE_FLAGS ${JEMALLOC_CONFIGURE_FLAGS} --with-lg-page=14)
	endif()

	add_custom_command(
		OUTPUT "${JEMALLOC_BUILD_DIRECTORY}/Makefile"
		COMMAND "${CMAKE_COMMAND}" -E make_directory
			"${JEMALLOC_BUILD_DIRECTORY}"
		COMMAND
			"${CMAKE_COMMAND}" -E env
			${JEMALLOC_CONFIGURE_ENV}
			"${JEMALLOC_SOURCE_DIRECTORY}/configure"
			${JEMALLOC_CONFIGURE_FLAGS}
		WORKING_DIRECTORY "${JEMALLOC_BUILD_DIRECTORY}"
		DEPENDS "${JEMALLOC_SOURCE_DIRECTORY}/configure"
		COMMENT "-- Configuring jemalloc"
		VERBATIM
	)

	set(JEMALLOC_LIBRARY "${JEMALLOC_BUILD_DIRECTORY}/lib/${CMAKE_STATIC_LIBRARY_PREFIX}jemalloc${CMAKE_STATIC_LIBRARY_SUFFIX}")

	add_custom_command(
		OUTPUT "${JEMALLOC_LIBRARY}"
		COMMAND make
		WORKING_DIRECTORY "${JEMALLOC_BUILD_DIRECTORY}"
		DEPENDS "${JEMALLOC_BUILD_DIRECTORY}/Makefile"
		COMMENT "-- Building jemalloc"
		VERBATIM
	)

	add_custom_target(
		jemalloc
		ALL
		DEPENDS "${JEMALLOC_LIBRARY}"
	)

	add_dependencies(kad jemalloc)

	target_link_libraries(
		kad
		PRIVATE
		"${JEMALLOC_LIBRARY}"
	)
endif()

if (WIN32)
	target_compile_definitions(
		kad
		PRIVATE
		WIN32_LEAN_AND_MEAN
		NOCRYPT
		NOMINMAX
	)
endif()

if (WIN32 AND KAD_UNICODE)
	target_sources(
		kad
		PRIVATE
		"${CMAKE_CURRENT_SOURCE_DIR}/src/wio.c"
	)
	
	target_compile_definitions(
		kad
		PRIVATE
		UNICODE _UNICODE
	)
	
	target_link_options(
		kad
		BEFORE
		PRIVATE
		-municode
	)
endif()

if (KAD_LTO)
	set(KAD_HAS_LTO OFF)

	include(CheckIPOSupported)
	check_ipo_supported(RESULT KAD_HAS_LTO LANGUAGES C)

	if (KAD_HAS_LTO)
		set_target_properties(
			${TARGETS}
			PROPERTIES
			INTERPROCEDURAL_OPTIMIZATION TRUE
		)
	endif()
endif()

if (KAD_ASAN)
	target_compile_options(
		kad
		PRIVATE
		-fsanitize=address
		-fno-omit-frame-pointer
		-g
	)
	
	target_link_options(
		kad
		PRIVATE
		-fsanitize=address
	)
endif()

if (KAD_PROFILE)
	target_compile_options(
		kad
		PRIVATE
		-pg
		-O2
		-fno-omit-frame-pointer
	)
	
	target_link_options(
		kad
		PRIVATE
		-pg
	)
	
	if (NOT KAD_LIBRARY)
		target_link_options(
			kad
			PRIVATE
			-no-pie
		)
	endif()
endif()

target_compile_definitions(
	kad
	PRIVATE
	_GNU_SOURCE
)

find_package(Threads REQUIRED)

target_link_libraries(
	kad
	PRIVATE
	Threads::Threads
	ssl
	crypto
	libcurl_static
	event_core_static
	c-ares
)

if (WIN32)
	target_link_libraries(
		kad
		PRIVATE
		ws2_32
	)
endif()

if (ANDROID)
	target_link_libraries(
		kad
		PRIVATE
		log
	)
endif()

install(
	TARGETS kad
	RUNTIME DESTINATION bin
)

install(
	FILES "${CMAKE_CURRENT_SOURCE_DIR}/submodules/cabundle/pem/cert.pem"
	DESTINATION etc/tls
	RENAME cert.pem
)
