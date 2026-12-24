#include "nz_selftest.h"
#include "nz_80211.h"
#include "test_support.h"

#include <string.h>

static void test_mac_address_helpers(void) {
    nz_mac_address_t mac_address;
    nz_mac_address_t other;
    char text[NZ_MAC_TEXT_LENGTH + 1u];

    NZ_CHECK(nz_mac_address_parse("02:AA:bb:CC:dd:EE", &mac_address));
    NZ_CHECK_EQ_INT(mac_address.octets[0], 0x02);
    NZ_CHECK_EQ_INT(mac_address.octets[1], 0xaa);
    NZ_CHECK_EQ_INT(mac_address.octets[5], 0xee);
    nz_mac_address_format(&mac_address, text);
    NZ_CHECK(strcmp(text, "02:aa:bb:cc:dd:ee") == 0);

    NZ_CHECK(!nz_mac_address_parse(NULL, &mac_address));
    NZ_CHECK(!nz_mac_address_parse("02:aa:bb:cc:dd:ee", NULL));
    NZ_CHECK(!nz_mac_address_parse("", &mac_address));
    NZ_CHECK(!nz_mac_address_parse("02:aa:bb:cc:dd:e", &mac_address));
    NZ_CHECK(!nz_mac_address_parse("02:aa:bb:cc:dd:ee:00", &mac_address));
    NZ_CHECK(!nz_mac_address_parse("02-aa-bb-cc-dd-ee", &mac_address));
    NZ_CHECK(!nz_mac_address_parse("02:aa:bb:cc:dd:gg", &mac_address));
    NZ_CHECK(!nz_mac_address_parse("02:aa:bb:cc:dd:ee ", &mac_address));

    NZ_CHECK(nz_mac_address_parse("02:00:00:00:00:01", &mac_address));
    NZ_CHECK(nz_mac_address_parse("02:00:00:00:00:02", &other));
    NZ_CHECK(nz_mac_address_equal(&mac_address, &mac_address));
    NZ_CHECK(!nz_mac_address_equal(&mac_address, &other));
    NZ_CHECK(!nz_mac_address_equal(NULL, &mac_address));
    NZ_CHECK(nz_mac_address_is_unicast(&mac_address));
    NZ_CHECK(!nz_mac_address_is_unicast(NULL));

    NZ_CHECK(nz_mac_address_parse("03:00:00:00:00:01", &mac_address));
    NZ_CHECK(!nz_mac_address_is_unicast(&mac_address));
    NZ_CHECK(nz_mac_address_parse("ff:ff:ff:ff:ff:ff", &mac_address));
    NZ_CHECK(!nz_mac_address_is_unicast(&mac_address));
    NZ_CHECK(nz_mac_address_parse("00:00:00:00:00:00", &mac_address));
    NZ_CHECK(nz_mac_address_is_zero(&mac_address));
    NZ_CHECK(!nz_mac_address_is_unicast(&mac_address));

    nz_mac_address_format(NULL, text);
    NZ_CHECK(text[0] == '\0');
}

static void test_builder_golden(void) {
    static const uint8_t expected[26] = {
        0xc0, 0x00, 0x00, 0x00, 0x02, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0x02, 0x11, 0x22,
        0x33, 0x44, 0x55, 0x02, 0x11, 0x22, 0x33, 0x44, 0x55, 0x30, 0x12, 0x07, 0x00,
    };
    nz_deauth_parameters_t parameters;
    uint8_t frame[26];
    size_t frame_length = 99;
    nz_80211_view_t view;
    uint16_t reason = 0;

    memset(&parameters, 0, sizeof(parameters));
    parameters.bssid = NZ_MAC_ADDRESS_INITIALIZER(0x02, 0x11, 0x22, 0x33, 0x44, 0x55);
    parameters.station = NZ_MAC_ADDRESS_INITIALIZER(0x02, 0xaa, 0xbb, 0xcc, 0xdd, 0xee);
    parameters.sequence_number = 0x123;
    parameters.reason_code = 7;

    NZ_CHECK_EQ_INT(nz_80211_build_deauth(&parameters, frame, sizeof(frame), &frame_length), NZ_OK);
    NZ_CHECK_EQ_INT(frame_length, 26);
    NZ_CHECK(memcmp(frame, expected, sizeof(expected)) == 0);

    NZ_CHECK_EQ_INT(nz_80211_parse_management_frame(frame, frame_length, &view), NZ_OK);
    NZ_CHECK_EQ_INT(view.version, 0);
    NZ_CHECK_EQ_INT(view.subtype, 12);
    NZ_CHECK(!view.protected_frame);
    NZ_CHECK_EQ_INT(view.duration, 0);
    NZ_CHECK(nz_mac_address_equal(&view.destination_address, &parameters.station));
    NZ_CHECK(nz_mac_address_equal(&view.source_address, &parameters.bssid));
    NZ_CHECK(nz_mac_address_equal(&view.bssid, &parameters.bssid));
    NZ_CHECK_EQ_INT(view.sequence_number, 0x123);
    NZ_CHECK_EQ_INT(view.fragment_number, 0);
    NZ_CHECK_EQ_INT(view.body_length, 2);
    NZ_CHECK(view.body == frame + NZ_80211_HEADER_LENGTH);
    NZ_CHECK(nz_80211_view_is_deauth(&view));
    NZ_CHECK_EQ_INT(nz_80211_deauth_reason(&view, &reason), NZ_OK);
    NZ_CHECK_EQ_INT(reason, 7);

    memset(&view, 0, sizeof(view));
    parameters.sequence_number = 0x555;
    parameters.reason_code = 0x0102;
    NZ_CHECK_EQ_INT(nz_80211_build_deauth(&parameters, frame, sizeof(frame), &frame_length), NZ_OK);
    NZ_CHECK_EQ_INT(frame[22], 0x50);
    NZ_CHECK_EQ_INT(frame[23], 0x55);
    NZ_CHECK_EQ_INT(frame[24], 0x02);
    NZ_CHECK_EQ_INT(frame[25], 0x01);
    NZ_CHECK_EQ_INT(nz_80211_parse_management_frame(frame, frame_length, &view), NZ_OK);
    NZ_CHECK_EQ_INT(view.sequence_number, 0x555);
    NZ_CHECK_EQ_INT(nz_80211_deauth_reason(&view, &reason), NZ_OK);
    NZ_CHECK_EQ_INT(reason, 0x0102);
}

