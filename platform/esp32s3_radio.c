#include "esp32s3.h"

#include <esp_timer.h>
#include <stdatomic.h>
#include <string.h>

typedef struct {
    _Atomic(nz_rx_ring_t *) ring;
    _Atomic uint32_t epoch;
    bool promiscuous;
} nz_esp32s3_radio_ctx_t;

static nz_esp32s3_radio_ctx_t s_ctx;

static void nz_esp32s3_promiscuous_cb(void *buf, wifi_promiscuous_pkt_type_t type);

void esp32s3_wifi_init(void) {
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
    ESP_ERROR_CHECK(esp_wifi_set_country_code(NZ_WIFI_COUNTRY_CODE, true));
    ESP_ERROR_CHECK(esp_wifi_start());
    ESP_ERROR_CHECK(esp_wifi_set_ps(WIFI_PS_NONE));
}

static void nz_esp32s3_promiscuous_cb(void *buf, wifi_promiscuous_pkt_type_t type) {
    const wifi_promiscuous_pkt_t *packet = (const wifi_promiscuous_pkt_t *) buf;
    nz_rx_ring_t *ring;
    nz_rx_meta_t meta;
    size_t wire_len;

    if (buf == NULL || type != WIFI_PKT_MGMT) {
        return;
    }
    ring = atomic_load_explicit(&s_ctx.ring, memory_order_acquire);
    if (ring == NULL || packet->rx_ctrl.rx_state != 0) {
        return;
    }
    wire_len = (size_t) packet->rx_ctrl.sig_len;
    if (wire_len <= 4u) {
        return;
    }
    wire_len -= 4u;

    memset(&meta, 0, sizeof(meta));
    meta.session_epoch = atomic_load_explicit(&s_ctx.epoch, memory_order_acquire);
    meta.timestamp_us = (uint32_t) packet->rx_ctrl.timestamp;
    meta.rssi = (int8_t) packet->rx_ctrl.rssi;
    meta.channel = (uint8_t) packet->rx_ctrl.channel;
    (void) nz_rx_ring_push(ring, &meta, packet->payload, wire_len);
}

static nz_result_t nz_esp32s3_set_channel(void *ctx, uint8_t channel) {
    esp_err_t ret;

    (void) ctx;
    if (channel < 1u || channel > 14u) {
        return NZ_ERR_INVALID_ARG;
    }
    ret = esp_wifi_set_channel(channel, WIFI_SECOND_CHAN_NONE);
    return ret == ESP_OK ? NZ_OK : NZ_ERR_BACKEND;
}

static nz_result_t nz_esp32s3_rx_start(void *ctx, nz_rx_ring_t *ring, uint32_t session_epoch) {
    nz_esp32s3_radio_ctx_t *radio = (nz_esp32s3_radio_ctx_t *) ctx;
    wifi_promiscuous_filter_t filter;
    esp_err_t ret;

    if (radio == NULL || ring == NULL) {
        return NZ_ERR_INVALID_ARG;
    }
    if (radio->promiscuous) {
        return NZ_ERR_STATE;
    }

    atomic_store_explicit(&radio->ring, ring, memory_order_release);
    atomic_store_explicit(&radio->epoch, session_epoch, memory_order_release);

    memset(&filter, 0, sizeof(filter));
    filter.filter_mask = WIFI_PROMIS_FILTER_MASK_MGMT;
    ret = esp_wifi_set_promiscuous_filter(&filter);
    if (ret == ESP_OK) {
        ret = esp_wifi_set_promiscuous_rx_cb(nz_esp32s3_promiscuous_cb);
    }
    if (ret == ESP_OK) {
        ret = esp_wifi_set_promiscuous(true);
    }
    if (ret != ESP_OK) {
        (void) esp_wifi_set_promiscuous(false);
        atomic_store_explicit(&radio->ring, NULL, memory_order_release);
        atomic_store_explicit(&radio->epoch, 0u, memory_order_release);
        return NZ_ERR_BACKEND;
    }

    radio->promiscuous = true;
    return NZ_OK;
}

static nz_result_t nz_esp32s3_rx_stop(void *ctx) {
    nz_esp32s3_radio_ctx_t *radio = (nz_esp32s3_radio_ctx_t *) ctx;
    esp_err_t ret;

    if (radio == NULL) {
        return NZ_ERR_INVALID_ARG;
    }
    if (!radio->promiscuous) {
        return NZ_OK;
    }
    ret = esp_wifi_set_promiscuous(false);
    if (ret != ESP_OK) {
        return NZ_ERR_BACKEND;
    }
    radio->promiscuous = false;
    atomic_store_explicit(&radio->ring, NULL, memory_order_release);
    atomic_store_explicit(&radio->epoch, 0u, memory_order_release);
    return NZ_OK;
}

static nz_result_t nz_esp32s3_tx_deauth(void *ctx,
                                        uint8_t channel,
                                        const uint8_t *frame,
                                        size_t len) {
    nz_esp32s3_radio_ctx_t *radio = (nz_esp32s3_radio_ctx_t *) ctx;
    uint8_t primary = 0;
    wifi_second_chan_t second = WIFI_SECOND_CHAN_NONE;
    esp_err_t ret;

    if (radio == NULL || frame == NULL) {
        return NZ_ERR_INVALID_ARG;
    }
    if (len != (size_t) NZ_RADIO_DEAUTH_FRAME_LEN || frame[0] != 0xC0u || frame[1] != 0x00u) {
        return NZ_ERR_INVALID_FRAME;
    }
    if (NEZHA_ESP32S3_RAW_DEAUTH_BACKEND == 0) {
        return NZ_ERR_BACKEND;
    }
    if (!radio->promiscuous) {
        return NZ_ERR_STATE;
    }
    ret = esp_wifi_get_channel(&primary, &second);
    if (ret != ESP_OK || primary != channel || second != WIFI_SECOND_CHAN_NONE) {
        return NZ_ERR_STATE;
    }
    ret = esp_wifi_80211_tx(WIFI_IF_STA, frame, (int) len, false);
    return ret == ESP_OK ? NZ_OK : NZ_ERR_BACKEND;
}

static uint32_t nz_esp32s3_now_ms(void *ctx) {
    (void) ctx;
    return (uint32_t) (esp_timer_get_time() / 1000);
}

static const nz_radio_ops_t s_ops = {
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
    .rx_start = nz_esp32s3_rx_start,
    .rx_stop = nz_esp32s3_rx_stop,
    .tx_deauth = nz_esp32s3_tx_deauth,
    .now_ms = nz_esp32s3_now_ms,
};

nz_result_t nz_esp32s3_radio_init(nz_radio_t *out) {
    if (out == NULL) {
        return NZ_ERR_INVALID_ARG;
    }
    memset(&s_ctx, 0, sizeof(s_ctx));
    atomic_init(&s_ctx.ring, NULL);
    atomic_init(&s_ctx.epoch, 0u);
    esp32s3_wifi_init();
    out->ctx = &s_ctx;
    out->ops = &s_ops;
    return NZ_OK;
}
