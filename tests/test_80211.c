#include "nz_selftest.h"
#include "nz_80211.h"
#include "test_support.h"

#include <string.h>

static void test_mac_helpers(void) {
  nz_mac_t mac;
  nz_mac_t other;
  char text[NZ_MAC_TEXT_LEN + 1u];

  NZ_CHECK(nz_mac_parse("02:AA:bb:CC:dd:EE", &mac));
  NZ_CHECK_EQ_INT(mac.octets[0], 0x02);
  NZ_CHECK_EQ_INT(mac.octets[1], 0xaa);
  NZ_CHECK_EQ_INT(mac.octets[5], 0xee);
  nz_mac_format(&mac, text);
  NZ_CHECK(strcmp(text, "02:aa:bb:cc:dd:ee") == 0);

  NZ_CHECK(!nz_mac_parse(NULL, &mac));
  NZ_CHECK(!nz_mac_parse("02:aa:bb:cc:dd:ee", NULL));
  NZ_CHECK(!nz_mac_parse("", &mac));
  NZ_CHECK(!nz_mac_parse("02:aa:bb:cc:dd:e", &mac));
  NZ_CHECK(!nz_mac_parse("02:aa:bb:cc:dd:ee:00", &mac));
  NZ_CHECK(!nz_mac_parse("02-aa-bb-cc-dd-ee", &mac));
  NZ_CHECK(!nz_mac_parse("02:aa:bb:cc:dd:gg", &mac));
  NZ_CHECK(!nz_mac_parse("02:aa:bb:cc:dd:ee ", &mac));

  NZ_CHECK(nz_mac_parse("02:00:00:00:00:01", &mac));
  NZ_CHECK(nz_mac_parse("02:00:00:00:00:02", &other));
  NZ_CHECK(nz_mac_equal(&mac, &mac));
  NZ_CHECK(!nz_mac_equal(&mac, &other));
  NZ_CHECK(!nz_mac_equal(NULL, &mac));
  NZ_CHECK(nz_mac_is_unicast(&mac));
  NZ_CHECK(!nz_mac_is_unicast(NULL));

  NZ_CHECK(nz_mac_parse("03:00:00:00:00:01", &mac));
  NZ_CHECK(!nz_mac_is_unicast(&mac));
  NZ_CHECK(nz_mac_parse("ff:ff:ff:ff:ff:ff", &mac));
  NZ_CHECK(!nz_mac_is_unicast(&mac));
  NZ_CHECK(nz_mac_parse("00:00:00:00:00:00", &mac));
  NZ_CHECK(nz_mac_is_zero(&mac));
  NZ_CHECK(!nz_mac_is_unicast(&mac));

  nz_mac_format(NULL, text);
  NZ_CHECK(text[0] == '\0');
}

static void test_builder_golden(void) {
  static const uint8_t expected[26] = {
      0xc0, 0x00, 0x00, 0x00, 0x02, 0xaa, 0xbb, 0xcc, 0xdd,
      0xee, 0x02, 0x11, 0x22, 0x33, 0x44, 0x55, 0x02, 0x11,
      0x22, 0x33, 0x44, 0x55, 0x30, 0x12, 0x07, 0x00,
  };
  nz_deauth_params_t params;
  uint8_t frame[26];
  size_t frame_len = 99;
  nz_80211_view_t view;
  uint16_t reason = 0;

  memset(&params, 0, sizeof(params));
  params.bssid = NZ_MAC_INIT(0x02, 0x11, 0x22, 0x33, 0x44, 0x55);
  params.station = NZ_MAC_INIT(0x02, 0xaa, 0xbb, 0xcc, 0xdd, 0xee);
  params.sequence_number = 0x123;
  params.reason_code = 7;

  NZ_CHECK_EQ_INT(nz_80211_build_deauth(&params, frame, sizeof(frame),
                                        &frame_len),
                  NZ_OK);
  NZ_CHECK_EQ_INT(frame_len, 26);
  NZ_CHECK(memcmp(frame, expected, sizeof(expected)) == 0);

  NZ_CHECK_EQ_INT(nz_80211_parse_mgmt(frame, frame_len, &view), NZ_OK);
  NZ_CHECK_EQ_INT(view.version, 0);
  NZ_CHECK_EQ_INT(view.subtype, 12);
  NZ_CHECK(!view.protected_frame);
  NZ_CHECK_EQ_INT(view.duration, 0);
  NZ_CHECK(nz_mac_equal(&view.addr1, &params.station));
  NZ_CHECK(nz_mac_equal(&view.addr2, &params.bssid));
  NZ_CHECK(nz_mac_equal(&view.addr3, &params.bssid));
  NZ_CHECK_EQ_INT(view.sequence_number, 0x123);
  NZ_CHECK_EQ_INT(view.fragment_number, 0);
  NZ_CHECK_EQ_INT(view.body_len, 2);
  NZ_CHECK(view.body == frame + NZ_80211_HEADER_LEN);
  NZ_CHECK(nz_80211_view_is_deauth(&view));
  NZ_CHECK_EQ_INT(nz_80211_deauth_reason(&view, &reason), NZ_OK);
  NZ_CHECK_EQ_INT(reason, 7);

  memset(&view, 0, sizeof(view));
  params.sequence_number = 0x555;
  params.reason_code = 0x0102;
  NZ_CHECK_EQ_INT(nz_80211_build_deauth(&params, frame, sizeof(frame),
                                        &frame_len),
                  NZ_OK);
  NZ_CHECK_EQ_INT(frame[22], 0x50);
  NZ_CHECK_EQ_INT(frame[23], 0x55);
  NZ_CHECK_EQ_INT(frame[24], 0x02);
  NZ_CHECK_EQ_INT(frame[25], 0x01);
  NZ_CHECK_EQ_INT(nz_80211_parse_mgmt(frame, frame_len, &view), NZ_OK);
  NZ_CHECK_EQ_INT(view.sequence_number, 0x555);
  NZ_CHECK_EQ_INT(nz_80211_deauth_reason(&view, &reason), NZ_OK);
  NZ_CHECK_EQ_INT(reason, 0x0102);
}

