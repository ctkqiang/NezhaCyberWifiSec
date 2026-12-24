#include "nz_selftest.h"

#include "fake_radio.h"
#include "nz_engine.h"
#include "nz_80211.h"
#include "test_support.h"

#include <string.h>

static nz_engine_t s_engine;
static nz_fake_radio_t s_fake_radio;
static nz_radio_t s_radio;
static nz_test_capture_t s_output_capture;
static nz_telemetry_t s_telemetry;

static void setup_engine(void) {
    nz_test_capture_init(&s_output_capture);
    nz_fake_radio_init(&s_fake_radio, &s_radio);
    nz_telemetry_init(&s_telemetry, nz_test_capture_write, &s_output_capture);
    NZ_CHECK_EQ_INT(nz_engine_init(&s_engine, &s_radio, nz_test_profiles, 2, &s_telemetry), NZ_OK);
}

static size_t build_frame(uint8_t frame[26],
                          const nz_lab_profile_t *profile,
                          size_t station_index,
                          uint16_t sequence_number) {
    nz_deauth_parameters_t parameters;
    size_t length = 0;

    memset(&parameters, 0, sizeof(parameters));
    parameters.bssid = profile->bssid;
    parameters.station = profile->stations[station_index];
    parameters.sequence_number = sequence_number;
    parameters.reason_code = NZ_80211_REASON_CLASS3;
    if (nz_80211_build_deauth(&parameters, frame, 26, &length) != NZ_OK) {
        return 0;
    }
    return length;
}

static size_t build_beacon(uint8_t frame[24], size_t profile_index, uint16_t sequence_number) {
    const nz_lab_profile_t *profile = &nz_test_profiles[profile_index];
    return nz_test_build_management_frame(frame,
                                          24,
                                          8,
                                          &profile->bssid,
                                          &profile->bssid,
                                          &profile->bssid,
                                          sequence_number);
}

static size_t build_sniff_deauth(uint8_t frame[26],
                                 size_t profile_index,
                                 uint16_t sequence_number) {
    const nz_lab_profile_t *profile = &nz_test_profiles[profile_index];
    size_t length;

    length = nz_test_build_management_frame(frame,
                                            26,
                                            12,
                                            &profile->stations[0],
                                            &profile->bssid,
                                            &profile->bssid,
                                            sequence_number);
    if (length != 24) {
        return 0;
    }
    frame[24] = 7;
    frame[25] = 0;
    return 26;
}

