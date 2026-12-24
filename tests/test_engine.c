#include "nz_selftest.h"

#include "fake_radio.h"
#include "nz_engine.h"
#include "nz_80211.h"
#include "test_support.h"

#include <string.h>

static nz_engine_t s_engine;
static nz_fake_radio_t s_fake;
static nz_radio_t s_radio;
static nz_test_capture_t s_capture;
static nz_telemetry_t s_telemetry;

static void setup_engine(void) {
    nz_test_capture_init(&s_capture);
    nz_fake_radio_init(&s_fake, &s_radio);
    nz_telemetry_init(&s_telemetry, nz_test_capture_write, &s_capture);
    NZ_CHECK_EQ_INT(nz_engine_init(&s_engine, &s_radio, nz_test_profiles, 2, &s_telemetry), NZ_OK);
}

static size_t build_frame(uint8_t frame[26],
                          const nz_lab_profile_t *profile,
                          size_t station_index,
                          uint16_t sequence_number) {
    nz_deauth_params_t params;
    size_t len = 0;

    memset(&params, 0, sizeof(params));
    params.bssid = profile->bssid;
    params.station = profile->stations[station_index];
    params.sequence_number = sequence_number;
    params.reason_code = NZ_80211_REASON_CLASS3;
    if (nz_80211_build_deauth(&params, frame, 26, &len) != NZ_OK) {
        return 0;
    }
    return len;
}

