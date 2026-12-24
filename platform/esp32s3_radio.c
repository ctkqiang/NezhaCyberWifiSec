#include "esp32s3.h"

#include <esp_timer.h>
#include <esp_wifi_default.h>
#include <stdatomic.h>
#include <string.h>

typedef struct {
    _Atomic(nz_receive_ring_t *) receive_ring;
    _Atomic uint32_t session_epoch;
    bool promiscuous;
} nz_esp32s3_radio_context_t;

static nz_esp32s3_radio_context_t s_radio_context;

#if NEZHA_ESP32S3_RAW_DEAUTH_BACKEND
extern int ieee80211_raw_frame_sanity_check(int32_t frame_type,
                                            int32_t frame_subtype,
                                            int32_t frame_reason,
                                            int32_t system_sequence);
#endif

static void nz_esp32s3_promiscuous_callback(void *buffer, wifi_promiscuous_pkt_type_t type);

void esp32s3_wifi_init(void) {
    esp_err_t result = nvs_flash_init();
    if (result == ESP_ERR_NVS_NO_FREE_PAGES || result == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        result = nvs_flash_init();
    }

    ESP_ERROR_CHECK(result);
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    (void) esp_netif_create_default_wifi_sta();
    (void) esp_netif_create_default_wifi_ap();

    wifi_init_config_t configuration = WIFI_INIT_CONFIG_DEFAULT();
    wifi_config_t access_point_configuration;
    ESP_ERROR_CHECK(esp_wifi_init(&configuration));
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_APSTA));
    ESP_ERROR_CHECK(esp_wifi_set_country_code(NZ_WIFI_COUNTRY_CODE, true));

    memset(&access_point_configuration, 0, sizeof(access_point_configuration));
    memcpy(access_point_configuration.ap.ssid, NZ_PORTAL_SSID, sizeof(NZ_PORTAL_SSID) - 1u);
    access_point_configuration.ap.ssid_len = (uint8_t) (sizeof(NZ_PORTAL_SSID) - 1u);
    access_point_configuration.ap.channel = (uint8_t) NZ_PORTAL_AP_CHANNEL;
    access_point_configuration.ap.authmode = WIFI_AUTH_OPEN;
    access_point_configuration.ap.max_connection = 4;
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &access_point_configuration));

    ESP_ERROR_CHECK(esp_wifi_start());
    ESP_ERROR_CHECK(esp_wifi_set_ps(WIFI_PS_NONE));

#if NEZHA_ESP32S3_RAW_DEAUTH_BACKEND
    {
        volatile int raw_frame_check_result = ieee80211_raw_frame_sanity_check(0, 0, 0, 0);
        (void) raw_frame_check_result;
    }
#endif
}

static void nz_esp32s3_promiscuous_callback(void *buffer, wifi_promiscuous_pkt_type_t type) {
    const wifi_promiscuous_pkt_t *packet = (const wifi_promiscuous_pkt_t *) buffer;
    nz_receive_ring_t *receive_ring;
    nz_receive_metadata_t metadata;
    size_t wire_length;

    if (buffer == NULL || type != WIFI_PKT_MGMT) {
        return;
    }

    receive_ring = atomic_load_explicit(&s_radio_context.receive_ring, memory_order_acquire);
    if (receive_ring == NULL || packet->rx_ctrl.rx_state != 0) {
        return;
    }

    wire_length = (size_t) packet->rx_ctrl.sig_len;
    if (wire_length <= 4u) {
        return;
    }
    wire_length -= 4u;

    memset(&metadata, 0, sizeof(metadata));
    metadata.session_epoch =
        atomic_load_explicit(&s_radio_context.session_epoch, memory_order_acquire);
    metadata.timestamp_microseconds = (uint32_t) packet->rx_ctrl.timestamp;
    metadata.rssi = (int8_t) packet->rx_ctrl.rssi;
    metadata.channel = (uint8_t) packet->rx_ctrl.channel;
    (void) nz_receive_ring_push(receive_ring, &metadata, packet->payload, wire_length);
}

static nz_result_t nz_esp32s3_set_channel(void *context, uint8_t channel) {
    esp_err_t result;

    (void) context;

    if (channel < 1u || channel > 14u) {
        return NZ_ERR_INVALID_ARG;
    }

    result = esp_wifi_set_channel(channel, WIFI_SECOND_CHAN_NONE);

    return result == ESP_OK ? NZ_OK : NZ_ERR_BACKEND;
}