static void test_survey_capture_and_hop(void) {
    nz_engine_snapshot_t snapshot;
    uint8_t frame[26];
    uint8_t small[3] = {1, 2, 3};
    size_t length;
    const nz_lab_profile_t *profile_a = &nz_test_profiles[0];
    const nz_mac_address_t unrelated_bssid =
        NZ_MAC_ADDRESS_INITIALIZER(0x02, 0x00, 0x00, 0x00, 0x00, 0x03);

    setup_engine();
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.state, NZ_LAB_LOCKED);
    NZ_CHECK(snapshot.lab_build_enabled);
    NZ_CHECK(snapshot.active_transmit_build_enabled);
    NZ_CHECK(snapshot.raw_deauth_declared);
    NZ_CHECK_EQ_INT(snapshot.profile_count, 2);
    NZ_CHECK_EQ_INT(snapshot.receive_ring_capacity, NZ_RECEIVE_SLOT_COUNT);
    NZ_CHECK_EQ_INT(snapshot.receive_ring_static_bytes, sizeof(nz_receive_ring_t));
    NZ_CHECK(strcmp(snapshot.radio_name, "fake-radio") == 0);

    s_fake_radio.current_time_milliseconds = 1000;
    NZ_CHECK_EQ_INT(nz_engine_begin_survey(&s_engine, 500), NZ_OK);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.state, NZ_LAB_SURVEY);
    NZ_CHECK_EQ_INT(snapshot.current_channel, 6);
    NZ_CHECK(snapshot.radio_receive_active);
    NZ_CHECK_EQ_INT(snapshot.channel_switch_count, 1);
    NZ_CHECK_EQ_INT(s_fake_radio.set_channel_call_count, 1);
    NZ_CHECK_EQ_INT(s_fake_radio.receive_start_call_count, 1);
    NZ_CHECK(s_fake_radio.receive_enabled);
    NZ_CHECK_EQ_INT(snapshot.session_remaining_milliseconds, NZ_LAB_ARM_DURATION_MILLISECONDS);
    NZ_CHECK_CONTAINS(&s_output_capture, "EVENT event=channel channel=6");

    length = build_beacon(frame, 0, 10);
    NZ_CHECK_EQ_INT(length, 24);
    NZ_CHECK(nz_fake_radio_inject(&s_fake_radio, frame, length, -42, 123456));
    nz_engine_tick(&s_engine);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.matched_frame_count, 1);
    NZ_CHECK_EQ_INT(snapshot.matched_frame_count_by_profile[0], 1);
    NZ_CHECK_CONTAINS(&s_output_capture, "profile=lab-a mgmt=beacon");
    NZ_CHECK_CONTAINS(&s_output_capture, "rssi=-42");
    NZ_CHECK_CONTAINS(&s_output_capture, "ts_us=123456");

    length = nz_test_build_management_frame(frame,
                                            24,
                                            8,
                                            &profile_a->bssid,
                                            &profile_a->bssid,
                                            &unrelated_bssid,
                                            11);
    NZ_CHECK_EQ_INT(length, 24);
    NZ_CHECK(nz_fake_radio_inject(&s_fake_radio, frame, length, -50, 42));
    nz_engine_tick(&s_engine);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.matched_frame_count, 1);
    NZ_CHECK_EQ_INT(snapshot.filtered_frame_count, 1);

    NZ_CHECK(nz_fake_radio_inject(&s_fake_radio, small, sizeof(small), -60, 43));
    nz_engine_tick(&s_engine);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.malformed_frame_count, 1);

    length = build_beacon(frame, 1, 12);
    NZ_CHECK_EQ_INT(length, 24);
    NZ_CHECK(nz_fake_radio_inject(&s_fake_radio, frame, length, -55, 44));
    nz_engine_tick(&s_engine);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.matched_frame_count, 1);
    NZ_CHECK_EQ_INT(snapshot.matched_frame_count_by_profile[1], 0);
    NZ_CHECK_EQ_INT(snapshot.filtered_frame_count, 2);

    NZ_CHECK_EQ_INT(nz_engine_set_watch(&s_engine, false), NZ_OK);
    nz_test_capture_clear(&s_output_capture);
    length = build_beacon(frame, 0, 13);
    NZ_CHECK(nz_fake_radio_inject(&s_fake_radio, frame, length, -45, 45));
    nz_engine_tick(&s_engine);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.matched_frame_count, 2);
    NZ_CHECK_EQ_INT(s_output_capture.length, 0);
    NZ_CHECK_EQ_INT(nz_engine_set_watch(&s_engine, true), NZ_OK);

    s_fake_radio.current_time_milliseconds = 1499;
    nz_engine_tick(&s_engine);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.current_channel, 6);
    NZ_CHECK_EQ_INT(snapshot.channel_switch_count, 1);
    NZ_CHECK_EQ_INT(s_output_capture.length, 0);

    s_fake_radio.current_time_milliseconds = 1500;
    nz_engine_tick(&s_engine);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.current_channel, 11);
    NZ_CHECK_EQ_INT(snapshot.channel_switch_count, 2);
    NZ_CHECK_EQ_INT(s_fake_radio.current_channel, 11);
    NZ_CHECK_CONTAINS(&s_output_capture, "EVENT event=channel channel=11");

    length = build_beacon(frame, 1, 14);
    NZ_CHECK(nz_fake_radio_inject(&s_fake_radio, frame, length, -48, 46));
    nz_engine_tick(&s_engine);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.matched_frame_count, 3);
    NZ_CHECK_EQ_INT(snapshot.matched_frame_count_by_profile[1], 1);
    NZ_CHECK_CONTAINS(&s_output_capture, "profile=lab-b mgmt=beacon");

    length = build_beacon(frame, 0, 15);
    NZ_CHECK(nz_fake_radio_inject_on_channel(&s_fake_radio, frame, length, -49, 47, 6));
    nz_engine_tick(&s_engine);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.matched_frame_count, 3);
    NZ_CHECK_EQ_INT(snapshot.filtered_frame_count, 3);

    s_fake_radio.current_time_milliseconds = 11500;
    nz_engine_tick(&s_engine);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.current_channel, 6);
    NZ_CHECK_EQ_INT(snapshot.channel_switch_count, 3);
    nz_engine_tick(&s_engine);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.current_channel, 6);
    NZ_CHECK_EQ_INT(snapshot.channel_switch_count, 3);

    nz_test_capture_clear(&s_output_capture);
    s_fake_radio.current_time_milliseconds =
        1000 + (uint32_t) NZ_LAB_ARM_DURATION_MILLISECONDS + 1u;
    nz_engine_tick(&s_engine);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.state, NZ_LAB_LOCKED);
    NZ_CHECK(!snapshot.radio_receive_active);
    NZ_CHECK(!s_fake_radio.receive_enabled);
    NZ_CHECK_EQ_INT(snapshot.current_channel, 0);
    NZ_CHECK_CONTAINS(&s_output_capture, "EVENT event=session-end reason=timeout");
}