static size_t build_beacon(uint8_t frame[24], size_t profile_index, uint16_t sequence_number) {
    const nz_lab_profile_t *profile = &nz_test_profiles[profile_index];
    return nz_test_build_mgmt(frame,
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
    size_t len;

    len = nz_test_build_mgmt(frame,
                             26,
                             12,
                             &profile->stations[0],
                             &profile->bssid,
                             &profile->bssid,
                             sequence_number);
    if (len != 24) {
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
    size_t len;
    const nz_lab_profile_t *profile_a = &nz_test_profiles[0];
    const nz_mac_t unrelated_bssid = NZ_MAC_INIT(0x02, 0x00, 0x00, 0x00, 0x00, 0x03);

    setup_engine();
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.state, NZ_LAB_LOCKED);
    NZ_CHECK(snapshot.lab_build_enabled);
    NZ_CHECK(snapshot.active_tx_build_enabled);
    NZ_CHECK(snapshot.raw_deauth_declared);
    NZ_CHECK_EQ_INT(snapshot.profile_count, 2);
    NZ_CHECK_EQ_INT(snapshot.ring_capacity, NZ_RX_SLOT_COUNT);
    NZ_CHECK_EQ_INT(snapshot.ring_static_bytes, sizeof(nz_rx_ring_t));
    NZ_CHECK(strcmp(snapshot.radio_name, "fake-radio") == 0);

    s_fake.now_ms = 1000;
    NZ_CHECK_EQ_INT(nz_engine_begin_survey(&s_engine, 500), NZ_OK);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.state, NZ_LAB_SURVEY);
    NZ_CHECK_EQ_INT(snapshot.current_channel, 6);
    NZ_CHECK(snapshot.radio_rx_active);
    NZ_CHECK_EQ_INT(snapshot.channel_switches, 1);
    NZ_CHECK_EQ_INT(s_fake.set_channel_calls, 1);
    NZ_CHECK_EQ_INT(s_fake.rx_start_calls, 1);
    NZ_CHECK(s_fake.rx_enabled);
    NZ_CHECK_EQ_INT(snapshot.session_remaining_ms, NZ_LAB_ARM_TTL_MS);
    NZ_CHECK_CONTAINS(&s_capture, "EVENT event=channel channel=6");

    len = build_beacon(frame, 0, 10);
    NZ_CHECK_EQ_INT(len, 24);
    NZ_CHECK(nz_fake_radio_inject(&s_fake, frame, len, -42, 123456));
    nz_engine_tick(&s_engine);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.rx_matched, 1);
    NZ_CHECK_EQ_INT(snapshot.rx_by_profile[0], 1);
    NZ_CHECK_CONTAINS(&s_capture, "profile=lab-a mgmt=beacon");
    NZ_CHECK_CONTAINS(&s_capture, "rssi=-42");
    NZ_CHECK_CONTAINS(&s_capture, "ts_us=123456");

    len = nz_test_build_mgmt(frame,
                             24,
                             8,
                             &profile_a->bssid,
                             &profile_a->bssid,
                             &unrelated_bssid,
                             11);
    NZ_CHECK_EQ_INT(len, 24);
    NZ_CHECK(nz_fake_radio_inject(&s_fake, frame, len, -50, 42));
    nz_engine_tick(&s_engine);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.rx_matched, 1);
    NZ_CHECK_EQ_INT(snapshot.rx_filtered, 1);

    NZ_CHECK(nz_fake_radio_inject(&s_fake, small, sizeof(small), -60, 43));
    nz_engine_tick(&s_engine);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.rx_malformed, 1);

    len = build_beacon(frame, 1, 12);
    NZ_CHECK_EQ_INT(len, 24);
    NZ_CHECK(nz_fake_radio_inject(&s_fake, frame, len, -55, 44));
    nz_engine_tick(&s_engine);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.rx_matched, 1);
    NZ_CHECK_EQ_INT(snapshot.rx_by_profile[1], 0);
    NZ_CHECK_EQ_INT(snapshot.rx_filtered, 2);

    NZ_CHECK_EQ_INT(nz_engine_set_watch(&s_engine, false), NZ_OK);
    nz_test_capture_clear(&s_capture);
    len = build_beacon(frame, 0, 13);
    NZ_CHECK(nz_fake_radio_inject(&s_fake, frame, len, -45, 45));
    nz_engine_tick(&s_engine);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.rx_matched, 2);
    NZ_CHECK_EQ_INT(s_capture.length, 0);
    NZ_CHECK_EQ_INT(nz_engine_set_watch(&s_engine, true), NZ_OK);

    s_fake.now_ms = 1499;
    nz_engine_tick(&s_engine);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.current_channel, 6);
    NZ_CHECK_EQ_INT(snapshot.channel_switches, 1);
    NZ_CHECK_EQ_INT(s_capture.length, 0);

    s_fake.now_ms = 1500;
    nz_engine_tick(&s_engine);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.current_channel, 11);
    NZ_CHECK_EQ_INT(snapshot.channel_switches, 2);
    NZ_CHECK_EQ_INT(s_fake.channel, 11);
    NZ_CHECK_CONTAINS(&s_capture, "EVENT event=channel channel=11");

    len = build_beacon(frame, 1, 14);
    NZ_CHECK(nz_fake_radio_inject(&s_fake, frame, len, -48, 46));
    nz_engine_tick(&s_engine);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.rx_matched, 3);
    NZ_CHECK_EQ_INT(snapshot.rx_by_profile[1], 1);
    NZ_CHECK_CONTAINS(&s_capture, "profile=lab-b mgmt=beacon");

    len = build_beacon(frame, 0, 15);
    NZ_CHECK(nz_fake_radio_inject_channel(&s_fake, frame, len, -49, 47, 6));
    nz_engine_tick(&s_engine);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.rx_matched, 3);
    NZ_CHECK_EQ_INT(snapshot.rx_filtered, 3);

    s_fake.now_ms = 11500;
    nz_engine_tick(&s_engine);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.current_channel, 6);
    NZ_CHECK_EQ_INT(snapshot.channel_switches, 3);
    nz_engine_tick(&s_engine);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.current_channel, 6);
    NZ_CHECK_EQ_INT(snapshot.channel_switches, 3);

    nz_test_capture_clear(&s_capture);
    s_fake.now_ms = 1000 + (uint32_t) NZ_LAB_ARM_TTL_MS + 1u;
    nz_engine_tick(&s_engine);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.state, NZ_LAB_LOCKED);
    NZ_CHECK(!snapshot.radio_rx_active);
    NZ_CHECK(!s_fake.rx_enabled);
    NZ_CHECK_EQ_INT(snapshot.current_channel, 0);
    NZ_CHECK_CONTAINS(&s_capture, "EVENT event=session-end reason=timeout");
}

