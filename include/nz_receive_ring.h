#ifndef NZ_RECEIVE_RING_H
#define NZ_RECEIVE_RING_H

#include "nz_config.h"
#include "nz_types.h"

#include <stdatomic.h>

typedef struct {
    uint32_t session_epoch;
    uint32_t timestamp_microseconds;
    int8_t rssi;
    uint8_t channel;
    uint16_t wire_length;
    uint16_t captured_length;
    uint8_t truncated;
} nz_receive_metadata_t;

typedef struct {
    nz_receive_metadata_t metadata;
    uint8_t frame_bytes[NZ_RECEIVE_SLOT_BYTES];
} nz_receive_slot_t;

typedef struct {
    nz_receive_slot_t slots[NZ_RECEIVE_SLOT_COUNT];
    _Atomic uint32_t write_index;
    _Atomic uint32_t read_index;
    _Atomic uint32_t enqueued_frame_count;
    _Atomic uint32_t dropped_frame_count;
    _Atomic uint32_t truncated_frame_count;
} nz_receive_ring_t;

typedef struct {
    uint32_t capacity;
    uint32_t used_slot_count;
    uint32_t enqueued_frame_count;
    uint32_t dropped_frame_count;
    uint32_t truncated_frame_count;
} nz_receive_ring_statistics_t;

void nz_receive_ring_init(nz_receive_ring_t *receive_ring);

bool nz_receive_ring_push(nz_receive_ring_t *receive_ring,
                          const nz_receive_metadata_t *metadata,
                          const uint8_t *frame,
                          size_t length);

const nz_receive_slot_t *nz_receive_ring_peek(nz_receive_ring_t *receive_ring);
void nz_receive_ring_pop(nz_receive_ring_t *receive_ring);

size_t nz_receive_ring_count(const nz_receive_ring_t *receive_ring);
void nz_receive_ring_get_statistics(const nz_receive_ring_t *receive_ring,
                                    nz_receive_ring_statistics_t *output);

#endif
