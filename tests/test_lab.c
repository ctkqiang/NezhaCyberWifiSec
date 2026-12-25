#include "nz_selftest.h"

#include "nz_80211.h"
#include "nz_lab.h"
#include "test_support.h"

#include <string.h>

static size_t make_frame(uint8_t frame[26],
                         const nz_lab_profile_t *profile,
                         size_t station_index,
                         uint16_t sequence_number,
                         uint16_t reason_code) {
    nz_deauth_parameters_t parameters;
    size_t length = 0;

    memset(&parameters, 0, sizeof(parameters));
    parameters.bssid = profile->bssid;
    parameters.station = profile->stations[station_index];
    parameters.sequence_number = sequence_number;
    parameters.reason_code = reason_code;
    if (nz_80211_build_deauth(&parameters, frame, 26, &length) != NZ_OK) {
        return 0;
    }
    return length;
}

static void test_profile_validation(void) {
    nz_lab_profile_t invalid_profile;
    nz_lab_profile_t duplicate_profiles[2];
    nz_lab_t lab;
    static const nz_mac_address_t unlisted =
        NZ_MAC_ADDRESS_STATIC_INITIALIZER(0x02, 0x00, 0x00, 0x00, 0x00, 0x99);

    NZ_CHECK_EQ_INT(nz_lab_validate_profiles(nz_test_profiles, 2), NZ_OK);
    NZ_CHECK_EQ_INT(nz_lab_validate_profiles(NULL, 0), NZ_OK);
    NZ_CHECK_EQ_INT(nz_lab_validate_profiles(NULL, 1), NZ_ERR_INVALID_PROFILE);
    NZ_CHECK_EQ_INT(nz_lab_validate_profiles(nz_test_profiles, NZ_LAB_MAX_PROFILES + 1u),
                    NZ_ERR_INVALID_PROFILE);

    invalid_profile = nz_test_profiles[0];
    invalid_profile.channel = (uint8_t) (NZ_LAB_CHANNEL_MAX + 1);
    NZ_CHECK_EQ_INT(nz_lab_validate_profiles(&invalid_profile, 1), NZ_ERR_INVALID_PROFILE);
    invalid_profile = nz_test_profiles[0];
    invalid_profile.channel = 0;
    NZ_CHECK_EQ_INT(nz_lab_validate_profiles(&invalid_profile, 1), NZ_ERR_INVALID_PROFILE);
    invalid_profile = nz_test_profiles[0];
    memset(&invalid_profile.bssid, 0xff, sizeof(invalid_profile.bssid));
    NZ_CHECK_EQ_INT(nz_lab_validate_profiles(&invalid_profile, 1), NZ_ERR_INVALID_PROFILE);
    invalid_profile = nz_test_profiles[0];
    memset(&invalid_profile.bssid, 0x00, sizeof(invalid_profile.bssid));
    NZ_CHECK_EQ_INT(nz_lab_validate_profiles(&invalid_profile, 1), NZ_ERR_INVALID_PROFILE);
    invalid_profile = nz_test_profiles[0];
    memcpy(invalid_profile.profile_id, "LAB-A", 6);
    NZ_CHECK_EQ_INT(nz_lab_validate_profiles(&invalid_profile, 1), NZ_ERR_INVALID_PROFILE);
    invalid_profile = nz_test_profiles[0];
    memset(invalid_profile.profile_id, 'a', sizeof(invalid_profile.profile_id));
    NZ_CHECK_EQ_INT(nz_lab_validate_profiles(&invalid_profile, 1), NZ_ERR_INVALID_PROFILE);
    invalid_profile = nz_test_profiles[0];
    invalid_profile.profile_id[0] = '\0';
    NZ_CHECK_EQ_INT(nz_lab_validate_profiles(&invalid_profile, 1), NZ_ERR_INVALID_PROFILE);
    invalid_profile = nz_test_profiles[0];
    invalid_profile.station_count = 0;
    NZ_CHECK_EQ_INT(nz_lab_validate_profiles(&invalid_profile, 1), NZ_ERR_INVALID_PROFILE);
    invalid_profile = nz_test_profiles[0];
    invalid_profile.station_count = NZ_LAB_MAX_STATIONS + 1u;
    NZ_CHECK_EQ_INT(nz_lab_validate_profiles(&invalid_profile, 1), NZ_ERR_INVALID_PROFILE);
    invalid_profile = nz_test_profiles[0];
    invalid_profile.stations[0] = invalid_profile.bssid;
    NZ_CHECK_EQ_INT(nz_lab_validate_profiles(&invalid_profile, 1), NZ_ERR_INVALID_PROFILE);
    invalid_profile = nz_test_profiles[0];
    invalid_profile.stations[1] = invalid_profile.stations[0];
    NZ_CHECK_EQ_INT(nz_lab_validate_profiles(&invalid_profile, 1), NZ_ERR_INVALID_PROFILE);
    invalid_profile = nz_test_profiles[0];
    invalid_profile.stations[0].octets[0] = 0x03;
    NZ_CHECK_EQ_INT(nz_lab_validate_profiles(&invalid_profile, 1), NZ_ERR_INVALID_PROFILE);
    invalid_profile = nz_test_profiles[0];
    memset(&invalid_profile.stations[0], 0x00, sizeof(invalid_profile.stations[0]));
    NZ_CHECK_EQ_INT(nz_lab_validate_profiles(&invalid_profile, 1), NZ_ERR_INVALID_PROFILE);
    invalid_profile = nz_test_profiles[0];
    invalid_profile.stations[0] = unlisted;
    NZ_CHECK_EQ_INT(nz_lab_validate_profiles(&invalid_profile, 1), NZ_OK);

    duplicate_profiles[0] = nz_test_profiles[0];
    duplicate_profiles[1] = nz_test_profiles[1];
    duplicate_profiles[1].profile_id[4] = 'a';
    NZ_CHECK_EQ_INT(nz_lab_validate_profiles(duplicate_profiles, 2), NZ_ERR_INVALID_PROFILE);
    duplicate_profiles[0] = nz_test_profiles[0];
    duplicate_profiles[1] = nz_test_profiles[1];
    duplicate_profiles[1].bssid = duplicate_profiles[0].bssid;
    NZ_CHECK_EQ_INT(nz_lab_validate_profiles(duplicate_profiles, 2), NZ_ERR_INVALID_PROFILE);

    NZ_CHECK_EQ_INT(nz_lab_init(NULL, nz_test_profiles, 2), NZ_ERR_INVALID_ARG);
    NZ_CHECK_EQ_INT(nz_lab_init(&lab, &invalid_profile, 1), NZ_OK);
    NZ_CHECK_EQ_INT(nz_lab_init(&lab, nz_test_profiles, 2), NZ_OK);
    NZ_CHECK_EQ_INT(lab.state, NZ_LAB_LOCKED);
    NZ_CHECK_EQ_INT(lab.profile_count, 2);
    NZ_CHECK(lab.profiles == nz_test_profiles);

    invalid_profile = nz_test_profiles[0];
    invalid_profile.channel = (uint8_t) (NZ_LAB_CHANNEL_MAX + 1);
    NZ_CHECK_EQ_INT(nz_lab_init(&lab, &invalid_profile, 1), NZ_ERR_INVALID_PROFILE);
    NZ_CHECK_EQ_INT(lab.state, NZ_LAB_LOCKED);
    NZ_CHECK_EQ_INT(lab.profile_count, 0);
}