static void test_ring_backpressure_and_epochs(void) {
    nz_engine_snapshot_t snapshot;
    uint8_t frame[24];
    size_t len;

    setup_engine();
    s_fake.now_ms = 1000;
    NZ_CHECK_EQ_INT(nz_engine_arm(&s_engine, "lab-a", &nz_test_profiles[0].bssid), NZ_OK);
    len = build_beacon(frame, 0, 1);
    for (uint32_t i = 0; i < NZ_RX_SLOT_COUNT; ++i) {
        NZ_CHECK(nz_fake_radio_inject(&s_fake, frame, len, -40, (uint32_t) (i + 100u)));
    }
    NZ_CHECK(!nz_fake_radio_inject(&s_fake, frame, len, -40, 500));
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.ring_used, NZ_RX_SLOT_COUNT);
    NZ_CHECK_EQ_INT(snapshot.rx_dropped, 1);
    nz_engine_tick(&s_engine);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.rx_matched, NZ_RX_DRAIN_LIMIT);
    NZ_CHECK_EQ_INT(snapshot.rx_telemetry_skipped, NZ_RX_DRAIN_LIMIT - NZ_TELEMETRY_MAX_PER_TICK);
    NZ_CHECK_EQ_INT(snapshot.ring_used, NZ_RX_SLOT_COUNT - NZ_RX_DRAIN_LIMIT);
    nz_engine_tick(&s_engine);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.rx_matched, NZ_RX_SLOT_COUNT);
    NZ_CHECK_EQ_INT(snapshot.rx_telemetry_skipped,
                    2 * (NZ_RX_DRAIN_LIMIT - NZ_TELEMETRY_MAX_PER_TICK));
    NZ_CHECK_EQ_INT(snapshot.ring_used, 0);

    len = build_beacon(frame, 0, 2);
    NZ_CHECK(nz_fake_radio_inject(&s_fake, frame, len, -40, 900));
    NZ_CHECK_EQ_INT(nz_engine_disarm(&s_engine), NZ_OK);
    NZ_CHECK_EQ_INT(nz_engine_arm(&s_engine, "lab-a", &nz_test_profiles[0].bssid), NZ_OK);
    nz_engine_tick(&s_engine);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.rx_stale, 1);
    NZ_CHECK_EQ_INT(snapshot.rx_matched, NZ_RX_SLOT_COUNT);
}

