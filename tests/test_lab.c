#include "nz_selftest.h"

#include "nz_80211.h"
#include "nz_lab.h"
#include "test_support.h"

#include <string.h>

static size_t make_frame(uint8_t frame[26], const nz_lab_profile_t *profile,
                         size_t station_index, uint16_t sequence_number,
                         uint16_t reason_code) {
  nz_deauth_params_t params;
  size_t len = 0;

  memset(&params, 0, sizeof(params));
  params.bssid = profile->bssid;
  params.station = profile->stations[station_index];
  params.sequence_number = sequence_number;
  params.reason_code = reason_code;
  if (nz_80211_build_deauth(&params, frame, 26, &len) != NZ_OK) {
    return 0;
  }
  return len;
}

static void test_profile_validation(void) {
  nz_lab_profile_t bad;
  nz_lab_profile_t pair[2];
  nz_lab_t lab;
  static const nz_mac_t unlisted =
      NZ_MAC_INIT(0x02, 0x00, 0x00, 0x00, 0x00, 0x99);

  NZ_CHECK_EQ_INT(nz_lab_validate_profiles(nz_test_profiles, 2), NZ_OK);
  NZ_CHECK_EQ_INT(nz_lab_validate_profiles(NULL, 0), NZ_OK);
  NZ_CHECK_EQ_INT(nz_lab_validate_profiles(NULL, 1),
                  NZ_ERR_INVALID_PROFILE);
  NZ_CHECK_EQ_INT(nz_lab_validate_profiles(nz_test_profiles,
                                           NZ_LAB_MAX_PROFILES + 1u),
                  NZ_ERR_INVALID_PROFILE);

  bad = nz_test_profiles[0];
  bad.channel = (uint8_t)(NZ_LAB_CHANNEL_MAX + 1);
  NZ_CHECK_EQ_INT(nz_lab_validate_profiles(&bad, 1),
                  NZ_ERR_INVALID_PROFILE);
  bad = nz_test_profiles[0];
  bad.channel = 0;
  NZ_CHECK_EQ_INT(nz_lab_validate_profiles(&bad, 1),
                  NZ_ERR_INVALID_PROFILE);
  bad = nz_test_profiles[0];
  memset(&bad.bssid, 0xff, sizeof(bad.bssid));
  NZ_CHECK_EQ_INT(nz_lab_validate_profiles(&bad, 1),
                  NZ_ERR_INVALID_PROFILE);
  bad = nz_test_profiles[0];
  memset(&bad.bssid, 0x00, sizeof(bad.bssid));
  NZ_CHECK_EQ_INT(nz_lab_validate_profiles(&bad, 1),
                  NZ_ERR_INVALID_PROFILE);
  bad = nz_test_profiles[0];
  memcpy(bad.id, "LAB-A", 6);
  NZ_CHECK_EQ_INT(nz_lab_validate_profiles(&bad, 1),
                  NZ_ERR_INVALID_PROFILE);
  bad = nz_test_profiles[0];
  memset(bad.id, 'a', sizeof(bad.id));
  NZ_CHECK_EQ_INT(nz_lab_validate_profiles(&bad, 1),
                  NZ_ERR_INVALID_PROFILE);
  bad = nz_test_profiles[0];
  bad.id[0] = '\0';
  NZ_CHECK_EQ_INT(nz_lab_validate_profiles(&bad, 1),
                  NZ_ERR_INVALID_PROFILE);
  bad = nz_test_profiles[0];
  bad.station_count = 0;
  NZ_CHECK_EQ_INT(nz_lab_validate_profiles(&bad, 1),
                  NZ_ERR_INVALID_PROFILE);
  bad = nz_test_profiles[0];
  bad.station_count = NZ_LAB_MAX_STATIONS + 1u;
  NZ_CHECK_EQ_INT(nz_lab_validate_profiles(&bad, 1),
                  NZ_ERR_INVALID_PROFILE);
  bad = nz_test_profiles[0];
  bad.stations[0] = bad.bssid;
  NZ_CHECK_EQ_INT(nz_lab_validate_profiles(&bad, 1),
                  NZ_ERR_INVALID_PROFILE);
  bad = nz_test_profiles[0];
  bad.stations[1] = bad.stations[0];
  NZ_CHECK_EQ_INT(nz_lab_validate_profiles(&bad, 1),
                  NZ_ERR_INVALID_PROFILE);
  bad = nz_test_profiles[0];
  bad.stations[0].octets[0] = 0x03;
  NZ_CHECK_EQ_INT(nz_lab_validate_profiles(&bad, 1),
                  NZ_ERR_INVALID_PROFILE);
  bad = nz_test_profiles[0];
  memset(&bad.stations[0], 0x00, sizeof(bad.stations[0]));
  NZ_CHECK_EQ_INT(nz_lab_validate_profiles(&bad, 1),
                  NZ_ERR_INVALID_PROFILE);
  bad = nz_test_profiles[0];
  bad.stations[0] = unlisted;
  NZ_CHECK_EQ_INT(nz_lab_validate_profiles(&bad, 1), NZ_OK);

  pair[0] = nz_test_profiles[0];
  pair[1] = nz_test_profiles[1];
  pair[1].id[4] = 'a';
  NZ_CHECK_EQ_INT(nz_lab_validate_profiles(pair, 2),
                  NZ_ERR_INVALID_PROFILE);
  pair[0] = nz_test_profiles[0];
  pair[1] = nz_test_profiles[1];
  pair[1].bssid = pair[0].bssid;
  NZ_CHECK_EQ_INT(nz_lab_validate_profiles(pair, 2),
                  NZ_ERR_INVALID_PROFILE);

  NZ_CHECK_EQ_INT(nz_lab_init(NULL, nz_test_profiles, 2),
                  NZ_ERR_INVALID_ARG);
  NZ_CHECK_EQ_INT(nz_lab_init(&lab, &bad, 1), NZ_OK);
  NZ_CHECK_EQ_INT(nz_lab_init(&lab, nz_test_profiles, 2), NZ_OK);
  NZ_CHECK_EQ_INT(lab.state, NZ_LAB_LOCKED);
  NZ_CHECK_EQ_INT(lab.profile_count, 2);
  NZ_CHECK(lab.profiles == nz_test_profiles);

  bad = nz_test_profiles[0];
  bad.channel = (uint8_t)(NZ_LAB_CHANNEL_MAX + 1);
  NZ_CHECK_EQ_INT(nz_lab_init(&lab, &bad, 1), NZ_ERR_INVALID_PROFILE);
  NZ_CHECK_EQ_INT(lab.state, NZ_LAB_LOCKED);
  NZ_CHECK_EQ_INT(lab.profile_count, 0);
}