static void test_gate_sessions(void) {
    nz_lab_t lab;
    nz_lab_t empty;
    nz_lab_t clock_wrap_gate;
    const nz_lab_profile_t *profile;
    nz_80211_view_t view;
    size_t index = 99;
    uint8_t channels[NZ_LAB_MAX_CHANNELS];
    const nz_mac_address_t wrong_bssid =
        NZ_MAC_ADDRESS_INITIALIZER(0x02, 0x00, 0x00, 0x00, 0x00, 0x99);

    NZ_CHECK_EQ_INT(nz_lab_init(&empty, NULL, 0), NZ_OK);
    NZ_CHECK_EQ_INT(nz_lab_begin_survey(&empty, 100), NZ_ERR_DENIED);
    NZ_CHECK_EQ_INT(nz_lab_init(&lab, nz_test_profiles, 2), NZ_OK);

    profile = nz_lab_profile_find(&lab, "lab-a", &index);
    NZ_CHECK(profile == &nz_test_profiles[0]);
    NZ_CHECK_EQ_INT(index, 0);
    NZ_CHECK(nz_lab_profile_find(&lab, "missing", NULL) == NULL);
    NZ_CHECK(nz_lab_armed_profile(&lab) == NULL);

    NZ_CHECK_EQ_INT(nz_lab_collect_channels(&lab, channels, NZ_LAB_MAX_CHANNELS), 2);
    NZ_CHECK_EQ_INT(channels[0], 6);
    NZ_CHECK_EQ_INT(channels[1], 11);
    NZ_CHECK_EQ_INT(nz_lab_collect_channels(&lab, channels, 1), 1);

    NZ_CHECK_EQ_INT(nz_lab_begin_survey(&lab, 1000), NZ_OK);
    NZ_CHECK_EQ_INT(lab.state, NZ_LAB_SURVEY);
    NZ_CHECK_EQ_INT(nz_lab_remaining_milliseconds(&lab, 1000), NZ_LAB_ARM_DURATION_MILLISECONDS);
    memset(&view, 0, sizeof(view));
    view.bssid = nz_test_profiles[0].bssid;
    NZ_CHECK_EQ_INT(nz_lab_match_profile(&lab, &view), 0);
    view.bssid = nz_test_profiles[1].bssid;
    NZ_CHECK_EQ_INT(nz_lab_match_profile(&lab, &view), 1);
    view.bssid = NZ_MAC_ADDRESS_INITIALIZER(0x02, 0x00, 0x00, 0x00, 0x00, 0x03);
    NZ_CHECK_EQ_INT(nz_lab_match_profile(&lab, &view), -1);
    NZ_CHECK_EQ_INT(nz_lab_begin_survey(&lab, 1100), NZ_ERR_STATE);
    NZ_CHECK_EQ_INT(nz_lab_tick(&lab, 1000 + NZ_LAB_ARM_DURATION_MILLISECONDS - 1), 0);
    NZ_CHECK_EQ_INT(lab.state, NZ_LAB_SURVEY);
    NZ_CHECK_EQ_INT(nz_lab_tick(&lab, 1000 + NZ_LAB_ARM_DURATION_MILLISECONDS), 1);
    NZ_CHECK_EQ_INT(lab.state, NZ_LAB_LOCKED);
    NZ_CHECK_EQ_INT(nz_lab_tick(&lab, 999999), 0);
    NZ_CHECK_EQ_INT(nz_lab_remaining_milliseconds(&lab, 1000), 0);
    NZ_CHECK_EQ_INT(nz_lab_match_profile(&lab, &view), -1);

    NZ_CHECK_EQ_INT(nz_lab_arm(&lab, "missing", &nz_test_profiles[0].bssid, 2000),
                    NZ_ERR_NOT_FOUND);
    NZ_CHECK_EQ_INT(nz_lab_arm(&lab, "lab-a", &wrong_bssid, 2000), NZ_ERR_DENIED);
    NZ_CHECK_EQ_INT(nz_lab_arm(&lab, "lab-a", NULL, 2000), NZ_ERR_INVALID_ARG);
    NZ_CHECK_EQ_INT(lab.state, NZ_LAB_LOCKED);
    NZ_CHECK_EQ_INT(nz_lab_arm(&lab, "lab-a", &nz_test_profiles[0].bssid, 2000), NZ_OK);
    NZ_CHECK_EQ_INT(lab.state, NZ_LAB_ARMED);
    profile = nz_lab_armed_profile(&lab);
    NZ_CHECK(profile == &nz_test_profiles[0]);
    NZ_CHECK_EQ_INT(nz_lab_begin_survey(&lab, 2000), NZ_ERR_STATE);
    NZ_CHECK_EQ_INT(nz_lab_arm(&lab, "lab-b", &nz_test_profiles[1].bssid, 2000), NZ_ERR_STATE);
    memset(&view, 0, sizeof(view));
    view.bssid = nz_test_profiles[0].bssid;
    NZ_CHECK_EQ_INT(nz_lab_match_profile(&lab, &view), 0);
    view.bssid = nz_test_profiles[1].bssid;
    NZ_CHECK_EQ_INT(nz_lab_match_profile(&lab, &view), -1);
    nz_lab_disarm(&lab);
    NZ_CHECK_EQ_INT(lab.state, NZ_LAB_LOCKED);
    NZ_CHECK(nz_lab_armed_profile(&lab) == NULL);

    NZ_CHECK_EQ_INT(nz_lab_arm(&lab, "lab-a", &nz_test_profiles[0].bssid, UINT32_MAX - 1000u),
                    NZ_OK);
    NZ_CHECK_EQ_INT(nz_lab_remaining_milliseconds(&lab, 0), 118999);
    NZ_CHECK_EQ_INT(nz_lab_tick(&lab, 118998), 0);
    NZ_CHECK_EQ_INT(nz_lab_tick(&lab, 118999), 1);
    NZ_CHECK_EQ_INT(lab.state, NZ_LAB_LOCKED);

    NZ_CHECK_EQ_INT(nz_lab_init(&clock_wrap_gate, nz_test_profiles, 2), NZ_OK);
    NZ_CHECK_EQ_INT(nz_lab_arm(&clock_wrap_gate, "lab-a", &nz_test_profiles[0].bssid, 1000), NZ_OK);
    NZ_CHECK_EQ_INT(nz_lab_tick(&clock_wrap_gate, 1000), 0);
    nz_lab_disarm(&clock_wrap_gate);
}

