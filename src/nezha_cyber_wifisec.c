#include "nezha_cyber_wifisec.h"

#if defined(ESP_PLATFORM)

#include "esp32s3.h"
#include "nz_control.h"
#include "nz_engine.h"
#include "nz_lab_allowlist.h"
#include "nz_telemetry.h"

#include <string.h>

static const char *TAG = "NezhaWifiSec";

static nz_engine_t s_engine;
static nz_control_t s_control;
static nz_telemetry_t s_telemetry;
static nz_radio_t s_radio;
static nz_control_transport_t s_control_transport;
static bool s_ready;

static void nz_console_line(nz_control_transport_t transport, const char *text) {
    if (transport.write != NULL && text != NULL) {
        transport.write(transport.user, text, strlen(text));
    }
}

void nezha_wifisec_init(void) {
    const nz_radio_t *radio = NULL;
    nz_control_transport_t transport = {0};
    nz_result_t result;
    static const uint8_t initial_status[] = "status\n";

    s_ready = false;

    result = nz_esp32s3_console_init(&transport);
    if (result != NZ_OK) {
        ESP_LOGE(TAG, "控制串口初始化失败: %s", nz_result_text(result));
        return;
    }

    s_control_transport = transport;
    nz_telemetry_init(&s_telemetry, s_control_transport.write, s_control_transport.user);

    result = nz_lab_validate_profiles(g_nz_lab_allowlist, g_nz_lab_allowlist_count);
    if (result != NZ_OK) {
        ESP_LOGE(TAG, "允许清单无效: %s", nz_result_text(result));
        nz_console_line(s_control_transport,
                        "ERR 允许清单无效，固件保持锁定；请检查 "
                        "src/nz_lab_allowlist.c 后重新构建。\n");
        return;
    }

    if (NEZHA_ENABLE_LAB != 0) {
        result = nz_esp32s3_radio_init(&s_radio);
        if (result != NZ_OK) {
            ESP_LOGE(TAG, "Wi-Fi 驱动初始化失败: %s", nz_result_text(result));
            nz_console_line(s_control_transport, "ERR 射频驱动初始化失败；控制会话未启动。\n");
            return;
        }

        radio = &s_radio;
    }

    result = nz_engine_init(&s_engine,
                            radio,
                            g_nz_lab_allowlist,
                            g_nz_lab_allowlist_count,
                            &s_telemetry);
    if (result != NZ_OK) {
        ESP_LOGE(TAG, "引擎初始化失败: %s", nz_result_text(result));
        nz_console_line(s_control_transport,
                        "ERR 允许清单无效，固件保持锁定；请检查 "
                        "src/nz_lab_allowlist.c 后重新构建。\n");
        return;
    }

    result = nz_control_init(&s_control, &s_engine, s_control_transport);
    if (result != NZ_OK) {
        ESP_LOGE(TAG, "控制接口初始化失败: %s", nz_result_text(result));
        return;
    }

    nz_control_greet(&s_control);
    nz_control_feed(&s_control, initial_status, sizeof(initial_status) - 1u);
    s_ready = true;

    ESP_LOGI(TAG,
             "NezhaCyberWifiSec %s 已启动；控制串口 UART%d，日志 UART0",
             NEZHA_WIFISEC_VERSION,
             (int) NZ_CONSOLE_UART_PORT);
}

void nezha_wifisec_loop(void) {
    uint8_t input[64];
    size_t count;

    if (!s_ready) {
        return;
    }

    count = nz_esp32s3_console_read(input, sizeof(input));
    if (count > 0) {
        nz_control_feed(&s_control, input, count);
    }

    nz_engine_tick(&s_engine);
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
