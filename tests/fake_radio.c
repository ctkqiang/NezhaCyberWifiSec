#include "fake_radio.h"

#include <string.h>

static nz_result_t fake_set_channel(void *context, uint8_t channel) {
    nz_fake_radio_t *fake_radio = (nz_fake_radio_t *) context;

    ++fake_radio->set_channel_call_count;

    if (fake_radio->set_channel_result != NZ_OK) {
        return fake_radio->set_channel_result;
    }

    fake_radio->current_channel = channel;

    return NZ_OK;
}

static nz_result_t fake_start_receive(void *context,
                                      nz_receive_ring_t *receive_ring,
                                      uint32_t session_epoch) {
    nz_fake_radio_t *fake_radio = (nz_fake_radio_t *) context;

    ++fake_radio->receive_start_call_count;

    if (fake_radio->receive_start_result != NZ_OK) {
        return fake_radio->receive_start_result;
    }

    fake_radio->receive_ring = receive_ring;
    fake_radio->session_epoch = session_epoch;
    fake_radio->receive_enabled = true;

    return NZ_OK;
}

static nz_result_t fake_stop_receive(void *context) {
    nz_fake_radio_t *fake_radio = (nz_fake_radio_t *) context;

    ++fake_radio->receive_stop_call_count;

    if (fake_radio->receive_stop_result != NZ_OK) {
        return fake_radio->receive_stop_result;
    }

    fake_radio->receive_enabled = false;

    return NZ_OK;
}

static nz_result_t fake_transmit_deauth(void *context,
                                        uint8_t channel,
                                        const uint8_t *frame,
                                        size_t length) {
    nz_fake_radio_t *fake_radio = (nz_fake_radio_t *) context;
    size_t copied_length;

    ++fake_radio->transmit_call_count;
    fake_radio->transmit_channel = channel;

    copied_length = length;
    if (copied_length > sizeof(fake_radio->transmit_frame_bytes)) {
        copied_length = sizeof(fake_radio->transmit_frame_bytes);
    }

    memcpy(fake_radio->transmit_frame_bytes, frame, copied_length);
    fake_radio->transmit_frame_length = copied_length;

    if (fake_radio->transmit_result != NZ_OK) {
        return fake_radio->transmit_result;
    }
    if (!fake_radio->receive_enabled || fake_radio->current_channel != channel) {
        return NZ_ERR_STATE;
    }

    return NZ_OK;
}

static uint32_t fake_get_time_milliseconds(void *context) {
    const nz_fake_radio_t *fake_radio = (const nz_fake_radio_t *) context;

    return fake_radio->current_time_milliseconds;
}

static const nz_radio_operations_t s_fake_radio_operations = {
    .name = "fake-radio",
    .capabilities = NZ_RADIO_CAP_PROMISCUOUS | NZ_RADIO_CAP_RAW_DEAUTH_DECLARED,
    .set_channel = fake_set_channel,
    .start_receive = fake_start_receive,
    .stop_receive = fake_stop_receive,
    .transmit_deauth = fake_transmit_deauth,
    .current_time_milliseconds = fake_get_time_milliseconds,
};

static const nz_radio_operations_t s_fake_radio_operations_without_raw = {
    .name = "fake-radio-no-raw",
    .capabilities = NZ_RADIO_CAP_PROMISCUOUS,
    .set_channel = fake_set_channel,
    .start_receive = fake_start_receive,
    .stop_receive = fake_stop_receive,
    .transmit_deauth = fake_transmit_deauth,
    .current_time_milliseconds = fake_get_time_milliseconds,
};

void nz_fake_radio_init(nz_fake_radio_t *fake_radio, nz_radio_t *radio) {
    memset(fake_radio, 0, sizeof(*fake_radio));

    radio->operations = &s_fake_radio_operations;
    radio->context = fake_radio;
}

void nz_fake_radio_set_capabilities(nz_radio_t *radio, uint32_t capabilities) {
    bool raw_deauth_declared = (capabilities & NZ_RADIO_CAP_RAW_DEAUTH_DECLARED) != 0;

    radio->operations =
        raw_deauth_declared ? &s_fake_radio_operations : &s_fake_radio_operations_without_raw;
}

void nz_fake_radio_advance_milliseconds(nz_fake_radio_t *fake_radio, uint32_t milliseconds) {
    fake_radio->current_time_milliseconds += milliseconds;
}

bool nz_fake_radio_inject_on_channel(nz_fake_radio_t *fake_radio,
                                     const uint8_t *frame,
                                     size_t length,
                                     int8_t rssi,
                                     uint32_t timestamp_microseconds,
                                     uint8_t channel) {
    nz_receive_metadata_t metadata;

    if (fake_radio == NULL || fake_radio->receive_ring == NULL || !fake_radio->receive_enabled ||
        frame == NULL) {
        return false;
    }

    memset(&metadata, 0, sizeof(metadata));
    metadata.session_epoch = fake_radio->session_epoch;
    metadata.timestamp_microseconds = timestamp_microseconds;
    metadata.rssi = rssi;
    metadata.channel = channel;

    return nz_receive_ring_push(fake_radio->receive_ring, &metadata, frame, length);
}

bool nz_fake_radio_inject(nz_fake_radio_t *fake_radio,
                          const uint8_t *frame,
                          size_t length,
                          int8_t rssi,
                          uint32_t timestamp_microseconds) {
    if (fake_radio == NULL) {
        return false;
    }

    return nz_fake_radio_inject_on_channel(fake_radio,
                                           frame,
                                           length,
                                           rssi,
                                           timestamp_microseconds,
                                           fake_radio->current_channel);
}
