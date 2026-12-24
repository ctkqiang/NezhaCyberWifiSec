#ifndef NZ_FAKE_RADIO_H
#define NZ_FAKE_RADIO_H

#include "nz_radio.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    nz_rx_ring_t *ring;
    uint32_t epoch;
    bool rx_enabled;
    uint8_t channel;
    uint32_t now_ms;
    nz_result_t set_channel_result;
    nz_result_t rx_start_result;
    nz_result_t rx_stop_result;
    nz_result_t tx_result;
    uint32_t set_channel_calls;
    uint32_t rx_start_calls;
    uint32_t rx_stop_calls;
    uint32_t tx_calls;
    uint8_t tx_channel;
    uint8_t tx_frame[64];
    size_t tx_len;
} nz_fake_radio_t;

void nz_fake_radio_init(nz_fake_radio_t *fake, nz_radio_t *radio);
void nz_fake_radio_set_capabilities(nz_radio_t *radio, uint32_t capabilities);
void nz_fake_radio_advance(nz_fake_radio_t *fake, uint32_t milliseconds);
bool nz_fake_radio_inject(nz_fake_radio_t *fake,
                          const uint8_t *frame,
                          size_t len,
                          int8_t rssi,
                          uint32_t timestamp_us);
bool nz_fake_radio_inject_channel(nz_fake_radio_t *fake,
                                  const uint8_t *frame,
                                  size_t len,
                                  int8_t rssi,
                                  uint32_t timestamp_us,
                                  uint8_t channel);

#endif
