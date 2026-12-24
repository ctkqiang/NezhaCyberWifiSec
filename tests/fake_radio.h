#ifndef NZ_FAKE_RADIO_H
#define NZ_FAKE_RADIO_H

#include "nz_radio.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    nz_receive_ring_t *receive_ring;
    uint32_t session_epoch;
    bool receive_enabled;
    uint8_t current_channel;
    uint32_t current_time_milliseconds;
    nz_result_t set_channel_result;
    nz_result_t receive_start_result;
    nz_result_t receive_stop_result;
    nz_result_t transmit_result;
    uint32_t set_channel_call_count;
    uint32_t receive_start_call_count;
    uint32_t receive_stop_call_count;
    uint32_t transmit_call_count;
    uint8_t transmit_channel;
    uint8_t transmit_frame_bytes[64];
    size_t transmit_frame_length;
} nz_fake_radio_t;

void nz_fake_radio_init(nz_fake_radio_t *fake_radio, nz_radio_t *radio);
void nz_fake_radio_set_capabilities(nz_radio_t *radio, uint32_t capabilities);
void nz_fake_radio_advance_milliseconds(nz_fake_radio_t *fake_radio, uint32_t milliseconds);
bool nz_fake_radio_inject(nz_fake_radio_t *fake_radio,
                          const uint8_t *frame,
                          size_t length,
                          int8_t rssi,
                          uint32_t timestamp_microseconds);
bool nz_fake_radio_inject_on_channel(nz_fake_radio_t *fake_radio,
                                     const uint8_t *frame,
                                     size_t length,
                                     int8_t rssi,
                                     uint32_t timestamp_microseconds,
                                     uint8_t channel);

#endif