static void test_receive_backpressure_and_epochs(void) {
    nz_engine_snapshot_t snapshot;
    uint8_t frame[24];
    size_t length;

    setup_engine();
    s_fake_radio.current_time_milliseconds = 1000;
    NZ_CHECK_EQ_INT(nz_engine_arm(&s_engine, "lab-a", &nz_test_profiles[0].bssid), NZ_OK);
    length = build_beacon(frame, 0, 1);
    for (uint32_t slot_index = 0; slot_index < NZ_RECEIVE_SLOT_COUNT; ++slot_index) {
        NZ_CHECK(nz_fake_radio_inject(&s_fake_radio,
                                      frame,
                                      length,
                                      -40,
                                      (uint32_t) (slot_index + 100u)));
    }
    NZ_CHECK(!nz_fake_radio_inject(&s_fake_radio, frame, length, -40, 500));
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.receive_ring_used_slots, NZ_RECEIVE_SLOT_COUNT);
    NZ_CHECK_EQ_INT(snapshot.dropped_frame_count, 1);
    nz_engine_tick(&s_engine);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.matched_frame_count, NZ_RECEIVE_DRAIN_LIMIT);
    NZ_CHECK_EQ_INT(snapshot.telemetry_skipped_count,
                    NZ_RECEIVE_DRAIN_LIMIT - NZ_TELEMETRY_MAX_PER_TICK);
    NZ_CHECK_EQ_INT(snapshot.receive_ring_used_slots,
                    NZ_RECEIVE_SLOT_COUNT - NZ_RECEIVE_DRAIN_LIMIT);
    nz_engine_tick(&s_engine);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.matched_frame_count, NZ_RECEIVE_SLOT_COUNT);
    NZ_CHECK_EQ_INT(snapshot.telemetry_skipped_count,
                    2 * (NZ_RECEIVE_DRAIN_LIMIT - NZ_TELEMETRY_MAX_PER_TICK));
    NZ_CHECK_EQ_INT(snapshot.receive_ring_used_slots, 0);

    length = build_beacon(frame, 0, 2);
    NZ_CHECK(nz_fake_radio_inject(&s_fake_radio, frame, length, -40, 900));
    NZ_CHECK_EQ_INT(nz_engine_disarm(&s_engine), NZ_OK);
    NZ_CHECK_EQ_INT(nz_engine_arm(&s_engine, "lab-a", &nz_test_profiles[0].bssid), NZ_OK);
    nz_engine_tick(&s_engine);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.stale_frame_count, 1);
    NZ_CHECK_EQ_INT(snapshot.matched_frame_count, NZ_RECEIVE_SLOT_COUNT);
}