static void test_parser_rules(void) {
  nz_80211_view_t view;
  uint8_t frame[26];
  uint8_t beacon[24];
  uint8_t bad[26];
  uint16_t reason = 0;
  const nz_mac_t da = NZ_MAC_INIT(0x02, 0x00, 0x00, 0x00, 0x00, 0x11);
  const nz_mac_t sa = NZ_MAC_INIT(0x02, 0x00, 0x00, 0x00, 0x00, 0x01);
  const nz_mac_t bssid = NZ_MAC_INIT(0x02, 0x00, 0x00, 0x00, 0x00, 0x02);

  NZ_CHECK_EQ_INT(nz_80211_parse_mgmt(NULL, 24, &view),
                  NZ_ERR_INVALID_ARG);
  NZ_CHECK_EQ_INT(nz_80211_parse_mgmt(frame, 24, NULL),
                  NZ_ERR_INVALID_ARG);
  NZ_CHECK_EQ_INT(nz_80211_parse_mgmt(frame, 23, &view),
                  NZ_ERR_INVALID_FRAME);

  NZ_CHECK_EQ_INT(nz_test_build_mgmt(beacon, sizeof(beacon), 8, &da, &sa,
                                     &bssid, 0x22),
                  NZ_80211_HEADER_LEN);
  NZ_CHECK_EQ_INT(nz_80211_parse_mgmt(beacon, sizeof(beacon), &view), NZ_OK);
  NZ_CHECK_EQ_INT(view.subtype, 8);
  NZ_CHECK_EQ_INT(view.sequence_number, 0x22);
  NZ_CHECK(!nz_80211_view_is_deauth(&view));
  NZ_CHECK_EQ_INT(nz_80211_deauth_reason(&view, &reason),
                  NZ_ERR_INVALID_FRAME);
  NZ_CHECK_EQ_INT(reason, 0);
  NZ_CHECK(strcmp(nz_80211_subtype_name(8), "beacon") == 0);
  NZ_CHECK(strcmp(nz_80211_subtype_name(12), "deauth") == 0);
  NZ_CHECK(strcmp(nz_80211_subtype_name(10), "disassoc") == 0);
  NZ_CHECK(strcmp(nz_80211_subtype_name(4), "probe-req") == 0);
  NZ_CHECK(strcmp(nz_80211_subtype_name(15), "unknown") == 0);
  NZ_CHECK(strcmp(nz_80211_subtype_name(255), "unknown") == 0);

  NZ_CHECK_EQ_INT(nz_80211_deauth_reason(NULL, &reason),
                  NZ_ERR_INVALID_ARG);
  NZ_CHECK_EQ_INT(nz_80211_deauth_reason(&view, NULL),
                  NZ_ERR_INVALID_ARG);

  memcpy(frame, beacon, sizeof(beacon));
  frame[0] = 0x08;
  NZ_CHECK_EQ_INT(nz_80211_parse_mgmt(frame, 24, &view),
                  NZ_ERR_INVALID_FRAME);
  frame[0] = 0x04;
  NZ_CHECK_EQ_INT(nz_80211_parse_mgmt(frame, 24, &view),
                  NZ_ERR_INVALID_FRAME);
  frame[0] = 0x81;
  NZ_CHECK_EQ_INT(nz_80211_parse_mgmt(frame, 24, &view),
                  NZ_ERR_INVALID_FRAME);
  frame[0] = 0x80;
  frame[1] = 0x40;
  NZ_CHECK_EQ_INT(nz_80211_parse_mgmt(frame, 24, &view), NZ_OK);
  NZ_CHECK(view.protected_frame);

  {
    nz_deauth_params_t params;
    size_t len = 0;
    memset(&params, 0, sizeof(params));
    params.bssid = sa;
    params.station = da;
    params.reason_code = 7;
    NZ_CHECK_EQ_INT(nz_80211_build_deauth(&params, frame, sizeof(frame),
                                          &len),
                    NZ_OK);
    memcpy(bad, frame, sizeof(bad));
    NZ_CHECK_EQ_INT(nz_80211_parse_mgmt(bad, 25, &view), NZ_OK);
    NZ_CHECK_EQ_INT(view.body_len, 1);
    NZ_CHECK_EQ_INT(nz_80211_deauth_reason(&view, &reason),
                    NZ_ERR_INVALID_FRAME);
    NZ_CHECK_EQ_INT(nz_80211_parse_mgmt(bad, 24, &view), NZ_OK);
    NZ_CHECK_EQ_INT(view.body_len, 0);
    NZ_CHECK_EQ_INT(nz_80211_deauth_reason(&view, &reason),
                    NZ_ERR_INVALID_FRAME);
  }
}

