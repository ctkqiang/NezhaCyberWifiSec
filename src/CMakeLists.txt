set(NEZHA_IDF_SOURCES
    "nezha_cyber_wifisec.c"
    "nz_types.c"
    "nz_80211.c"
    "nz_receive_ring.c"
    "nz_channel_hopper.c"
    "nz_lab.c"
    "nz_lab_allowlist.c"
    "nz_telemetry.c"
    "nz_engine.c"
    "nz_control.c"
    "nz_portal.c"
    "nz_log_ring.c"
    "led.c"
    "../platform/esp32s3_radio.c"
    "../platform/esp32s3_console.c"
    "../platform/esp32s3_portal.c"
    "../platform/esp32s3_log_stream.c"
    "../platform/esp32s3_network_log.c"
    "../platform/esp32s3_bluetooth_log.c"
)

if(NEZHA_ESP32S3_RAW_DEAUTH_BACKEND)
    list(APPEND NEZHA_IDF_SOURCES "../platform/esp32s3_raw_frame_override.c")
endif()

idf_component_register(
    SRCS ${NEZHA_IDF_SOURCES}
    EMBED_TXTFILES "${CMAKE_CURRENT_LIST_DIR}/../portal/portal.html"
    INCLUDE_DIRS
        "../include"
        "../platform"
    REQUIRES
        esp_wifi
        esp_event
        esp_netif
        nvs_flash
        esp_timer
        esp_driver_uart
        esp_driver_rmt
        esp_http_server
        bt
)

if(NEZHA_ENABLE_LAB)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE NEZHA_ENABLE_LAB=1)
endif()

if(NEZHA_ENABLE_ACTIVE_TX)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE NEZHA_ENABLE_ACTIVE_TX=1)
endif()

if(NEZHA_ESP32S3_RAW_DEAUTH_BACKEND)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE NEZHA_ESP32S3_RAW_DEAUTH_BACKEND=1)
endif()

target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra)