static void test_gate_sessions(void) {
  nz_lab_t lab;
  nz_lab_t empty;
  nz_lab_t warp;
  const nz_lab_profile_t *profile;
  nz_80211_view_t view;
  size_t index = 99;
  uint8_t channels[NZ_LAB_MAX_CHANNELS];
  const nz_mac_t wrong_bssid =
      NZ_MAC_INIT(0x02, 0x00, 0x00, 0x00, 0x00, 0x99);

  NZ_CHECK_EQ_INT(nz_lab_init(&empty, NULL, 0), NZ_OK);
  NZ_CHECK_EQ_INT(nz_lab_begin_survey(&empty, 100), NZ_ERR_DENIED);
  NZ_CHECK_EQ_INT(nz_lab_init(&lab, nz_test_profiles, 2), NZ_OK);

  profile = nz_lab_profile_find(&lab, "lab-a", &index);
  NZ_CHECK(profile == &nz_test_profiles[0]);
  NZ_CHECK_EQ_INT(index, 0);
  NZ_CHECK(nz_lab_profile_find(&lab, "missing", NULL) == NULL);
  NZ_CHECK(nz_lab_armed_profile(&lab) == NULL);

  NZ_CHECK_EQ_INT(nz_lab_collect_channels(&lab, channels,
                                          NZ_LAB_MAX_CHANNELS),
                  2);
  NZ_CHECK_EQ_INT(channels[0], 6);
  NZ_CHECK_EQ_INT(channels[1], 11);
  NZ_CHECK_EQ_INT(nz_lab_collect_channels(&lab, channels, 1), 1);

  NZ_CHECK_EQ_INT(nz_lab_begin_survey(&lab, 1000), NZ_OK);
  NZ_CHECK_EQ_INT(lab.state, NZ_LAB_SURVEY);
  NZ_CHECK_EQ_INT(nz_lab_remaining_ms(&lab, 1000), NZ_LAB_ARM_TTL_MS);
  memset(&view, 0, sizeof(view));
  view.addr3 = nz_test_profiles[0].bssid;
  NZ_CHECK_EQ_INT(nz_lab_match_profile(&lab, &view), 0);
  view.addr3 = nz_test_profiles[1].bssid;
  NZ_CHECK_EQ_INT(nz_lab_match_profile(&lab, &view), 1);
  view.addr3 = NZ_MAC_INIT(0x02, 0x00, 0x00, 0x00, 0x00, 0x03);
  NZ_CHECK_EQ_INT(nz_lab_match_profile(&lab, &view), -1);
  NZ_CHECK_EQ_INT(nz_lab_begin_survey(&lab, 1100), NZ_ERR_STATE);
  NZ_CHECK_EQ_INT(nz_lab_tick(&lab, 1000 + NZ_LAB_ARM_TTL_MS - 1), 0);
  NZ_CHECK_EQ_INT(lab.state, NZ_LAB_SURVEY);
  NZ_CHECK_EQ_INT(nz_lab_tick(&lab, 1000 + NZ_LAB_ARM_TTL_MS), 1);
  NZ_CHECK_EQ_INT(lab.state, NZ_LAB_LOCKED);
  NZ_CHECK_EQ_INT(nz_lab_tick(&lab, 999999), 0);
  NZ_CHECK_EQ_INT(nz_lab_remaining_ms(&lab, 1000), 0);
  NZ_CHECK_EQ_INT(nz_lab_match_profile(&lab, &view), -1);

  NZ_CHECK_EQ_INT(nz_lab_arm(&lab, "missing",
                             &nz_test_profiles[0].bssid, 2000),
                  NZ_ERR_NOT_FOUND);
  NZ_CHECK_EQ_INT(nz_lab_arm(&lab, "lab-a", &wrong_bssid, 2000),
                  NZ_ERR_DENIED);
  NZ_CHECK_EQ_INT(nz_lab_arm(&lab, "lab-a", NULL, 2000),
                  NZ_ERR_INVALID_ARG);
  NZ_CHECK_EQ_INT(lab.state, NZ_LAB_LOCKED);
  NZ_CHECK_EQ_INT(nz_lab_arm(&lab, "lab-a", &nz_test_profiles[0].bssid, 2000),
                  NZ_OK);
  NZ_CHECK_EQ_INT(lab.state, NZ_LAB_ARMED);
  profile = nz_lab_armed_profile(&lab);
  NZ_CHECK(profile == &nz_test_profiles[0]);
  NZ_CHECK_EQ_INT(nz_lab_begin_survey(&lab, 2000), NZ_ERR_STATE);
  NZ_CHECK_EQ_INT(nz_lab_arm(&lab, "lab-b", &nz_test_profiles[1].bssid, 2000),
                  NZ_ERR_STATE);
  memset(&view, 0, sizeof(view));
  view.addr3 = nz_test_profiles[0].bssid;
  NZ_CHECK_EQ_INT(nz_lab_match_profile(&lab, &view), 0);
  view.addr3 = nz_test_profiles[1].bssid;
  NZ_CHECK_EQ_INT(nz_lab_match_profile(&lab, &view), -1);
  nz_lab_disarm(&lab);
  NZ_CHECK_EQ_INT(lab.state, NZ_LAB_LOCKED);
  NZ_CHECK(nz_lab_armed_profile(&lab) == NULL);

  NZ_CHECK_EQ_INT(
      nz_lab_arm(&lab, "lab-a", &nz_test_profiles[0].bssid,
                 UINT32_MAX - 1000u),
      NZ_OK);
  NZ_CHECK_EQ_INT(nz_lab_remaining_ms(&lab, 0), 118999);
  NZ_CHECK_EQ_INT(nz_lab_tick(&lab, 118998), 0);
  NZ_CHECK_EQ_INT(nz_lab_tick(&lab, 118999), 1);
  NZ_CHECK_EQ_INT(lab.state, NZ_LAB_LOCKED);

  NZ_CHECK_EQ_INT(nz_lab_init(&warp, nz_test_profiles, 2), NZ_OK);
  NZ_CHECK_EQ_INT(nz_lab_arm(&warp, "lab-a", &nz_test_profiles[0].bssid, 1000),
                  NZ_OK);
  NZ_CHECK_EQ_INT(nz_lab_tick(&warp, 1000), 0);
  nz_lab_disarm(&warp);
}

