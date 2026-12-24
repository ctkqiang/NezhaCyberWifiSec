#include "nz_receive_ring.h"

#include <string.h>

#define NZ_RECEIVE_INDEX_MASK ((uint32_t) NZ_RECEIVE_SLOT_COUNT - 1u)

static uint32_t nz_receive_ring_used_snapshot(const nz_receive_ring_t *receive_ring) {
    const uint32_t read_index =
        atomic_load_explicit(&receive_ring->read_index, memory_order_acquire);
    const uint32_t write_index =
        atomic_load_explicit(&receive_ring->write_index, memory_order_acquire);
    const uint32_t used_slot_count = (uint32_t) (write_index - read_index);

    if (used_slot_count > (uint32_t) NZ_RECEIVE_SLOT_COUNT) {
        return (uint32_t) NZ_RECEIVE_SLOT_COUNT;
    }

    return used_slot_count;
}

void nz_receive_ring_init(nz_receive_ring_t *receive_ring) {
    if (receive_ring == NULL) {
        return;
    }

    memset(receive_ring->slots, 0, sizeof(receive_ring->slots));
    atomic_init(&receive_ring->write_index, 0u);
    atomic_init(&receive_ring->read_index, 0u);
    atomic_init(&receive_ring->enqueued_frame_count, 0u);
    atomic_init(&receive_ring->dropped_frame_count, 0u);
    atomic_init(&receive_ring->truncated_frame_count, 0u);
}

bool nz_receive_ring_push(nz_receive_ring_t *receive_ring,
                          const nz_receive_metadata_t *metadata,
                          const uint8_t *frame,
                          size_t length) {
    if (receive_ring == NULL || metadata == NULL || frame == NULL) {
        return false;
    }
    if (length > (size_t) UINT16_MAX) {
        return false;
    }

    const uint32_t write_index =
        atomic_load_explicit(&receive_ring->write_index, memory_order_relaxed);
    const uint32_t read_index =
        atomic_load_explicit(&receive_ring->read_index, memory_order_acquire);
    if ((uint32_t) (write_index - read_index) >= (uint32_t) NZ_RECEIVE_SLOT_COUNT) {
        (void) atomic_fetch_add_explicit(&receive_ring->dropped_frame_count,
                                         1u,
                                         memory_order_relaxed);
        return false;
    }

    const size_t captured_length =
        (length > (size_t) NZ_RECEIVE_SLOT_BYTES) ? (size_t) NZ_RECEIVE_SLOT_BYTES : length;
    nz_receive_slot_t *const receive_slot =
        &receive_ring->slots[write_index & NZ_RECEIVE_INDEX_MASK];

    if (captured_length > 0u) {
        memcpy(receive_slot->frame_bytes, frame, captured_length);
    }

    nz_receive_metadata_t stored_metadata = {0};
    stored_metadata.session_epoch = metadata->session_epoch;
    stored_metadata.timestamp_microseconds = metadata->timestamp_microseconds;
    stored_metadata.rssi = metadata->rssi;
    stored_metadata.channel = metadata->channel;
    stored_metadata.wire_length = (uint16_t) length;
    stored_metadata.captured_length = (uint16_t) captured_length;
    stored_metadata.truncated = (uint8_t) ((length > (size_t) NZ_RECEIVE_SLOT_BYTES) ? 1u : 0u);
    receive_slot->metadata = stored_metadata;

    (void) atomic_fetch_add_explicit(&receive_ring->enqueued_frame_count, 1u, memory_order_relaxed);
    if (stored_metadata.truncated != 0u) {
        (void) atomic_fetch_add_explicit(&receive_ring->truncated_frame_count,
                                         1u,
                                         memory_order_relaxed);
    }
    atomic_store_explicit(&receive_ring->write_index, write_index + 1u, memory_order_release);
    return true;
}

const nz_receive_slot_t *nz_receive_ring_peek(nz_receive_ring_t *receive_ring) {
    if (receive_ring == NULL) {
        return NULL;
    }

    const uint32_t read_index =
        atomic_load_explicit(&receive_ring->read_index, memory_order_relaxed);
    const uint32_t write_index =
        atomic_load_explicit(&receive_ring->write_index, memory_order_acquire);
    if (read_index == write_index) {
        return NULL;
    }
    return &receive_ring->slots[read_index & NZ_RECEIVE_INDEX_MASK];
}

void nz_receive_ring_pop(nz_receive_ring_t *receive_ring) {
    if (receive_ring == NULL) {
        return;
    }

    const uint32_t read_index =
        atomic_load_explicit(&receive_ring->read_index, memory_order_relaxed);
    const uint32_t write_index =
        atomic_load_explicit(&receive_ring->write_index, memory_order_acquire);
    if (read_index == write_index) {
        return;
    }
    atomic_store_explicit(&receive_ring->read_index, read_index + 1u, memory_order_release);
}

size_t nz_receive_ring_count(const nz_receive_ring_t *receive_ring) {
    if (receive_ring == NULL) {
        return 0u;
    }
    return (size_t) nz_receive_ring_used_snapshot(receive_ring);
}

void nz_receive_ring_get_statistics(const nz_receive_ring_t *receive_ring,
                                    nz_receive_ring_statistics_t *output) {
    if (output == NULL) {
        return;
    }
    memset(output, 0, sizeof(*output));
    if (receive_ring == NULL) {
        return;
    }

    output->capacity = (uint32_t) NZ_RECEIVE_SLOT_COUNT;
    output->used_slot_count = nz_receive_ring_used_snapshot(receive_ring);
    output->enqueued_frame_count =
        atomic_load_explicit(&receive_ring->enqueued_frame_count, memory_order_relaxed);
    output->dropped_frame_count =
        atomic_load_explicit(&receive_ring->dropped_frame_count, memory_order_relaxed);
    output->truncated_frame_count =
        atomic_load_explicit(&receive_ring->truncated_frame_count, memory_order_relaxed);
}