static void test_parser_rules(void) {
    nz_80211_view_t view;
    uint8_t frame[26];
    uint8_t beacon[24];
    uint8_t invalid_profile[26];
    uint16_t reason = 0;
    const nz_mac_address_t da = NZ_MAC_ADDRESS_INITIALIZER(0x02, 0x00, 0x00, 0x00, 0x00, 0x11);
    const nz_mac_address_t sa = NZ_MAC_ADDRESS_INITIALIZER(0x02, 0x00, 0x00, 0x00, 0x00, 0x01);
    const nz_mac_address_t bssid = NZ_MAC_ADDRESS_INITIALIZER(0x02, 0x00, 0x00, 0x00, 0x00, 0x02);

    NZ_CHECK_EQ_INT(nz_80211_parse_management_frame(NULL, 24, &view), NZ_ERR_INVALID_ARG);
    NZ_CHECK_EQ_INT(nz_80211_parse_management_frame(frame, 24, NULL), NZ_ERR_INVALID_ARG);
    NZ_CHECK_EQ_INT(nz_80211_parse_management_frame(frame, 23, &view), NZ_ERR_INVALID_FRAME);

    NZ_CHECK_EQ_INT(
        nz_test_build_management_frame(beacon, sizeof(beacon), 8, &da, &sa, &bssid, 0x22),
        NZ_80211_HEADER_LENGTH);
    NZ_CHECK_EQ_INT(nz_80211_parse_management_frame(beacon, sizeof(beacon), &view), NZ_OK);
    NZ_CHECK_EQ_INT(view.subtype, 8);
    NZ_CHECK_EQ_INT(view.sequence_number, 0x22);
    NZ_CHECK(!nz_80211_view_is_deauth(&view));
    NZ_CHECK_EQ_INT(nz_80211_deauth_reason(&view, &reason), NZ_ERR_INVALID_FRAME);
    NZ_CHECK_EQ_INT(reason, 0);
    NZ_CHECK(strcmp(nz_80211_subtype_name(8), "beacon") == 0);
    NZ_CHECK(strcmp(nz_80211_subtype_name(12), "deauth") == 0);
    NZ_CHECK(strcmp(nz_80211_subtype_name(10), "disassoc") == 0);
    NZ_CHECK(strcmp(nz_80211_subtype_name(4), "probe-req") == 0);
    NZ_CHECK(strcmp(nz_80211_subtype_name(15), "unknown") == 0);
    NZ_CHECK(strcmp(nz_80211_subtype_name(255), "unknown") == 0);

    NZ_CHECK_EQ_INT(nz_80211_deauth_reason(NULL, &reason), NZ_ERR_INVALID_ARG);
    NZ_CHECK_EQ_INT(nz_80211_deauth_reason(&view, NULL), NZ_ERR_INVALID_ARG);

    memcpy(frame, beacon, sizeof(beacon));
    frame[0] = 0x08;
    NZ_CHECK_EQ_INT(nz_80211_parse_management_frame(frame, 24, &view), NZ_ERR_INVALID_FRAME);
    frame[0] = 0x04;
    NZ_CHECK_EQ_INT(nz_80211_parse_management_frame(frame, 24, &view), NZ_ERR_INVALID_FRAME);
    frame[0] = 0x81;
    NZ_CHECK_EQ_INT(nz_80211_parse_management_frame(frame, 24, &view), NZ_ERR_INVALID_FRAME);
    frame[0] = 0x80;
    frame[1] = 0x40;
    NZ_CHECK_EQ_INT(nz_80211_parse_management_frame(frame, 24, &view), NZ_OK);
    NZ_CHECK(view.protected_frame);

    {
        nz_deauth_parameters_t parameters;
        size_t length = 0;
        memset(&parameters, 0, sizeof(parameters));
        parameters.bssid = sa;
        parameters.station = da;
        parameters.reason_code = 7;
        NZ_CHECK_EQ_INT(nz_80211_build_deauth(&parameters, frame, sizeof(frame), &length), NZ_OK);
        memcpy(invalid_profile, frame, sizeof(invalid_profile));
        NZ_CHECK_EQ_INT(nz_80211_parse_management_frame(invalid_profile, 25, &view), NZ_OK);
        NZ_CHECK_EQ_INT(view.body_length, 1);
        NZ_CHECK_EQ_INT(nz_80211_deauth_reason(&view, &reason), NZ_ERR_INVALID_FRAME);
        NZ_CHECK_EQ_INT(nz_80211_parse_management_frame(invalid_profile, 24, &view), NZ_OK);
        NZ_CHECK_EQ_INT(view.body_length, 0);
        NZ_CHECK_EQ_INT(nz_80211_deauth_reason(&view, &reason), NZ_ERR_INVALID_FRAME);
    }
}