static void test_builder_rejections(void) {
  nz_deauth_params_t params;
  uint8_t frame[26];
  size_t frame_len = 77;

  memset(&params, 0, sizeof(params));
  params.bssid = NZ_MAC_INIT(0x02, 0x11, 0x22, 0x33, 0x44, 0x55);
  params.station = NZ_MAC_INIT(0x02, 0xaa, 0xbb, 0xcc, 0xdd, 0xee);
  params.reason_code = 7;

  NZ_CHECK_EQ_INT(nz_80211_build_deauth(NULL, frame, sizeof(frame),
                                        &frame_len),
                  NZ_ERR_INVALID_ARG);
  NZ_CHECK_EQ_INT(frame_len, 0);
  NZ_CHECK_EQ_INT(nz_80211_build_deauth(&params, NULL, sizeof(frame),
                                        &frame_len),
                  NZ_ERR_INVALID_ARG);
  NZ_CHECK_EQ_INT(nz_80211_build_deauth(&params, frame, sizeof(frame), NULL),
                  NZ_ERR_INVALID_ARG);
  NZ_CHECK_EQ_INT(nz_80211_build_deauth(&params, frame, 25, &frame_len),
                  NZ_ERR_BUFFER);
  NZ_CHECK_EQ_INT(frame_len, 0);

  params.station = NZ_MAC_INIT(0x03, 0xaa, 0xbb, 0xcc, 0xdd, 0xee);
  NZ_CHECK_EQ_INT(nz_80211_build_deauth(&params, frame, sizeof(frame),
                                        &frame_len),
                  NZ_ERR_INVALID_MAC);
  params.station = NZ_MAC_INIT(0x02, 0xaa, 0xbb, 0xcc, 0xdd, 0xee);
  params.bssid = NZ_MAC_INIT(0x00, 0x00, 0x00, 0x00, 0x00, 0x00);
  NZ_CHECK_EQ_INT(nz_80211_build_deauth(&params, frame, sizeof(frame),
                                        &frame_len),
                  NZ_ERR_INVALID_MAC);

  params.bssid = NZ_MAC_INIT(0x02, 0xaa, 0xbb, 0xcc, 0xdd, 0xee);
  NZ_CHECK_EQ_INT(nz_80211_build_deauth(&params, frame, sizeof(frame),
                                        &frame_len),
                  NZ_ERR_INVALID_ARG);

  params.bssid = NZ_MAC_INIT(0x02, 0x11, 0x22, 0x33, 0x44, 0x55);
  params.sequence_number = 4096;
  NZ_CHECK_EQ_INT(nz_80211_build_deauth(&params, frame, sizeof(frame),
                                        &frame_len),
                  NZ_ERR_INVALID_ARG);
  params.sequence_number = 4095;
  params.reason_code = 0;
  NZ_CHECK_EQ_INT(nz_80211_build_deauth(&params, frame, sizeof(frame),
                                        &frame_len),
                  NZ_ERR_INVALID_ARG);
}

void nz_test_80211(void) {
  test_mac_helpers();
  test_builder_golden();
  test_parser_rules();
  test_builder_rejections();
}