static void test_arm_and_deauth(void) {
    nz_engine_snapshot_t snapshot;
    uint8_t expected[26];
    uint8_t sniff[26];
    size_t length;
    const nz_lab_profile_t *profile_a = &nz_test_profiles[0];
    const nz_lab_profile_t *profile_b = &nz_test_profiles[1];
    const nz_mac_address_t unlisted =
        NZ_MAC_ADDRESS_INITIALIZER(0x02, 0x00, 0x00, 0x00, 0x00, 0x99);

    setup_engine();
    s_fake_radio.current_time_milliseconds = 5000;
    NZ_CHECK_EQ_INT(nz_engine_deauth(&s_engine, "lab-a", &profile_a->stations[0]), NZ_ERR_STATE);
    NZ_CHECK_EQ_INT(nz_engine_begin_survey(&s_engine, 500), NZ_OK);
    NZ_CHECK_EQ_INT(nz_engine_deauth(&s_engine, "lab-a", &profile_a->stations[0]), NZ_ERR_STATE);
    NZ_CHECK_EQ_INT(nz_engine_disarm(&s_engine), NZ_OK);

    NZ_CHECK_EQ_INT(nz_engine_arm(&s_engine, "lab-a", &unlisted), NZ_ERR_DENIED);
    NZ_CHECK_EQ_INT(s_fake_radio.set_channel_call_count, 1);
    NZ_CHECK_EQ_INT(nz_engine_arm(&s_engine, "lab-a", &profile_a->bssid), NZ_OK);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.state, NZ_LAB_ARMED);
    NZ_CHECK(snapshot.armed_profile == profile_a);
    NZ_CHECK_EQ_INT(snapshot.current_channel, 6);
    NZ_CHECK_EQ_INT(snapshot.transmit_remaining, NZ_TRANSMIT_SESSION_BUDGET);
    NZ_CHECK_EQ_INT(snapshot.channel_switch_count, 2);
    NZ_CHECK_EQ_INT(nz_engine_arm(&s_engine, "lab-a", &profile_a->bssid), NZ_ERR_STATE);
    NZ_CHECK_EQ_INT(nz_engine_begin_survey(&s_engine, 500), NZ_ERR_STATE);

    NZ_CHECK_EQ_INT(nz_engine_deauth(&s_engine, "lab-a", &profile_a->stations[0]), NZ_OK);
    NZ_CHECK_EQ_INT(s_fake_radio.transmit_call_count, 1);
    NZ_CHECK_EQ_INT(s_fake_radio.transmit_channel, 6);
    NZ_CHECK_EQ_INT(s_fake_radio.transmit_frame_length, 26);
    NZ_CHECK_EQ_INT(build_frame(expected, profile_a, 0, 0), 26);
    NZ_CHECK(memcmp(s_fake_radio.transmit_frame_bytes, expected, 26) == 0);
    NZ_CHECK_CONTAINS(&s_output_capture, "EVENT event=channel channel=6");
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.transmit_queued_count, 1);
    NZ_CHECK_EQ_INT(snapshot.transmit_failed_count, 0);
    NZ_CHECK_EQ_INT(snapshot.transmit_attempts, 1);
    NZ_CHECK_EQ_INT(snapshot.transmit_remaining, NZ_TRANSMIT_SESSION_BUDGET - 1);

    NZ_CHECK_EQ_INT(nz_engine_deauth(&s_engine, "lab-a", &profile_a->stations[0]),
                    NZ_ERR_RATE_LIMIT);
    NZ_CHECK_EQ_INT(s_fake_radio.transmit_call_count, 1);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.transmit_attempts, 1);

    s_fake_radio.current_time_milliseconds = 5250;
    NZ_CHECK_EQ_INT(nz_engine_deauth(&s_engine, "lab-a", &profile_a->stations[0]), NZ_OK);
    NZ_CHECK_EQ_INT(s_fake_radio.transmit_call_count, 2);
    NZ_CHECK_EQ_INT(build_frame(expected, profile_a, 0, 1), 26);
    NZ_CHECK(memcmp(s_fake_radio.transmit_frame_bytes, expected, 26) == 0);
    NZ_CHECK_EQ_INT(s_fake_radio.transmit_frame_bytes[22], 0x10);
    NZ_CHECK_EQ_INT(s_fake_radio.transmit_frame_bytes[23], 0x00);

    s_fake_radio.current_time_milliseconds = 5500;
    NZ_CHECK_EQ_INT(nz_engine_deauth(&s_engine, "lab-a", &unlisted), NZ_ERR_DENIED);
    NZ_CHECK_EQ_INT(nz_engine_deauth(&s_engine, "lab-a", &profile_b->stations[0]), NZ_ERR_DENIED);
    NZ_CHECK_EQ_INT(nz_engine_deauth(&s_engine, "lab-b", &profile_a->stations[0]), NZ_ERR_DENIED);
    NZ_CHECK_EQ_INT(s_fake_radio.transmit_call_count, 2);

    length = build_sniff_deauth(sniff, 0, 9);
    NZ_CHECK_EQ_INT(length, 26);
    NZ_CHECK(nz_fake_radio_inject(&s_fake_radio, sniff, length, -47, 777));
    nz_engine_tick(&s_engine);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.matched_frame_count, 1);
    NZ_CHECK_CONTAINS(&s_output_capture, "mgmt=deauth");
    NZ_CHECK_CONTAINS(&s_output_capture, "reason=7");

    length = build_beacon(sniff, 1, 10);
    NZ_CHECK(nz_fake_radio_inject(&s_fake_radio, sniff, length, -47, 778));
    nz_engine_tick(&s_engine);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.filtered_frame_count, 1);

    NZ_CHECK_EQ_INT(nz_engine_disarm(&s_engine), NZ_OK);
    NZ_CHECK_EQ_INT(nz_engine_deauth(&s_engine, "lab-a", &profile_a->stations[0]), NZ_ERR_STATE);
}