static void test_arm_and_deauth(void) {
    nz_engine_snapshot_t snapshot;
    uint8_t expected[26];
    uint8_t sniff[26];
    size_t len;
    const nz_lab_profile_t *a = &nz_test_profiles[0];
    const nz_lab_profile_t *b = &nz_test_profiles[1];
    const nz_mac_t unlisted = NZ_MAC_INIT(0x02, 0x00, 0x00, 0x00, 0x00, 0x99);

    setup_engine();
    s_fake.now_ms = 5000;
    NZ_CHECK_EQ_INT(nz_engine_deauth(&s_engine, "lab-a", &a->stations[0]), NZ_ERR_STATE);
    NZ_CHECK_EQ_INT(nz_engine_begin_survey(&s_engine, 500), NZ_OK);
    NZ_CHECK_EQ_INT(nz_engine_deauth(&s_engine, "lab-a", &a->stations[0]), NZ_ERR_STATE);
    NZ_CHECK_EQ_INT(nz_engine_disarm(&s_engine), NZ_OK);

    NZ_CHECK_EQ_INT(nz_engine_arm(&s_engine, "lab-a", &unlisted), NZ_ERR_DENIED);
    NZ_CHECK_EQ_INT(s_fake.set_channel_calls, 1);
    NZ_CHECK_EQ_INT(nz_engine_arm(&s_engine, "lab-a", &a->bssid), NZ_OK);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.state, NZ_LAB_ARMED);
    NZ_CHECK(snapshot.armed_profile == a);
    NZ_CHECK_EQ_INT(snapshot.current_channel, 6);
    NZ_CHECK_EQ_INT(snapshot.tx_remaining, NZ_TX_SESSION_BUDGET);
    NZ_CHECK_EQ_INT(snapshot.channel_switches, 2);
    NZ_CHECK_EQ_INT(nz_engine_arm(&s_engine, "lab-a", &a->bssid), NZ_ERR_STATE);
    NZ_CHECK_EQ_INT(nz_engine_begin_survey(&s_engine, 500), NZ_ERR_STATE);

    NZ_CHECK_EQ_INT(nz_engine_deauth(&s_engine, "lab-a", &a->stations[0]), NZ_OK);
    NZ_CHECK_EQ_INT(s_fake.tx_calls, 1);
    NZ_CHECK_EQ_INT(s_fake.tx_channel, 6);
    NZ_CHECK_EQ_INT(s_fake.tx_len, 26);
    NZ_CHECK_EQ_INT(build_frame(expected, a, 0, 0), 26);
    NZ_CHECK(memcmp(s_fake.tx_frame, expected, 26) == 0);
    NZ_CHECK_CONTAINS(&s_capture, "EVENT event=channel channel=6");
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.tx_queued, 1);
    NZ_CHECK_EQ_INT(snapshot.tx_failed, 0);
    NZ_CHECK_EQ_INT(snapshot.tx_attempts, 1);
    NZ_CHECK_EQ_INT(snapshot.tx_remaining, NZ_TX_SESSION_BUDGET - 1);

    NZ_CHECK_EQ_INT(nz_engine_deauth(&s_engine, "lab-a", &a->stations[0]), NZ_ERR_RATE_LIMIT);
    NZ_CHECK_EQ_INT(s_fake.tx_calls, 1);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.tx_attempts, 1);

    s_fake.now_ms = 5250;
    NZ_CHECK_EQ_INT(nz_engine_deauth(&s_engine, "lab-a", &a->stations[0]), NZ_OK);
    NZ_CHECK_EQ_INT(s_fake.tx_calls, 2);
    NZ_CHECK_EQ_INT(build_frame(expected, a, 0, 1), 26);
    NZ_CHECK(memcmp(s_fake.tx_frame, expected, 26) == 0);
    NZ_CHECK_EQ_INT(s_fake.tx_frame[22], 0x10);
    NZ_CHECK_EQ_INT(s_fake.tx_frame[23], 0x00);

    s_fake.now_ms = 5500;
    NZ_CHECK_EQ_INT(nz_engine_deauth(&s_engine, "lab-a", &unlisted), NZ_ERR_DENIED);
    NZ_CHECK_EQ_INT(nz_engine_deauth(&s_engine, "lab-a", &b->stations[0]), NZ_ERR_DENIED);
    NZ_CHECK_EQ_INT(nz_engine_deauth(&s_engine, "lab-b", &a->stations[0]), NZ_ERR_DENIED);
    NZ_CHECK_EQ_INT(s_fake.tx_calls, 2);

    len = build_sniff_deauth(sniff, 0, 9);
    NZ_CHECK_EQ_INT(len, 26);
    NZ_CHECK(nz_fake_radio_inject(&s_fake, sniff, len, -47, 777));
    nz_engine_tick(&s_engine);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.rx_matched, 1);
    NZ_CHECK_CONTAINS(&s_capture, "mgmt=deauth");
    NZ_CHECK_CONTAINS(&s_capture, "reason=7");

    len = build_beacon(sniff, 1, 10);
    NZ_CHECK(nz_fake_radio_inject(&s_fake, sniff, len, -47, 778));
    nz_engine_tick(&s_engine);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.rx_filtered, 1);

    NZ_CHECK_EQ_INT(nz_engine_disarm(&s_engine), NZ_OK);
    NZ_CHECK_EQ_INT(nz_engine_deauth(&s_engine, "lab-a", &a->stations[0]), NZ_ERR_STATE);
}

