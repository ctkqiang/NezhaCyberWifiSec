#include "nz_selftest.h"

#include "fake_radio.h"
#include "nz_channel_hopper.h"
#include "nz_rx_ring.h"
#include "test_support.h"

#include <string.h>

static nz_rx_ring_t s_ring;

static void test_ring_order_and_stats(void) {
    nz_rx_meta_t meta;
    nz_rx_ring_stats_t stats;
    const nz_rx_slot_t *slot;
    uint8_t frame[16] = {0};

    memset(&s_ring, 0x5a, sizeof(s_ring));
    nz_rx_ring_init(&s_ring);
    nz_rx_ring_get_stats(&s_ring, &stats);
    NZ_CHECK_EQ_INT(stats.capacity, NZ_RX_SLOT_COUNT);
    NZ_CHECK_EQ_INT(stats.used, 0);
    NZ_CHECK_EQ_INT(stats.produced, 0);
    NZ_CHECK_EQ_INT(stats.dropped, 0);
    NZ_CHECK_EQ_INT(stats.truncated, 0);
    NZ_CHECK(nz_rx_ring_peek(&s_ring) == NULL);
    NZ_CHECK_EQ_INT(nz_rx_ring_count(&s_ring), 0);
    nz_rx_ring_pop(&s_ring);

    memset(&meta, 0, sizeof(meta));
    meta.session_epoch = 77;
    meta.timestamp_us = 123456;
    meta.rssi = -61;
    meta.channel = 6;
    meta.wire_len = 0xffff;
    meta.captured_len = 0xffff;
    meta.truncated = 99;

    frame[0] = 0xc0;
    frame[1] = 0x00;
    frame[2] = 0xaa;
    NZ_CHECK(nz_rx_ring_push(&s_ring, &meta, frame, 9));
    slot = nz_rx_ring_peek(&s_ring);
    NZ_CHECK(slot != NULL);
    if (slot != NULL) {
        NZ_CHECK_EQ_INT(slot->meta.session_epoch, 77);
        NZ_CHECK_EQ_INT(slot->meta.timestamp_us, 123456);
        NZ_CHECK_EQ_INT(slot->meta.rssi, -61);
        NZ_CHECK_EQ_INT(slot->meta.channel, 6);
        NZ_CHECK_EQ_INT(slot->meta.wire_len, 9);
        NZ_CHECK_EQ_INT(slot->meta.captured_len, 9);
        NZ_CHECK_EQ_INT(slot->meta.truncated, 0);
        NZ_CHECK(memcmp(slot->data, frame, 9) == 0);
    }
    NZ_CHECK_EQ_INT(nz_rx_ring_count(&s_ring), 1);
    nz_rx_ring_get_stats(&s_ring, &stats);
    NZ_CHECK_EQ_INT(stats.produced, 1);
    NZ_CHECK_EQ_INT(stats.used, 1);
    nz_rx_ring_pop(&s_ring);
    NZ_CHECK(nz_rx_ring_peek(&s_ring) == NULL);
    NZ_CHECK_EQ_INT(nz_rx_ring_count(&s_ring), 0);

    NZ_CHECK(!nz_rx_ring_push(NULL, &meta, frame, 9));
    NZ_CHECK(!nz_rx_ring_push(&s_ring, NULL, frame, 9));
    NZ_CHECK(!nz_rx_ring_push(&s_ring, &meta, NULL, 9));
    NZ_CHECK_EQ_INT(nz_rx_ring_count(NULL), 0);
    nz_rx_ring_get_stats(&s_ring, &stats);
    NZ_CHECK_EQ_INT(stats.produced, 1);
    NZ_CHECK_EQ_INT(stats.dropped, 0);
}