static void test_budget_and_ttl(void) {
    nz_engine_snapshot_t snapshot;
    const nz_lab_profile_t *profile_a = &nz_test_profiles[0];

    setup_engine();
    s_fake_radio.current_time_milliseconds = 10000;
    NZ_CHECK_EQ_INT(nz_engine_arm(&s_engine, "lab-a", &profile_a->bssid), NZ_OK);
    for (uint32_t attempt_index = 0; attempt_index < (uint32_t) NZ_TRANSMIT_SESSION_BUDGET;
         ++attempt_index) {
        NZ_CHECK_EQ_INT(nz_engine_deauth(&s_engine, "lab-a", &profile_a->stations[0]), NZ_OK);
        nz_engine_snapshot(&s_engine, &snapshot);
        NZ_CHECK_EQ_INT(snapshot.transmit_remaining,
                        NZ_TRANSMIT_SESSION_BUDGET - attempt_index - 1u);
        s_fake_radio.current_time_milliseconds += NZ_TRANSMIT_MINIMUM_INTERVAL_MILLISECONDS;
    }
    NZ_CHECK_EQ_INT(s_fake_radio.transmit_call_count, NZ_TRANSMIT_SESSION_BUDGET);
    NZ_CHECK_EQ_INT(nz_engine_deauth(&s_engine, "lab-a", &profile_a->stations[0]), NZ_ERR_BUDGET);
    NZ_CHECK_EQ_INT(s_fake_radio.transmit_call_count, NZ_TRANSMIT_SESSION_BUDGET);

    NZ_CHECK_EQ_INT(nz_engine_disarm(&s_engine), NZ_OK);
    s_fake_radio.current_time_milliseconds = 20000;
    NZ_CHECK_EQ_INT(nz_engine_arm(&s_engine, "lab-a", &profile_a->bssid), NZ_OK);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.transmit_remaining, NZ_TRANSMIT_SESSION_BUDGET);
    NZ_CHECK_EQ_INT(nz_engine_deauth(&s_engine, "lab-a", &profile_a->stations[0]), NZ_OK);

    nz_test_capture_clear(&s_output_capture);
    s_fake_radio.current_time_milliseconds = 20000 + (uint32_t) NZ_LAB_ARM_DURATION_MILLISECONDS;
    nz_engine_tick(&s_engine);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.state, NZ_LAB_LOCKED);
    NZ_CHECK_EQ_INT(nz_engine_deauth(&s_engine, "lab-a", &profile_a->stations[0]), NZ_ERR_STATE);
}

