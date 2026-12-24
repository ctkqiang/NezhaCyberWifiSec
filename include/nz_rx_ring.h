#ifndef NZ_RX_RING_H
#define NZ_RX_RING_H

#include "nz_config.h"
#include "nz_types.h"

#include <stdatomic.h>

typedef struct {
    uint32_t session_epoch;
    uint32_t timestamp_us;
    int8_t rssi;
    uint8_t channel;
    uint16_t wire_len;
    uint16_t captured_len;
    uint8_t truncated;
} nz_rx_meta_t;

typedef struct {
    nz_rx_meta_t meta;
    uint8_t data[NZ_RX_SLOT_BYTES];
} nz_rx_slot_t;

typedef struct {
    nz_rx_slot_t slots[NZ_RX_SLOT_COUNT];
    _Atomic uint32_t head;
    _Atomic uint32_t tail;
    _Atomic uint32_t produced;
    _Atomic uint32_t dropped;
    _Atomic uint32_t truncated;
} nz_rx_ring_t;

typedef struct {
    uint32_t capacity;
    uint32_t used;
    uint32_t produced;
    uint32_t dropped;
    uint32_t truncated;
} nz_rx_ring_stats_t;

void nz_rx_ring_init(nz_rx_ring_t *ring);

bool nz_rx_ring_push(nz_rx_ring_t *ring,
                     const nz_rx_meta_t *meta,
                     const uint8_t *frame,
                     size_t len);

const nz_rx_slot_t *nz_rx_ring_peek(nz_rx_ring_t *ring);
void nz_rx_ring_pop(nz_rx_ring_t *ring);

size_t nz_rx_ring_count(const nz_rx_ring_t *ring);
void nz_rx_ring_get_stats(const nz_rx_ring_t *ring, nz_rx_ring_stats_t *out);

#endif
