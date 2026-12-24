#include "nz_selftest.h"

#include "fake_radio.h"
#include "nz_channel_hopper.h"
#include "nz_receive_ring.h"
#include "test_support.h"

#include <string.h>

static nz_receive_ring_t s_receive_ring;

static void test_receive_ring_order_and_statistics(void) {
    nz_receive_metadata_t metadata;
    nz_receive_ring_statistics_t statistics;
    const nz_receive_slot_t *receive_slot;
    uint8_t frame[16] = {0};

    memset(&s_receive_ring, 0x5a, sizeof(s_receive_ring));
    nz_receive_ring_init(&s_receive_ring);
    nz_receive_ring_get_statistics(&s_receive_ring, &statistics);
    NZ_CHECK_EQ_INT(statistics.capacity, NZ_RECEIVE_SLOT_COUNT);
    NZ_CHECK_EQ_INT(statistics.used_slot_count, 0);
    NZ_CHECK_EQ_INT(statistics.enqueued_frame_count, 0);
    NZ_CHECK_EQ_INT(statistics.dropped_frame_count, 0);
    NZ_CHECK_EQ_INT(statistics.truncated_frame_count, 0);
    NZ_CHECK(nz_receive_ring_peek(&s_receive_ring) == NULL);
    NZ_CHECK_EQ_INT(nz_receive_ring_count(&s_receive_ring), 0);
    nz_receive_ring_pop(&s_receive_ring);

    memset(&metadata, 0, sizeof(metadata));
    metadata.session_epoch = 77;
    metadata.timestamp_microseconds = 123456;
    metadata.rssi = -61;
    metadata.channel = 6;
    metadata.wire_length = 0xffff;
    metadata.captured_length = 0xffff;
    metadata.truncated = 99;

    frame[0] = 0xc0;
    frame[1] = 0x00;
    frame[2] = 0xaa;
    NZ_CHECK(nz_receive_ring_push(&s_receive_ring, &metadata, frame, 9));
    receive_slot = nz_receive_ring_peek(&s_receive_ring);
    NZ_CHECK(receive_slot != NULL);
    if (receive_slot != NULL) {
        NZ_CHECK_EQ_INT(receive_slot->metadata.session_epoch, 77);
        NZ_CHECK_EQ_INT(receive_slot->metadata.timestamp_microseconds, 123456);
        NZ_CHECK_EQ_INT(receive_slot->metadata.rssi, -61);
        NZ_CHECK_EQ_INT(receive_slot->metadata.channel, 6);
        NZ_CHECK_EQ_INT(receive_slot->metadata.wire_length, 9);
        NZ_CHECK_EQ_INT(receive_slot->metadata.captured_length, 9);
        NZ_CHECK_EQ_INT(receive_slot->metadata.truncated, 0);
        NZ_CHECK(memcmp(receive_slot->frame_bytes, frame, 9) == 0);
    }
    NZ_CHECK_EQ_INT(nz_receive_ring_count(&s_receive_ring), 1);
    nz_receive_ring_get_statistics(&s_receive_ring, &statistics);
    NZ_CHECK_EQ_INT(statistics.enqueued_frame_count, 1);
    NZ_CHECK_EQ_INT(statistics.used_slot_count, 1);
    nz_receive_ring_pop(&s_receive_ring);
    NZ_CHECK(nz_receive_ring_peek(&s_receive_ring) == NULL);
    NZ_CHECK_EQ_INT(nz_receive_ring_count(&s_receive_ring), 0);

    NZ_CHECK(!nz_receive_ring_push(NULL, &metadata, frame, 9));
    NZ_CHECK(!nz_receive_ring_push(&s_receive_ring, NULL, frame, 9));
    NZ_CHECK(!nz_receive_ring_push(&s_receive_ring, &metadata, NULL, 9));
    NZ_CHECK_EQ_INT(nz_receive_ring_count(NULL), 0);
    nz_receive_ring_get_statistics(&s_receive_ring, &statistics);
    NZ_CHECK_EQ_INT(statistics.enqueued_frame_count, 1);
    NZ_CHECK_EQ_INT(statistics.dropped_frame_count, 0);
}

