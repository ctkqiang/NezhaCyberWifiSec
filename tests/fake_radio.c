#include "fake_radio.h"

#include <string.h>

static nz_result_t fake_set_channel(void *ctx, uint8_t channel) {
    nz_fake_radio_t *fake = (nz_fake_radio_t *) ctx;

    ++fake->set_channel_calls;
    if (fake->set_channel_result != NZ_OK) {
        return fake->set_channel_result;
    }
    fake->channel = channel;
    return NZ_OK;
}

static nz_result_t fake_rx_start(void *ctx, nz_rx_ring_t *ring, uint32_t session_epoch) {
    nz_fake_radio_t *fake = (nz_fake_radio_t *) ctx;

    ++fake->rx_start_calls;
    if (fake->rx_start_result != NZ_OK) {
        return fake->rx_start_result;
    }
    fake->ring = ring;
    fake->epoch = session_epoch;
    fake->rx_enabled = true;
    return NZ_OK;
}

static nz_result_t fake_rx_stop(void *ctx) {
    nz_fake_radio_t *fake = (nz_fake_radio_t *) ctx;

    ++fake->rx_stop_calls;
    if (fake->rx_stop_result != NZ_OK) {
        return fake->rx_stop_result;
    }
    fake->rx_enabled = false;
    return NZ_OK;
}

static nz_result_t fake_tx_deauth(void *ctx, uint8_t channel, const uint8_t *frame, size_t len) {
    nz_fake_radio_t *fake = (nz_fake_radio_t *) ctx;

    ++fake->tx_calls;
    fake->tx_channel = channel;
    fake->tx_len = len <= sizeof(fake->tx_frame) ? len : sizeof(fake->tx_frame);
    memcpy(fake->tx_frame, frame, fake->tx_len);
    if (fake->tx_result != NZ_OK) {
        return fake->tx_result;
    }
    if (!fake->rx_enabled || fake->channel != channel) {
        return NZ_ERR_STATE;
    }
    return NZ_OK;
}

static uint32_t fake_now_ms(void *ctx) {
    const nz_fake_radio_t *fake = (const nz_fake_radio_t *) ctx;
    return fake->now_ms;
}

static const nz_radio_ops_t s_fake_ops = {
    .name = "fake-radio",
    .capabilities = NZ_RADIO_CAP_PROMISCUOUS | NZ_RADIO_CAP_RAW_DEAUTH_DECLARED,
    .set_channel = fake_set_channel,
    .rx_start = fake_rx_start,
    .rx_stop = fake_rx_stop,
    .tx_deauth = fake_tx_deauth,
    .now_ms = fake_now_ms,
};

static const nz_radio_ops_t s_fake_ops_no_raw = {
    .name = "fake-radio-no-raw",
    .capabilities = NZ_RADIO_CAP_PROMISCUOUS,
    .set_channel = fake_set_channel,
    .rx_start = fake_rx_start,
    .rx_stop = fake_rx_stop,
    .tx_deauth = fake_tx_deauth,
    .now_ms = fake_now_ms,
};

void nz_fake_radio_init(nz_fake_radio_t *fake, nz_radio_t *radio) {
    memset(fake, 0, sizeof(*fake));
    radio->ops = &s_fake_ops;
    radio->ctx = fake;
}

void nz_fake_radio_set_capabilities(nz_radio_t *radio, uint32_t capabilities) {
    radio->ops =
        (capabilities & NZ_RADIO_CAP_RAW_DEAUTH_DECLARED) != 0 ? &s_fake_ops : &s_fake_ops_no_raw;
}

void nz_fake_radio_advance(nz_fake_radio_t *fake, uint32_t milliseconds) {
    fake->now_ms += milliseconds;
}

bool nz_fake_radio_inject_channel(nz_fake_radio_t *fake,
                                  const uint8_t *frame,
                                  size_t len,
                                  int8_t rssi,
                                  uint32_t timestamp_us,
                                  uint8_t channel) {
    nz_rx_meta_t meta;

    if (fake == NULL || fake->ring == NULL || !fake->rx_enabled || frame == NULL) {
        return false;
    }
    memset(&meta, 0, sizeof(meta));
    meta.session_epoch = fake->epoch;
    meta.timestamp_us = timestamp_us;
    meta.rssi = rssi;
    meta.channel = channel;
    return nz_rx_ring_push(fake->ring, &meta, frame, len);
}

bool nz_fake_radio_inject(nz_fake_radio_t *fake,
                          const uint8_t *frame,
                          size_t len,
                          int8_t rssi,
                          uint32_t timestamp_us) {
    if (fake == NULL) {
        return false;
    }
    return nz_fake_radio_inject_channel(fake, frame, len, rssi, timestamp_us, fake->channel);
}
