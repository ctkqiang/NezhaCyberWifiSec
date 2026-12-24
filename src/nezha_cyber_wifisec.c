#include "nezha_cyber_wifisec.h"

#if defined(ESP_PLATFORM)

#include "esp32s3.h"
#include "esp32s3_log_stream.h"
#include "led.h"
#include "nz_control.h"
#include "nz_engine.h"
#include "nz_lab_allowlist.h"
#include "nz_telemetry.h"

#include <esp_timer.h>
#include <string.h>

static const char *TAG = "NezhaWifiSec";

static nz_engine_t s_engine;
static nz_control_t s_control;
static nz_telemetry_t s_telemetry;
static nz_radio_t s_radio;
static nz_control_transport_t s_control_transport;
static bool s_ready;
static bool s_legacy_ready;

void nezha_wifisec_init(void) {
    const nz_radio_t *radio = NULL;
    nz_control_transport_t transport = {0};
    nz_result_t result;
    static const uint8_t initial_status[] = "status\n";
    bool console_ready = false;
    bool portal_ready = false;

    nz_esp32s3_log_stream_init();
    s_ready = false;
    s_legacy_ready = false;
    nz_led_init();
    nz_led_set_mode(NZ_LED_MODE_IDLE);

    result = nz_esp32s3_console_init(&transport);
    if (result == NZ_OK) {
        s_control_transport = transport;
        nz_telemetry_init(&s_telemetry, s_control_transport.write, s_control_transport.user);
        console_ready = true;
    } else {
        ESP_LOGE(TAG, "控制串口初始化失败: %s", nz_result_text(result));
    }

    if (NEZHA_ENABLE_LAB != 0) {
        result = nz_esp32s3_radio_init(&s_radio);
        if (result != NZ_OK) {
            ESP_LOGE(TAG, "Wi-Fi 驱动初始化失败: %s", nz_result_text(result));
        } else {
            radio = &s_radio;
            result = nz_esp32s3_portal_init();
            if (result == NZ_OK) {
                portal_ready = true;
                ESP_LOGI(TAG,
                         "Wi-Fi 门户已启动: SSID=%s，地址=http://%s",
                         NZ_PORTAL_SSID,
                         NZ_PORTAL_IP_ADDRESS);
            } else {
                ESP_LOGE(TAG, "Wi-Fi 门户初始化失败: %s", nz_result_text(result));
            }
        }
    }

    if (console_ready) {
        result = nz_lab_validate_profiles(g_nz_lab_allowlist, g_nz_lab_allowlist_count);
        if (result != NZ_OK) {
            ESP_LOGW(TAG, "旧串口模式未启用：允许清单无效: %s", nz_result_text(result));
        } else {
            result = nz_engine_init(&s_engine,
                                    radio,
                                    g_nz_lab_allowlist,
                                    g_nz_lab_allowlist_count,
                                    &s_telemetry);
            if (result != NZ_OK) {
                ESP_LOGE(TAG, "旧串口引擎初始化失败: %s", nz_result_text(result));
            } else {
                result = nz_control_init(&s_control, &s_engine, s_control_transport);
                if (result != NZ_OK) {
                    ESP_LOGE(TAG, "旧串口控制接口初始化失败: %s", nz_result_text(result));
                } else {
                    s_legacy_ready = true;
                    nz_control_greet(&s_control);
                    nz_control_feed(&s_control, initial_status, sizeof(initial_status) - 1u);
                }
            }
        }
    }

    s_ready = portal_ready || s_legacy_ready;

    ESP_LOGI(TAG,
             "NezhaCyberWifiSec %s 已启动；门户=%s，旧串口控制=%s，日志 UART0",
             NEZHA_WIFISEC_VERSION,
             portal_ready ? "就绪" : "未启用",
             s_legacy_ready ? "就绪" : "未启用");
}

void nezha_wifisec_loop(void) {
    uint8_t input[64];
    size_t count;

    if (!s_ready) {
        return;
    }

    if (s_legacy_ready) {
        count = nz_esp32s3_console_read(input, sizeof(input));
        if (count > 0) {
            nz_control_feed(&s_control, input, count);
        }
        nz_engine_tick(&s_engine);
    }

    nz_esp32s3_portal_poll();
    nz_led_tick((uint32_t) (esp_timer_get_time() / 1000));
}

void app_main(void) {
    nezha_wifisec_init();
    for (;;) {
        nezha_wifisec_loop();
        vTaskDelay(pdMS_TO_TICKS(5));
    }
}

#else

#include "nz_selftest.h"

void nezha_wifisec_init(void) {
}
void nezha_wifisec_loop(void) {
}

int main(void) {
    return nz_selftest_run();
}

#endif