static void test_transmit_authorization(void) {
    nz_lab_t lab;
    uint8_t frame[26];
    uint8_t scratch_frame[26];
    const nz_lab_profile_t *profile_a = &nz_test_profiles[0];
    nz_deauth_parameters_t parameters;
    size_t length;

    NZ_CHECK_EQ_INT(nz_lab_init(&lab, nz_test_profiles, 2), NZ_OK);
    NZ_CHECK_EQ_INT(make_frame(frame, profile_a, 0, 1, 7), 26);
    NZ_CHECK_EQ_INT(nz_lab_authorize_deauth(&lab, frame, 26, 1000), NZ_ERR_STATE);
    NZ_CHECK_EQ_INT(nz_lab_begin_survey(&lab, 1000), NZ_OK);
    NZ_CHECK_EQ_INT(nz_lab_authorize_deauth(&lab, frame, 26, 1000), NZ_ERR_STATE);
    nz_lab_disarm(&lab);

    NZ_CHECK_EQ_INT(nz_lab_arm(&lab, "lab-a", &profile_a->bssid, 2000), NZ_OK);
    NZ_CHECK_EQ_INT(nz_lab_authorize_deauth(&lab, frame, 26, 2000), NZ_OK);
    NZ_CHECK_EQ_INT(lab.transmit_attempts, 1);
    NZ_CHECK_EQ_INT(nz_lab_authorize_deauth(&lab, frame, 26, 2249), NZ_ERR_RATE_LIMIT);
    NZ_CHECK_EQ_INT(lab.transmit_attempts, 1);
    NZ_CHECK_EQ_INT(nz_lab_authorize_deauth(&lab, frame, 26, 2250), NZ_OK);
    NZ_CHECK_EQ_INT(lab.transmit_attempts, 2);

    NZ_CHECK_EQ_INT(make_frame(scratch_frame, profile_a, 0, 2, 7), 26);
    scratch_frame[4] = 0x02;
    scratch_frame[5] = 0x00;
    scratch_frame[6] = 0x00;
    scratch_frame[7] = 0x00;
    scratch_frame[8] = 0x00;
    scratch_frame[9] = 0x99;
    NZ_CHECK_EQ_INT(nz_lab_authorize_deauth(&lab, scratch_frame, 26, 2500), NZ_ERR_DENIED);
    NZ_CHECK_EQ_INT(lab.transmit_attempts, 2);

    memset(&parameters, 0, sizeof(parameters));
    parameters.bssid = nz_test_profiles[1].bssid;
    parameters.station = profile_a->stations[0];
    parameters.sequence_number = 3;
    parameters.reason_code = 7;
    length = 0;
    NZ_CHECK_EQ_INT(nz_80211_build_deauth(&parameters, scratch_frame, 26, &length), NZ_OK);
    NZ_CHECK_EQ_INT(nz_lab_authorize_deauth(&lab, scratch_frame, length, 3000), NZ_ERR_DENIED);

    NZ_CHECK_EQ_INT(make_frame(scratch_frame, profile_a, 0, 4, 1), 26);
    NZ_CHECK_EQ_INT(nz_lab_authorize_deauth(&lab, scratch_frame, 26, 3000), NZ_ERR_INVALID_FRAME);
    NZ_CHECK_EQ_INT(make_frame(scratch_frame, profile_a, 0, 4, 7), 26);
    scratch_frame[0] = 0xa0;
    NZ_CHECK_EQ_INT(nz_lab_authorize_deauth(&lab, scratch_frame, 26, 3000), NZ_ERR_INVALID_FRAME);
    NZ_CHECK_EQ_INT(make_frame(scratch_frame, profile_a, 0, 4, 7), 26);
    NZ_CHECK_EQ_INT(nz_lab_authorize_deauth(&lab, scratch_frame, 25, 3000), NZ_ERR_INVALID_FRAME);
    NZ_CHECK_EQ_INT(lab.transmit_attempts, 2);

    NZ_CHECK_EQ_INT(make_frame(scratch_frame, profile_a, 0, 4, 7), 26);
    scratch_frame[22] = (uint8_t) (scratch_frame[22] | 0x01u);
    NZ_CHECK_EQ_INT(nz_lab_authorize_deauth(&lab, scratch_frame, 26, 3500), NZ_ERR_INVALID_FRAME);
    NZ_CHECK_EQ_INT(lab.transmit_attempts, 2);

    NZ_CHECK_EQ_INT(make_frame(scratch_frame, profile_a, 0, 5, 7), 26);
    NZ_CHECK_EQ_INT(nz_lab_authorize_deauth(&lab, scratch_frame, 26, 3500), NZ_OK);
    NZ_CHECK_EQ_INT(lab.transmit_attempts, 3);

    nz_lab_disarm(&lab);
    NZ_CHECK_EQ_INT(nz_lab_arm(&lab, "lab-a", &profile_a->bssid, 10000), NZ_OK);
    for (uint32_t attempt_index = 0; attempt_index < (uint32_t) NZ_TRANSMIT_SESSION_BUDGET;
         ++attempt_index) {
        NZ_CHECK_EQ_INT(make_frame(frame, profile_a, 0, (uint16_t) attempt_index, 7), 26);
        NZ_CHECK_EQ_INT(nz_lab_authorize_deauth(&lab, frame, 26, 10000 + attempt_index * 250u),
                        NZ_OK);
    }
    NZ_CHECK_EQ_INT(lab.transmit_attempts, NZ_TRANSMIT_SESSION_BUDGET);
    NZ_CHECK_EQ_INT(make_frame(frame, profile_a, 0, 20, 7), 26);
    NZ_CHECK_EQ_INT(
        nz_lab_authorize_deauth(&lab, frame, 26, 10000 + NZ_TRANSMIT_SESSION_BUDGET * 250u),
        NZ_ERR_BUDGET);
    nz_lab_disarm(&lab);

    NZ_CHECK_EQ_INT(nz_lab_arm(&lab, "lab-a", &profile_a->bssid, 50000), NZ_OK);
    NZ_CHECK_EQ_INT(make_frame(frame, profile_a, 0, 1, 7), 26);
    NZ_CHECK_EQ_INT(
        nz_lab_authorize_deauth(&lab, frame, 26, 50000 + NZ_LAB_ARM_DURATION_MILLISECONDS - 1),
        NZ_OK);
    NZ_CHECK_EQ_INT(
        nz_lab_authorize_deauth(&lab, frame, 26, 50000 + NZ_LAB_ARM_DURATION_MILLISECONDS),
        NZ_ERR_EXPIRED);
    NZ_CHECK_EQ_INT(lab.state, NZ_LAB_LOCKED);
    NZ_CHECK_EQ_INT(
        nz_lab_authorize_deauth(&lab, frame, 26, 50000 + NZ_LAB_ARM_DURATION_MILLISECONDS + 1),
        NZ_ERR_STATE);

    NZ_CHECK_EQ_INT(nz_lab_authorize_deauth(NULL, frame, 26, 0), NZ_ERR_INVALID_ARG);
    NZ_CHECK_EQ_INT(nz_lab_authorize_deauth(&lab, NULL, 26, 0), NZ_ERR_INVALID_ARG);
    NZ_CHECK_EQ_INT(nz_lab_arm(&lab, NULL, &profile_a->bssid, 0), NZ_ERR_INVALID_ARG);
}

void nz_test_lab(void) {
    test_profile_validation();
    test_gate_sessions();
    test_transmit_authorization();
}
