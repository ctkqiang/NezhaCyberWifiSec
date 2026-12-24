#ifndef NEZHA_PLATFORM_ESP32S3_H
#define NEZHA_PLATFORM_ESP32S3_H

#include "nz_control.h"
#include "nz_radio.h"

#if defined(ESP_PLATFORM) || defined(NEZHA_PLATFORM_ESP32S3)

#include <esp_err.h>
#include <esp_event.h>
#include <esp_log.h>
#include <esp_netif.h>
#include <esp_system.h>
#include <esp_wifi.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <nvs_flash.h>

#endif

void esp32s3_wifi_init(void);
nz_result_t nz_esp32s3_radio_init(nz_radio_t *output);
nz_result_t nz_esp32s3_console_init(nz_control_transport_t *transport);
size_t nz_esp32s3_console_read(uint8_t *buffer, size_t capacity);
nz_result_t nz_esp32s3_portal_init(void);
void nz_esp32s3_portal_poll(void);

#endif