static nz_result_t nz_esp32s3_start_receive(void *context,
                                            nz_receive_ring_t *receive_ring,
                                            uint32_t session_epoch) {
    nz_esp32s3_radio_context_t *radio = (nz_esp32s3_radio_context_t *) context;
    wifi_promiscuous_filter_t filter;
    esp_err_t result;

    if (radio == NULL || receive_ring == NULL) {
        return NZ_ERR_INVALID_ARG;
    }
    if (radio->promiscuous) {
        return NZ_ERR_STATE;
    }

    atomic_store_explicit(&radio->receive_ring, receive_ring, memory_order_release);
    atomic_store_explicit(&radio->session_epoch, session_epoch, memory_order_release);

    memset(&filter, 0, sizeof(filter));
    filter.filter_mask = WIFI_PROMIS_FILTER_MASK_MGMT;
    result = esp_wifi_set_promiscuous_filter(&filter);
    if (result == ESP_OK) {
        result = esp_wifi_set_promiscuous_rx_cb(nz_esp32s3_promiscuous_callback);
    }
    if (result == ESP_OK) {
        result = esp_wifi_set_promiscuous(true);
    }
    if (result != ESP_OK) {
        (void) esp_wifi_set_promiscuous(false);
        atomic_store_explicit(&radio->receive_ring, NULL, memory_order_release);
        atomic_store_explicit(&radio->session_epoch, 0u, memory_order_release);
        return NZ_ERR_BACKEND;
    }

    radio->promiscuous = true;

    return NZ_OK;
}

static nz_result_t nz_esp32s3_stop_receive(void *context) {
    nz_esp32s3_radio_context_t *radio = (nz_esp32s3_radio_context_t *) context;
    esp_err_t result;

    if (radio == NULL) {
        return NZ_ERR_INVALID_ARG;
    }
    if (!radio->promiscuous) {
        return NZ_OK;
    }

    result = esp_wifi_set_promiscuous(false);
    if (result != ESP_OK) {
        return NZ_ERR_BACKEND;
    }

    radio->promiscuous = false;
    atomic_store_explicit(&radio->receive_ring, NULL, memory_order_release);
    atomic_store_explicit(&radio->session_epoch, 0u, memory_order_release);

    return NZ_OK;
}

static nz_result_t nz_esp32s3_transmit_deauth(void *context,
                                              uint8_t channel,
                                              const uint8_t *frame,
                                              size_t length) {
    nz_esp32s3_radio_context_t *radio = (nz_esp32s3_radio_context_t *) context;
    uint8_t primary = 0;
    wifi_second_chan_t second = WIFI_SECOND_CHAN_NONE;
    esp_err_t result;

    if (radio == NULL || frame == NULL) {
        return NZ_ERR_INVALID_ARG;
    }
    if (length != (size_t) NZ_RADIO_DEAUTH_FRAME_LENGTH || frame[0] != 0xC0u || frame[1] != 0x00u) {
        return NZ_ERR_INVALID_FRAME;
    }
    if (NEZHA_ESP32S3_RAW_DEAUTH_BACKEND == 0) {
        return NZ_ERR_BACKEND;
    }
    if (!radio->promiscuous) {
        return NZ_ERR_STATE;
    }

    result = esp_wifi_get_channel(&primary, &second);
    if (result != ESP_OK || primary != channel || second != WIFI_SECOND_CHAN_NONE) {
        return NZ_ERR_STATE;
    }

    result = esp_wifi_80211_tx(WIFI_IF_STA, frame, (int) length, false);

    return result == ESP_OK ? NZ_OK : NZ_ERR_BACKEND;
}

static uint32_t nz_esp32s3_get_time_milliseconds(void *context) {
    (void) context;
    return (uint32_t) (esp_timer_get_time() / 1000);
}

static const nz_radio_operations_t s_radio_operations = {
    .name =
#if NEZHA_ESP32S3_RAW_DEAUTH_BACKEND
        "esp32s3-idf5-raw-deauth",
#else
        "esp32s3-idf5-stock-no-deauth",
#endif
    .capabilities = NZ_RADIO_CAP_PROMISCUOUS |
#if NEZHA_ESP32S3_RAW_DEAUTH_BACKEND
                    NZ_RADIO_CAP_RAW_DEAUTH_DECLARED,
#else
                    0u,
#endif
    .set_channel = nz_esp32s3_set_channel,
    .start_receive = nz_esp32s3_start_receive,
    .stop_receive = nz_esp32s3_stop_receive,
    .transmit_deauth = nz_esp32s3_transmit_deauth,
    .current_time_milliseconds = nz_esp32s3_get_time_milliseconds,
};

nz_result_t nz_esp32s3_radio_init(nz_radio_t *output) {
    if (output == NULL) {
        return NZ_ERR_INVALID_ARG;
    }

    memset(&s_radio_context, 0, sizeof(s_radio_context));
    atomic_init(&s_radio_context.receive_ring, NULL);
    atomic_init(&s_radio_context.session_epoch, 0u);
    esp32s3_wifi_init();

    output->context = &s_radio_context;
    output->operations = &s_radio_operations;

    return NZ_OK;
}