static void test_ring_full_and_wrap(void) {
    nz_rx_ring_stats_t stats;
    nz_rx_meta_t meta;
    uint8_t frame[8] = {0};
    const nz_rx_slot_t *slot;

    nz_rx_ring_init(&s_ring);
    memset(&meta, 0, sizeof(meta));
    for (uint32_t i = 0; i < NZ_RX_SLOT_COUNT; ++i) {
        frame[0] = (uint8_t) i;
        meta.session_epoch = i;
        NZ_CHECK(nz_rx_ring_push(&s_ring, &meta, frame, sizeof(frame)));
    }
    NZ_CHECK_EQ_INT(nz_rx_ring_count(&s_ring), NZ_RX_SLOT_COUNT);
    frame[0] = 0xee;
    NZ_CHECK(!nz_rx_ring_push(&s_ring, &meta, frame, sizeof(frame)));
    nz_rx_ring_get_stats(&s_ring, &stats);
    NZ_CHECK_EQ_INT(stats.produced, NZ_RX_SLOT_COUNT);
    NZ_CHECK_EQ_INT(stats.dropped, 1);
    NZ_CHECK_EQ_INT(stats.used, NZ_RX_SLOT_COUNT);
    NZ_CHECK_EQ_INT(nz_rx_ring_count(&s_ring), NZ_RX_SLOT_COUNT);

    slot = nz_rx_ring_peek(&s_ring);
    NZ_CHECK(slot != NULL);
    if (slot != NULL) {
        NZ_CHECK_EQ_INT(slot->data[0], 0);
    }
    nz_rx_ring_pop(&s_ring);
    frame[0] = 0xdd;
    meta.session_epoch = 0xdd;
    NZ_CHECK(nz_rx_ring_push(&s_ring, &meta, frame, sizeof(frame)));
    nz_rx_ring_get_stats(&s_ring, &stats);
    NZ_CHECK_EQ_INT(stats.produced, NZ_RX_SLOT_COUNT + 1u);
    NZ_CHECK_EQ_INT(stats.dropped, 1);
    NZ_CHECK_EQ_INT(nz_rx_ring_count(&s_ring), NZ_RX_SLOT_COUNT);

    for (uint32_t i = 1; i <= NZ_RX_SLOT_COUNT; ++i) {
        slot = nz_rx_ring_peek(&s_ring);
        NZ_CHECK(slot != NULL);
        if (slot != NULL) {
            NZ_CHECK_EQ_INT(slot->data[0], i == NZ_RX_SLOT_COUNT ? 0xdd : i);
            NZ_CHECK_EQ_INT(slot->meta.session_epoch, i == NZ_RX_SLOT_COUNT ? 0xdd : i);
        }
        nz_rx_ring_pop(&s_ring);
    }
    NZ_CHECK(nz_rx_ring_peek(&s_ring) == NULL);

    for (uint32_t i = 0; i < NZ_RX_SLOT_COUNT + 9u; ++i) {
        frame[0] = (uint8_t) (i + 1u);
        meta.session_epoch = i;
        NZ_CHECK(nz_rx_ring_push(&s_ring, &meta, frame, sizeof(frame)));
        slot = nz_rx_ring_peek(&s_ring);
        NZ_CHECK(slot != NULL);
        if (slot != NULL) {
            NZ_CHECK_EQ_INT(slot->data[0], i + 1u);
        }
        nz_rx_ring_pop(&s_ring);
    }
    NZ_CHECK(nz_rx_ring_peek(&s_ring) == NULL);
}

static void test_ring_truncation(void) {
    nz_rx_meta_t meta;
    nz_rx_ring_stats_t stats;
    const nz_rx_slot_t *slot;
    uint8_t large[NZ_RX_SLOT_BYTES + 33u];

    nz_rx_ring_init(&s_ring);
    for (size_t i = 0; i < sizeof(large); ++i) {
        large[i] = (uint8_t) (i * 7u + 3u);
    }
    memset(&meta, 0, sizeof(meta));
    meta.session_epoch = 5;
    NZ_CHECK(nz_rx_ring_push(&s_ring, &meta, large, sizeof(large)));
    slot = nz_rx_ring_peek(&s_ring);
    NZ_CHECK(slot != NULL);
    if (slot != NULL) {
        NZ_CHECK_EQ_INT(slot->meta.wire_len, sizeof(large));
        NZ_CHECK_EQ_INT(slot->meta.captured_len, NZ_RX_SLOT_BYTES);
        NZ_CHECK_EQ_INT(slot->meta.truncated, 1);
        NZ_CHECK(memcmp(slot->data, large, NZ_RX_SLOT_BYTES) == 0);
    }
    nz_rx_ring_get_stats(&s_ring, &stats);
    NZ_CHECK_EQ_INT(stats.truncated, 1);
    NZ_CHECK_EQ_INT(stats.produced, 1);
    nz_rx_ring_pop(&s_ring);
}