static void test_budget_and_ttl(void) {
    nz_engine_snapshot_t snapshot;
    const nz_lab_profile_t *a = &nz_test_profiles[0];

    setup_engine();
    s_fake.now_ms = 10000;
    NZ_CHECK_EQ_INT(nz_engine_arm(&s_engine, "lab-a", &a->bssid), NZ_OK);
    for (uint32_t i = 0; i < (uint32_t) NZ_TX_SESSION_BUDGET; ++i) {
        NZ_CHECK_EQ_INT(nz_engine_deauth(&s_engine, "lab-a", &a->stations[0]), NZ_OK);
        nz_engine_snapshot(&s_engine, &snapshot);
        NZ_CHECK_EQ_INT(snapshot.tx_remaining, NZ_TX_SESSION_BUDGET - i - 1u);
        s_fake.now_ms += NZ_TX_MIN_INTERVAL_MS;
    }
    NZ_CHECK_EQ_INT(s_fake.tx_calls, NZ_TX_SESSION_BUDGET);
    NZ_CHECK_EQ_INT(nz_engine_deauth(&s_engine, "lab-a", &a->stations[0]), NZ_ERR_BUDGET);
    NZ_CHECK_EQ_INT(s_fake.tx_calls, NZ_TX_SESSION_BUDGET);

    NZ_CHECK_EQ_INT(nz_engine_disarm(&s_engine), NZ_OK);
    s_fake.now_ms = 20000;
    NZ_CHECK_EQ_INT(nz_engine_arm(&s_engine, "lab-a", &a->bssid), NZ_OK);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.tx_remaining, NZ_TX_SESSION_BUDGET);
    NZ_CHECK_EQ_INT(nz_engine_deauth(&s_engine, "lab-a", &a->stations[0]), NZ_OK);

    nz_test_capture_clear(&s_capture);
    s_fake.now_ms = 20000 + (uint32_t) NZ_LAB_ARM_TTL_MS;
    nz_engine_tick(&s_engine);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.state, NZ_LAB_LOCKED);
    NZ_CHECK_EQ_INT(nz_engine_deauth(&s_engine, "lab-a", &a->stations[0]), NZ_ERR_STATE);
}