static void test_receive_ring_full_and_wrap(void) {
    nz_receive_ring_statistics_t statistics;
    nz_receive_metadata_t metadata;
    uint8_t frame[8] = {0};
    const nz_receive_slot_t *receive_slot;

    nz_receive_ring_init(&s_receive_ring);
    memset(&metadata, 0, sizeof(metadata));
    for (uint32_t slot_index = 0; slot_index < NZ_RECEIVE_SLOT_COUNT; ++slot_index) {
        frame[0] = (uint8_t) slot_index;
        metadata.session_epoch = slot_index;
        NZ_CHECK(nz_receive_ring_push(&s_receive_ring, &metadata, frame, sizeof(frame)));
    }
    NZ_CHECK_EQ_INT(nz_receive_ring_count(&s_receive_ring), NZ_RECEIVE_SLOT_COUNT);
    frame[0] = 0xee;
    NZ_CHECK(!nz_receive_ring_push(&s_receive_ring, &metadata, frame, sizeof(frame)));
    nz_receive_ring_get_statistics(&s_receive_ring, &statistics);
    NZ_CHECK_EQ_INT(statistics.enqueued_frame_count, NZ_RECEIVE_SLOT_COUNT);
    NZ_CHECK_EQ_INT(statistics.dropped_frame_count, 1);
    NZ_CHECK_EQ_INT(statistics.used_slot_count, NZ_RECEIVE_SLOT_COUNT);
    NZ_CHECK_EQ_INT(nz_receive_ring_count(&s_receive_ring), NZ_RECEIVE_SLOT_COUNT);

    receive_slot = nz_receive_ring_peek(&s_receive_ring);
    NZ_CHECK(receive_slot != NULL);
    if (receive_slot != NULL) {
        NZ_CHECK_EQ_INT(receive_slot->frame_bytes[0], 0);
    }
    nz_receive_ring_pop(&s_receive_ring);
    frame[0] = 0xdd;
    metadata.session_epoch = 0xdd;
    NZ_CHECK(nz_receive_ring_push(&s_receive_ring, &metadata, frame, sizeof(frame)));
    nz_receive_ring_get_statistics(&s_receive_ring, &statistics);
    NZ_CHECK_EQ_INT(statistics.enqueued_frame_count, NZ_RECEIVE_SLOT_COUNT + 1u);
    NZ_CHECK_EQ_INT(statistics.dropped_frame_count, 1);
    NZ_CHECK_EQ_INT(nz_receive_ring_count(&s_receive_ring), NZ_RECEIVE_SLOT_COUNT);

    for (uint32_t slot_index = 1; slot_index <= NZ_RECEIVE_SLOT_COUNT; ++slot_index) {
        receive_slot = nz_receive_ring_peek(&s_receive_ring);
        NZ_CHECK(receive_slot != NULL);
        if (receive_slot != NULL) {
            NZ_CHECK_EQ_INT(receive_slot->frame_bytes[0],
                            slot_index == NZ_RECEIVE_SLOT_COUNT ? 0xdd : slot_index);
            NZ_CHECK_EQ_INT(receive_slot->metadata.session_epoch,
                            slot_index == NZ_RECEIVE_SLOT_COUNT ? 0xdd : slot_index);
        }
        nz_receive_ring_pop(&s_receive_ring);
    }
    NZ_CHECK(nz_receive_ring_peek(&s_receive_ring) == NULL);

    for (uint32_t iteration_index = 0; iteration_index < NZ_RECEIVE_SLOT_COUNT + 9u;
         ++iteration_index) {
        frame[0] = (uint8_t) (iteration_index + 1u);
        metadata.session_epoch = iteration_index;
        NZ_CHECK(nz_receive_ring_push(&s_receive_ring, &metadata, frame, sizeof(frame)));
        receive_slot = nz_receive_ring_peek(&s_receive_ring);
        NZ_CHECK(receive_slot != NULL);
        if (receive_slot != NULL) {
            NZ_CHECK_EQ_INT(receive_slot->frame_bytes[0], iteration_index + 1u);
        }
        nz_receive_ring_pop(&s_receive_ring);
    }
    NZ_CHECK(nz_receive_ring_peek(&s_receive_ring) == NULL);
}

static void test_receive_ring_truncation(void) {
    nz_receive_metadata_t metadata;
    nz_receive_ring_statistics_t statistics;
    const nz_receive_slot_t *receive_slot;
    uint8_t large[NZ_RECEIVE_SLOT_BYTES + 33u];

    nz_receive_ring_init(&s_receive_ring);
    for (size_t byte_index = 0; byte_index < sizeof(large); ++byte_index) {
        large[byte_index] = (uint8_t) (byte_index * 7u + 3u);
    }
    memset(&metadata, 0, sizeof(metadata));
    metadata.session_epoch = 5;
    NZ_CHECK(nz_receive_ring_push(&s_receive_ring, &metadata, large, sizeof(large)));
    receive_slot = nz_receive_ring_peek(&s_receive_ring);
    NZ_CHECK(receive_slot != NULL);
    if (receive_slot != NULL) {
        NZ_CHECK_EQ_INT(receive_slot->metadata.wire_length, sizeof(large));
        NZ_CHECK_EQ_INT(receive_slot->metadata.captured_length, NZ_RECEIVE_SLOT_BYTES);
        NZ_CHECK_EQ_INT(receive_slot->metadata.truncated, 1);
        NZ_CHECK(memcmp(receive_slot->frame_bytes, large, NZ_RECEIVE_SLOT_BYTES) == 0);
    }
    nz_receive_ring_get_statistics(&s_receive_ring, &statistics);
    NZ_CHECK_EQ_INT(statistics.truncated_frame_count, 1);
    NZ_CHECK_EQ_INT(statistics.enqueued_frame_count, 1);
    nz_receive_ring_pop(&s_receive_ring);
}

static void test_channel_hopper_order_and_timing(void) {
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

static void test_channel_hopper_validation_and_wrap(void) {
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
    NZ_CHECK_EQ_INT(
        nz_channel_hopper_init(&hopper, valid, 2, NZ_HOPPER_MINIMUM_DWELL_MILLISECONDS - 1u, 0),
        NZ_ERR_INVALID_ARG);
    NZ_CHECK_EQ_INT(
        nz_channel_hopper_init(&hopper, valid, 2, NZ_HOPPER_MAXIMUM_DWELL_MILLISECONDS + 1u, 0),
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
    test_receive_ring_order_and_statistics();
    test_receive_ring_full_and_wrap();
    test_receive_ring_truncation();
    test_channel_hopper_order_and_timing();
    test_channel_hopper_validation_and_wrap();
}
