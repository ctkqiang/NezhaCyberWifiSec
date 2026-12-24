#include "nz_rx_ring.h"

#include <string.h>

#define NZ_RX_INDEX_MASK ((uint32_t) NZ_RX_SLOT_COUNT - 1u)

static uint32_t nz_rx_ring_used_snapshot(const nz_rx_ring_t *ring) {
    const uint32_t tail = atomic_load_explicit(&ring->tail, memory_order_acquire);
    const uint32_t head = atomic_load_explicit(&ring->head, memory_order_acquire);
    const uint32_t used = (uint32_t) (head - tail);
    return (used > (uint32_t) NZ_RX_SLOT_COUNT) ? (uint32_t) NZ_RX_SLOT_COUNT : used;
}

void nz_rx_ring_init(nz_rx_ring_t *ring) {
    if (ring == NULL) {
        return;
    }

    memset(ring->slots, 0, sizeof(ring->slots));
    atomic_init(&ring->head, 0u);
    atomic_init(&ring->tail, 0u);
    atomic_init(&ring->produced, 0u);
    atomic_init(&ring->dropped, 0u);
    atomic_init(&ring->truncated, 0u);
}

bool nz_rx_ring_push(nz_rx_ring_t *ring,
                     const nz_rx_meta_t *meta,
                     const uint8_t *frame,
                     size_t len) {
    if (ring == NULL || meta == NULL || frame == NULL) {
        return false;
    }
    if (len > (size_t) UINT16_MAX) {
        return false;
    }

    const uint32_t head = atomic_load_explicit(&ring->head, memory_order_relaxed);
    const uint32_t tail = atomic_load_explicit(&ring->tail, memory_order_acquire);
    if ((uint32_t) (head - tail) >= (uint32_t) NZ_RX_SLOT_COUNT) {
        (void) atomic_fetch_add_explicit(&ring->dropped, 1u, memory_order_relaxed);
        return false;
    }

    const size_t captured = (len > (size_t) NZ_RX_SLOT_BYTES) ? (size_t) NZ_RX_SLOT_BYTES : len;
    nz_rx_slot_t *const slot = &ring->slots[head & NZ_RX_INDEX_MASK];

    if (captured > 0u) {
        memcpy(slot->data, frame, captured);
    }

    nz_rx_meta_t stored = {0};
    stored.session_epoch = meta->session_epoch;
    stored.timestamp_us = meta->timestamp_us;
    stored.rssi = meta->rssi;
    stored.channel = meta->channel;
    stored.wire_len = (uint16_t) len;
    stored.captured_len = (uint16_t) captured;
    stored.truncated = (uint8_t) ((len > (size_t) NZ_RX_SLOT_BYTES) ? 1u : 0u);
    slot->meta = stored;

    (void) atomic_fetch_add_explicit(&ring->produced, 1u, memory_order_relaxed);
    if (stored.truncated != 0u) {
        (void) atomic_fetch_add_explicit(&ring->truncated, 1u, memory_order_relaxed);
    }
    atomic_store_explicit(&ring->head, head + 1u, memory_order_release);
    return true;
}

const nz_rx_slot_t *nz_rx_ring_peek(nz_rx_ring_t *ring) {
    if (ring == NULL) {
        return NULL;
    }

    const uint32_t tail = atomic_load_explicit(&ring->tail, memory_order_relaxed);
    const uint32_t head = atomic_load_explicit(&ring->head, memory_order_acquire);
    if (tail == head) {
        return NULL;
    }
    return &ring->slots[tail & NZ_RX_INDEX_MASK];
}

void nz_rx_ring_pop(nz_rx_ring_t *ring) {
    if (ring == NULL) {
        return;
    }

    const uint32_t tail = atomic_load_explicit(&ring->tail, memory_order_relaxed);
    const uint32_t head = atomic_load_explicit(&ring->head, memory_order_acquire);
    if (tail == head) {
        return;
    }
    atomic_store_explicit(&ring->tail, tail + 1u, memory_order_release);
}

size_t nz_rx_ring_count(const nz_rx_ring_t *ring) {
    if (ring == NULL) {
        return 0u;
    }
    return (size_t) nz_rx_ring_used_snapshot(ring);
}

void nz_rx_ring_get_stats(const nz_rx_ring_t *ring, nz_rx_ring_stats_t *out) {
    if (out == NULL) {
        return;
    }
    memset(out, 0, sizeof(*out));
    if (ring == NULL) {
        return;
    }

    out->capacity = (uint32_t) NZ_RX_SLOT_COUNT;
    out->used = nz_rx_ring_used_snapshot(ring);
    out->produced = atomic_load_explicit(&ring->produced, memory_order_relaxed);
    out->dropped = atomic_load_explicit(&ring->dropped, memory_order_relaxed);
    out->truncated = atomic_load_explicit(&ring->truncated, memory_order_relaxed);
}
