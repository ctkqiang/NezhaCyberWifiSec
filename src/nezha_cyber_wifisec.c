#include "nezha_cyber_wifisec.h"
#include "esp32s3.h"

#include <stdio.h>

#if defined(ESP_PLATFORM)

static const char *TAG = "NezhaWifiSec";

/* 初始化 ESP32-S3 的 NVS、网络接口、事件循环与 Wi-Fi 基础驱动 */
static void esp32s3_wifi_init(void) {
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_start());
}

void nezha_wifisec_init(void) {
    esp32s3_wifi_init();
    ESP_LOGI(TAG, "哪吒无线安全固件已在 ESP32-S3 完成初始化（纯 C / ESP-IDF）");
}

void nezha_wifisec_loop(void) {
    /* 在此扩展 802.11 监听、扫描与安全检测核心逻辑 */
}

void app_main(void) {
    nezha_wifisec_init();
    for (;;) {
        nezha_wifisec_loop();
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

#else

void nezha_wifisec_init(void) {
    printf("哪吒无线安全模块已完成初始化（宿主机纯 C 测试模式）\n");
}

void nezha_wifisec_loop(void) {
    /* 宿主机纯 C 逻辑调度钩子 */
}

int main(void) {
    nezha_wifisec_init();
    nezha_wifisec_loop();
    return 0;
}

#endif