static void test_failures_and_recovery(void) {
    nz_engine_snapshot_t snapshot;
    nz_engine_t empty_engine;
    const nz_lab_profile_t *a = &nz_test_profiles[0];
    uint32_t base_tx;
    uint32_t base_rx_stop;

    setup_engine();
    s_fake.now_ms = 1000;
    nz_fake_radio_set_capabilities(&s_radio, NZ_RADIO_CAP_PROMISCUOUS);
    s_engine.radio = s_radio;
    NZ_CHECK_EQ_INT(nz_engine_arm(&s_engine, "lab-a", &a->bssid), NZ_OK);
    NZ_CHECK_EQ_INT(nz_engine_deauth(&s_engine, "lab-a", &a->stations[0]), NZ_ERR_BACKEND);
    NZ_CHECK_EQ_INT(s_fake.tx_calls, 0);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK(!snapshot.raw_deauth_declared);
    NZ_CHECK_EQ_INT(snapshot.tx_attempts, 0);
    NZ_CHECK_EQ_INT(nz_engine_disarm(&s_engine), NZ_OK);
    nz_fake_radio_set_capabilities(&s_radio,
                                   NZ_RADIO_CAP_PROMISCUOUS | NZ_RADIO_CAP_RAW_DEAUTH_DECLARED);
    s_engine.radio = s_radio;

    s_fake.set_channel_result = NZ_ERR_BACKEND;
    NZ_CHECK_EQ_INT(nz_engine_arm(&s_engine, "lab-a", &a->bssid), NZ_ERR_BACKEND);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.state, NZ_LAB_LOCKED);
    NZ_CHECK(!snapshot.radio_rx_active);
    s_fake.set_channel_result = NZ_OK;

    s_fake.rx_start_result = NZ_ERR_BACKEND;
    NZ_CHECK_EQ_INT(nz_engine_arm(&s_engine, "lab-a", &a->bssid), NZ_ERR_BACKEND);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.state, NZ_LAB_LOCKED);
    NZ_CHECK(!snapshot.radio_rx_active);
    NZ_CHECK(!s_fake.rx_enabled);
    NZ_CHECK_EQ_INT(snapshot.current_channel, 0);
    s_fake.rx_start_result = NZ_OK;

    NZ_CHECK_EQ_INT(nz_engine_arm(&s_engine, "lab-a", &a->bssid), NZ_OK);
    base_tx = s_fake.tx_calls;
    s_fake.tx_result = NZ_ERR_BACKEND;
    NZ_CHECK_EQ_INT(nz_engine_deauth(&s_engine, "lab-a", &a->stations[0]), NZ_ERR_BACKEND);
    NZ_CHECK_EQ_INT(s_fake.tx_calls, base_tx + 1u);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.tx_failed, 1);
    NZ_CHECK_EQ_INT(snapshot.tx_queued, 0);
    NZ_CHECK_EQ_INT(snapshot.tx_attempts, 1);
    s_fake.tx_result = NZ_OK;

    s_fake.now_ms += NZ_TX_MIN_INTERVAL_MS;
    base_rx_stop = s_fake.rx_stop_calls;
    s_fake.rx_stop_result = NZ_ERR_BACKEND;
    NZ_CHECK_EQ_INT(nz_engine_disarm(&s_engine), NZ_ERR_BACKEND);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.state, NZ_LAB_LOCKED);
    NZ_CHECK(snapshot.radio_rx_active);
    NZ_CHECK(s_fake.rx_enabled);
    nz_engine_tick(&s_engine);
    NZ_CHECK(s_fake.rx_enabled);
    s_fake.rx_stop_result = NZ_OK;
    nz_engine_tick(&s_engine);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK(!snapshot.radio_rx_active);
    NZ_CHECK(!s_fake.rx_enabled);
    NZ_CHECK_EQ_INT(s_fake.rx_stop_calls, base_rx_stop + 3u);
    NZ_CHECK_EQ_INT(snapshot.current_channel, 0);

    NZ_CHECK_EQ_INT(nz_engine_init(&empty_engine, NULL, nz_test_profiles, 2, &s_telemetry), NZ_OK);
    nz_engine_snapshot(&empty_engine, &snapshot);
    NZ_CHECK(!snapshot.radio_present);
    NZ_CHECK_EQ_INT(snapshot.state, NZ_LAB_LOCKED);
    NZ_CHECK_EQ_INT(nz_engine_begin_survey(&empty_engine, 500), NZ_ERR_UNSUPPORTED);
    NZ_CHECK_EQ_INT(nz_engine_arm(&empty_engine, "lab-a", &a->bssid), NZ_ERR_UNSUPPORTED);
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
    size_t len;

    setup_engine();
    s_fake.now_ms = 0;
    NZ_CHECK_EQ_INT(nz_engine_begin_survey(&s_engine, 500), NZ_OK);
    len = build_beacon(frame, 0, 1);
    NZ_CHECK(nz_fake_radio_inject(&s_fake, frame, len, -40, 1));
    s_fake.set_channel_result = NZ_ERR_BACKEND;
    s_fake.now_ms = 500;
    nz_engine_tick(&s_engine);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.state, NZ_LAB_LOCKED);
    NZ_CHECK(!snapshot.radio_rx_active);
    NZ_CHECK_EQ_INT(snapshot.current_channel, 0);
    NZ_CHECK_EQ_INT(snapshot.rx_matched, 1);
    NZ_CHECK_CONTAINS(&s_capture, "session-end reason=hop-error");
}

void nz_test_engine(void) {
    test_survey_capture_and_hop();
    test_ring_backpressure_and_epochs();
    test_arm_and_deauth();
    test_budget_and_ttl();
    test_failures_and_recovery();
    test_hop_failure();
}