static void test_failures_and_recovery(void) {
    nz_engine_snapshot_t snapshot;
    nz_engine_t empty_engine;
    const nz_lab_profile_t *profile_a = &nz_test_profiles[0];
    uint32_t initial_transmit_call_count;
    uint32_t initial_receive_stop_call_count;

    setup_engine();
    s_fake_radio.current_time_milliseconds = 1000;
    nz_fake_radio_set_capabilities(&s_radio, NZ_RADIO_CAP_PROMISCUOUS);
    s_engine.radio = s_radio;
    NZ_CHECK_EQ_INT(nz_engine_arm(&s_engine, "lab-a", &profile_a->bssid), NZ_OK);
    NZ_CHECK_EQ_INT(nz_engine_deauth(&s_engine, "lab-a", &profile_a->stations[0]), NZ_ERR_BACKEND);
    NZ_CHECK_EQ_INT(s_fake_radio.transmit_call_count, 0);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK(!snapshot.raw_deauth_declared);
    NZ_CHECK_EQ_INT(snapshot.transmit_attempts, 0);
    NZ_CHECK_EQ_INT(nz_engine_disarm(&s_engine), NZ_OK);
    nz_fake_radio_set_capabilities(&s_radio,
                                   NZ_RADIO_CAP_PROMISCUOUS | NZ_RADIO_CAP_RAW_DEAUTH_DECLARED);
    s_engine.radio = s_radio;

    s_fake_radio.set_channel_result = NZ_ERR_BACKEND;
    NZ_CHECK_EQ_INT(nz_engine_arm(&s_engine, "lab-a", &profile_a->bssid), NZ_ERR_BACKEND);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.state, NZ_LAB_LOCKED);
    NZ_CHECK(!snapshot.radio_receive_active);
    s_fake_radio.set_channel_result = NZ_OK;

    s_fake_radio.receive_start_result = NZ_ERR_BACKEND;
    NZ_CHECK_EQ_INT(nz_engine_arm(&s_engine, "lab-a", &profile_a->bssid), NZ_ERR_BACKEND);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.state, NZ_LAB_LOCKED);
    NZ_CHECK(!snapshot.radio_receive_active);
    NZ_CHECK(!s_fake_radio.receive_enabled);
    NZ_CHECK_EQ_INT(snapshot.current_channel, 0);
    s_fake_radio.receive_start_result = NZ_OK;

    NZ_CHECK_EQ_INT(nz_engine_arm(&s_engine, "lab-a", &profile_a->bssid), NZ_OK);
    initial_transmit_call_count = s_fake_radio.transmit_call_count;
    s_fake_radio.transmit_result = NZ_ERR_BACKEND;
    NZ_CHECK_EQ_INT(nz_engine_deauth(&s_engine, "lab-a", &profile_a->stations[0]), NZ_ERR_BACKEND);
    NZ_CHECK_EQ_INT(s_fake_radio.transmit_call_count, initial_transmit_call_count + 1u);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.transmit_failed_count, 1);
    NZ_CHECK_EQ_INT(snapshot.transmit_queued_count, 0);
    NZ_CHECK_EQ_INT(snapshot.transmit_attempts, 1);
    s_fake_radio.transmit_result = NZ_OK;

    s_fake_radio.current_time_milliseconds += NZ_TRANSMIT_MINIMUM_INTERVAL_MILLISECONDS;
    initial_receive_stop_call_count = s_fake_radio.receive_stop_call_count;
    s_fake_radio.receive_stop_result = NZ_ERR_BACKEND;
    NZ_CHECK_EQ_INT(nz_engine_disarm(&s_engine), NZ_ERR_BACKEND);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.state, NZ_LAB_LOCKED);
    NZ_CHECK(snapshot.radio_receive_active);
    NZ_CHECK(s_fake_radio.receive_enabled);
    nz_engine_tick(&s_engine);
    NZ_CHECK(s_fake_radio.receive_enabled);
    s_fake_radio.receive_stop_result = NZ_OK;
    nz_engine_tick(&s_engine);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK(!snapshot.radio_receive_active);
    NZ_CHECK(!s_fake_radio.receive_enabled);
    NZ_CHECK_EQ_INT(s_fake_radio.receive_stop_call_count, initial_receive_stop_call_count + 3u);
    NZ_CHECK_EQ_INT(snapshot.current_channel, 0);

    NZ_CHECK_EQ_INT(nz_engine_init(&empty_engine, NULL, nz_test_profiles, 2, &s_telemetry), NZ_OK);
    nz_engine_snapshot(&empty_engine, &snapshot);
    NZ_CHECK(!snapshot.radio_present);
    NZ_CHECK_EQ_INT(snapshot.state, NZ_LAB_LOCKED);
    NZ_CHECK_EQ_INT(nz_engine_begin_survey(&empty_engine, 500), NZ_ERR_UNSUPPORTED);
    NZ_CHECK_EQ_INT(nz_engine_arm(&empty_engine, "lab-a", &profile_a->bssid), NZ_ERR_UNSUPPORTED);
    NZ_CHECK_EQ_INT(nz_engine_disarm(&empty_engine), NZ_OK);
    NZ_CHECK_EQ_INT(nz_engine_set_watch(NULL, true), NZ_ERR_INVALID_ARG);

    NZ_CHECK_EQ_INT(nz_engine_init(&empty_engine,
                                   &s_radio,
                                   nz_test_profiles,
                                   NZ_LAB_MAX_PROFILES + 1u,
                                   &s_telemetry),
                    NZ_ERR_INVALID_PROFILE);
    nz_engine_snapshot(&empty_engine, &snapshot);
    NZ_CHECK(!snapshot.initialized);
}

static void test_hop_failure(void) {
    nz_engine_snapshot_t snapshot;
    uint8_t frame[24];
    size_t length;

    setup_engine();
    s_fake_radio.current_time_milliseconds = 0;
    NZ_CHECK_EQ_INT(nz_engine_begin_survey(&s_engine, 500), NZ_OK);
    length = build_beacon(frame, 0, 1);
    NZ_CHECK(nz_fake_radio_inject(&s_fake_radio, frame, length, -40, 1));
    s_fake_radio.set_channel_result = NZ_ERR_BACKEND;
    s_fake_radio.current_time_milliseconds = 500;
    nz_engine_tick(&s_engine);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.state, NZ_LAB_LOCKED);
    NZ_CHECK(!snapshot.radio_receive_active);
    NZ_CHECK_EQ_INT(snapshot.current_channel, 0);
    NZ_CHECK_EQ_INT(snapshot.matched_frame_count, 1);
    NZ_CHECK_CONTAINS(&s_output_capture, "session-end reason=hop-error");
}

void nz_test_engine(void) {
    test_survey_capture_and_hop();
    test_receive_backpressure_and_epochs();
    test_arm_and_deauth();
    test_budget_and_ttl();
    test_failures_and_recovery();
    test_hop_failure();
}
