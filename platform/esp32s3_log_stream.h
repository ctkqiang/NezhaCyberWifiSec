#ifndef NEZHA_PLATFORM_ESP32S3_LOG_STREAM_H
#define NEZHA_PLATFORM_ESP32S3_LOG_STREAM_H

#include <esp_http_server.h>

void nz_esp32s3_log_stream_init(void);
void nz_esp32s3_log_stream_attach(httpd_handle_t server);

#endif