static void test_tx_authorization(void) {
  nz_lab_t lab;
  uint8_t frame[26];
  uint8_t tmp[26];
  const nz_lab_profile_t *a = &nz_test_profiles[0];
  nz_deauth_params_t params;
  size_t len;

  NZ_CHECK_EQ_INT(nz_lab_init(&lab, nz_test_profiles, 2), NZ_OK);
  NZ_CHECK_EQ_INT(make_frame(frame, a, 0, 1, 7), 26);
  NZ_CHECK_EQ_INT(nz_lab_authorize_deauth(&lab, frame, 26, 1000),
                  NZ_ERR_STATE);
  NZ_CHECK_EQ_INT(nz_lab_begin_survey(&lab, 1000), NZ_OK);
  NZ_CHECK_EQ_INT(nz_lab_authorize_deauth(&lab, frame, 26, 1000),
                  NZ_ERR_STATE);
  nz_lab_disarm(&lab);

  NZ_CHECK_EQ_INT(nz_lab_arm(&lab, "lab-a", &a->bssid, 2000), NZ_OK);
  NZ_CHECK_EQ_INT(nz_lab_authorize_deauth(&lab, frame, 26, 2000), NZ_OK);
  NZ_CHECK_EQ_INT(lab.tx_attempts, 1);
  NZ_CHECK_EQ_INT(nz_lab_authorize_deauth(&lab, frame, 26, 2249),
                  NZ_ERR_RATE_LIMIT);
  NZ_CHECK_EQ_INT(lab.tx_attempts, 1);
  NZ_CHECK_EQ_INT(nz_lab_authorize_deauth(&lab, frame, 26, 2250), NZ_OK);
  NZ_CHECK_EQ_INT(lab.tx_attempts, 2);

  NZ_CHECK_EQ_INT(make_frame(tmp, a, 0, 2, 7), 26);
  tmp[4] = 0x02;
  tmp[5] = 0x00;
  tmp[6] = 0x00;
  tmp[7] = 0x00;
  tmp[8] = 0x00;
  tmp[9] = 0x99;
  NZ_CHECK_EQ_INT(nz_lab_authorize_deauth(&lab, tmp, 26, 2500),
                  NZ_ERR_DENIED);
  NZ_CHECK_EQ_INT(lab.tx_attempts, 2);

  memset(&params, 0, sizeof(params));
  params.bssid = nz_test_profiles[1].bssid;
  params.station = a->stations[0];
  params.sequence_number = 3;
  params.reason_code = 7;
  len = 0;
  NZ_CHECK_EQ_INT(nz_80211_build_deauth(&params, tmp, 26, &len), NZ_OK);
  NZ_CHECK_EQ_INT(nz_lab_authorize_deauth(&lab, tmp, len, 3000),
                  NZ_ERR_DENIED);

  NZ_CHECK_EQ_INT(make_frame(tmp, a, 0, 4, 1), 26);
  NZ_CHECK_EQ_INT(nz_lab_authorize_deauth(&lab, tmp, 26, 3000),
                  NZ_ERR_INVALID_FRAME);
  NZ_CHECK_EQ_INT(make_frame(tmp, a, 0, 4, 7), 26);
  tmp[0] = 0xa0;
  NZ_CHECK_EQ_INT(nz_lab_authorize_deauth(&lab, tmp, 26, 3000),
                  NZ_ERR_INVALID_FRAME);
  NZ_CHECK_EQ_INT(make_frame(tmp, a, 0, 4, 7), 26);
  NZ_CHECK_EQ_INT(nz_lab_authorize_deauth(&lab, tmp, 25, 3000),
                  NZ_ERR_INVALID_FRAME);
  NZ_CHECK_EQ_INT(lab.tx_attempts, 2);

  NZ_CHECK_EQ_INT(make_frame(tmp, a, 0, 4, 7), 26);
  tmp[22] = (uint8_t)(tmp[22] | 0x01u);
  NZ_CHECK_EQ_INT(nz_lab_authorize_deauth(&lab, tmp, 26, 3500),
                  NZ_ERR_INVALID_FRAME);
  NZ_CHECK_EQ_INT(lab.tx_attempts, 2);

  NZ_CHECK_EQ_INT(make_frame(tmp, a, 0, 5, 7), 26);
  NZ_CHECK_EQ_INT(nz_lab_authorize_deauth(&lab, tmp, 26, 3500), NZ_OK);
  NZ_CHECK_EQ_INT(lab.tx_attempts, 3);

  nz_lab_disarm(&lab);
  NZ_CHECK_EQ_INT(nz_lab_arm(&lab, "lab-a", &a->bssid, 10000), NZ_OK);
  for (uint32_t i = 0; i < (uint32_t)NZ_TX_SESSION_BUDGET; ++i) {
    NZ_CHECK_EQ_INT(make_frame(frame, a, 0, (uint16_t)i, 7), 26);
    NZ_CHECK_EQ_INT(
        nz_lab_authorize_deauth(&lab, frame, 26, 10000 + i * 250u), NZ_OK);
  }
  NZ_CHECK_EQ_INT(lab.tx_attempts, NZ_TX_SESSION_BUDGET);
  NZ_CHECK_EQ_INT(make_frame(frame, a, 0, 20, 7), 26);
  NZ_CHECK_EQ_INT(
      nz_lab_authorize_deauth(&lab, frame, 26,
                              10000 + NZ_TX_SESSION_BUDGET * 250u),
      NZ_ERR_BUDGET);
  nz_lab_disarm(&lab);

  NZ_CHECK_EQ_INT(nz_lab_arm(&lab, "lab-a", &a->bssid, 50000), NZ_OK);
  NZ_CHECK_EQ_INT(make_frame(frame, a, 0, 1, 7), 26);
  NZ_CHECK_EQ_INT(
      nz_lab_authorize_deauth(&lab, frame, 26, 50000 + NZ_LAB_ARM_TTL_MS - 1),
      NZ_OK);
  NZ_CHECK_EQ_INT(nz_lab_authorize_deauth(&lab, frame, 26,
                                          50000 + NZ_LAB_ARM_TTL_MS),
                  NZ_ERR_EXPIRED);
  NZ_CHECK_EQ_INT(lab.state, NZ_LAB_LOCKED);
  NZ_CHECK_EQ_INT(nz_lab_authorize_deauth(&lab, frame, 26,
                                          50000 + NZ_LAB_ARM_TTL_MS + 1),
                  NZ_ERR_STATE);

  NZ_CHECK_EQ_INT(nz_lab_authorize_deauth(NULL, frame, 26, 0),
                  NZ_ERR_INVALID_ARG);
  NZ_CHECK_EQ_INT(nz_lab_authorize_deauth(&lab, NULL, 26, 0),
                  NZ_ERR_INVALID_ARG);
  NZ_CHECK_EQ_INT(nz_lab_arm(&lab, NULL, &a->bssid, 0),
                  NZ_ERR_INVALID_ARG);
}

void nz_test_lab(void) {
  test_profile_validation();
  test_gate_sessions();
  test_tx_authorization();
}
