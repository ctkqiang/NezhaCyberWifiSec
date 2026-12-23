# ESP-IDF 核心组件注册（纯 C 源码）
idf_component_register(
    SRCS
        "nezha_cyber_wifisec.c"
    INCLUDE_DIRS
        "../include"
        "../platform"
    REQUIRES
        esp_wifi
        esp_event
        esp_netif
        nvs_flash
)