static void test_builder_rejections(void) {
    nz_deauth_parameters_t parameters;
    uint8_t frame[26];
    size_t frame_length = 77;

    memset(&parameters, 0, sizeof(parameters));
    parameters.bssid = NZ_MAC_ADDRESS_INITIALIZER(0x02, 0x11, 0x22, 0x33, 0x44, 0x55);
    parameters.station = NZ_MAC_ADDRESS_INITIALIZER(0x02, 0xaa, 0xbb, 0xcc, 0xdd, 0xee);
    parameters.reason_code = 7;

    NZ_CHECK_EQ_INT(nz_80211_build_deauth(NULL, frame, sizeof(frame), &frame_length),
                    NZ_ERR_INVALID_ARG);
    NZ_CHECK_EQ_INT(frame_length, 0);
    NZ_CHECK_EQ_INT(nz_80211_build_deauth(&parameters, NULL, sizeof(frame), &frame_length),
                    NZ_ERR_INVALID_ARG);
    NZ_CHECK_EQ_INT(nz_80211_build_deauth(&parameters, frame, sizeof(frame), NULL),
                    NZ_ERR_INVALID_ARG);
    NZ_CHECK_EQ_INT(nz_80211_build_deauth(&parameters, frame, 25, &frame_length), NZ_ERR_BUFFER);
    NZ_CHECK_EQ_INT(frame_length, 0);

    parameters.station = NZ_MAC_ADDRESS_INITIALIZER(0x03, 0xaa, 0xbb, 0xcc, 0xdd, 0xee);
    NZ_CHECK_EQ_INT(nz_80211_build_deauth(&parameters, frame, sizeof(frame), &frame_length),
                    NZ_ERR_INVALID_MAC_ADDRESS);
    parameters.station = NZ_MAC_ADDRESS_INITIALIZER(0x02, 0xaa, 0xbb, 0xcc, 0xdd, 0xee);
    parameters.bssid = NZ_MAC_ADDRESS_INITIALIZER(0x00, 0x00, 0x00, 0x00, 0x00, 0x00);
    NZ_CHECK_EQ_INT(nz_80211_build_deauth(&parameters, frame, sizeof(frame), &frame_length),
                    NZ_ERR_INVALID_MAC_ADDRESS);

    parameters.bssid = NZ_MAC_ADDRESS_INITIALIZER(0x02, 0xaa, 0xbb, 0xcc, 0xdd, 0xee);
    NZ_CHECK_EQ_INT(nz_80211_build_deauth(&parameters, frame, sizeof(frame), &frame_length),
                    NZ_ERR_INVALID_ARG);

    parameters.bssid = NZ_MAC_ADDRESS_INITIALIZER(0x02, 0x11, 0x22, 0x33, 0x44, 0x55);
    parameters.sequence_number = 4096;
    NZ_CHECK_EQ_INT(nz_80211_build_deauth(&parameters, frame, sizeof(frame), &frame_length),
                    NZ_ERR_INVALID_ARG);
    parameters.sequence_number = 4095;
    parameters.reason_code = 0;
    NZ_CHECK_EQ_INT(nz_80211_build_deauth(&parameters, frame, sizeof(frame), &frame_length),
                    NZ_ERR_INVALID_ARG);
}

void nz_test_80211(void) {
    test_mac_address_helpers();
    test_builder_golden();
    test_parser_rules();
    test_builder_rejections();
}