static void test_hopper_order_timing(void) {
    nz_channel_hopper_t hopper;
    const uint8_t channels[4] = {11, 6, 11, 1};
    uint8_t channel = 0;

    NZ_CHECK_EQ_INT(nz_channel_hopper_init(&hopper, channels, 4, 500, 1000), NZ_OK);
    NZ_CHECK_EQ_INT(hopper.count, 3);
    NZ_CHECK_EQ_INT(hopper.channels[0], 1);
    NZ_CHECK_EQ_INT(hopper.channels[1], 6);
    NZ_CHECK_EQ_INT(hopper.channels[2], 11);
    NZ_CHECK_EQ_INT(nz_channel_hopper_current(&hopper), 1);
    NZ_CHECK(!nz_channel_hopper_poll(&hopper, 1499, &channel));
    NZ_CHECK_EQ_INT(channel, 1);
    NZ_CHECK(nz_channel_hopper_poll(&hopper, 1500, &channel));
    NZ_CHECK_EQ_INT(channel, 6);
    NZ_CHECK(!nz_channel_hopper_poll(&hopper, 1999, &channel));
    NZ_CHECK_EQ_INT(channel, 6);
    NZ_CHECK(nz_channel_hopper_poll(&hopper, 2000, &channel));
    NZ_CHECK_EQ_INT(channel, 11);
    NZ_CHECK(nz_channel_hopper_poll(&hopper, 2500, &channel));
    NZ_CHECK_EQ_INT(channel, 1);

    NZ_CHECK(nz_channel_hopper_poll(&hopper, 10000, &channel));
    NZ_CHECK_EQ_INT(channel, 6);
    NZ_CHECK(!nz_channel_hopper_poll(&hopper, 10000, &channel));
    NZ_CHECK_EQ_INT(channel, 6);
    NZ_CHECK(!nz_channel_hopper_poll(&hopper, 10499, &channel));
    NZ_CHECK(nz_channel_hopper_poll(&hopper, 10500, &channel));
    NZ_CHECK_EQ_INT(channel, 11);
}

static void test_hopper_validation_and_wrap(void) {
    nz_channel_hopper_t hopper;
    const uint8_t valid[2] = {6, 11};
    const uint8_t one[1] = {6};
    const uint8_t too_many[NZ_LAB_MAX_CHANNELS + 1u] = {1, 2, 3, 4, 5, 6, 7, 8, 9};
    const uint8_t bad_zero[1] = {0};
    const uint8_t bad_high[1] = {12};
    uint8_t channel = 0;

    NZ_CHECK_EQ_INT(nz_channel_hopper_init(NULL, valid, 2, 500, 0), NZ_ERR_INVALID_ARG);
    NZ_CHECK_EQ_INT(nz_channel_hopper_init(&hopper, NULL, 2, 500, 0), NZ_ERR_INVALID_ARG);
    NZ_CHECK_EQ_INT(nz_channel_hopper_init(&hopper, valid, 0, 500, 0), NZ_ERR_INVALID_ARG);
    NZ_CHECK(!hopper.initialized);
    NZ_CHECK_EQ_INT(nz_channel_hopper_current(&hopper), 0);
    NZ_CHECK_EQ_INT(nz_channel_hopper_init(&hopper, too_many, NZ_LAB_MAX_CHANNELS + 1u, 500, 0),
                    NZ_ERR_INVALID_ARG);
    NZ_CHECK_EQ_INT(nz_channel_hopper_init(&hopper, bad_zero, 1, 500, 0), NZ_ERR_INVALID_ARG);
    NZ_CHECK_EQ_INT(nz_channel_hopper_init(&hopper, bad_high, 1, 500, 0), NZ_ERR_INVALID_ARG);
    NZ_CHECK_EQ_INT(nz_channel_hopper_init(&hopper, valid, 2, NZ_HOPPER_DWELL_MIN_MS - 1u, 0),
                    NZ_ERR_INVALID_ARG);
    NZ_CHECK_EQ_INT(nz_channel_hopper_init(&hopper, valid, 2, NZ_HOPPER_DWELL_MAX_MS + 1u, 0),
                    NZ_ERR_INVALID_ARG);

    NZ_CHECK_EQ_INT(nz_channel_hopper_init(&hopper, one, 1, 100, 0), NZ_OK);
    NZ_CHECK(!nz_channel_hopper_poll(&hopper, 99, &channel));
    NZ_CHECK(nz_channel_hopper_poll(&hopper, 100, &channel));
    NZ_CHECK_EQ_INT(channel, 6);

    NZ_CHECK_EQ_INT(nz_channel_hopper_init(&hopper, valid, 2, 500, UINT32_MAX - 200u), NZ_OK);
    NZ_CHECK(!nz_channel_hopper_poll(&hopper, 298, &channel));
    NZ_CHECK_EQ_INT(channel, 6);
    NZ_CHECK(nz_channel_hopper_poll(&hopper, 299, &channel));
    NZ_CHECK_EQ_INT(channel, 11);
    NZ_CHECK(!nz_channel_hopper_poll(&hopper, 798, &channel));
    NZ_CHECK(nz_channel_hopper_poll(&hopper, 799, &channel));
    NZ_CHECK_EQ_INT(channel, 6);
}

void nz_test_ring_hopper(void) {
    test_ring_order_and_stats();
    test_ring_full_and_wrap();
    test_ring_truncation();
    test_hopper_order_timing();
    test_hopper_validation_and_wrap();
}
