#include "test_support.h"

#include "nz_80211.h"
#include "nz_portal.h"

#include <string.h>

static void nz_test_portal_prepare(nz_portal_t *portal, nz_portal_access_point_t *access_points) {
    memset(access_points, 0, sizeof(nz_portal_access_point_t) * 3u);
    (void) snprintf(access_points[0].ssid, sizeof(access_points[0].ssid), "Far AP");
    access_points[0].bssid = NZ_MAC_ADDRESS_INITIALIZER(0x02, 1, 2, 3, 4, 5);
    access_points[0].channel = 1;
    access_points[0].rssi = -82;
    access_points[0].encrypted = true;

    (void) snprintf(access_points[1].ssid, sizeof(access_points[1].ssid), "Lab \"A\"\\B");
    access_points[1].bssid = NZ_MAC_ADDRESS_INITIALIZER(0x02, 6, 7, 8, 9, 10);
    access_points[1].channel = 6;
    access_points[1].rssi = -31;
    access_points[1].encrypted = false;

    (void) snprintf(access_points[2].ssid, sizeof(access_points[2].ssid), "Middle AP");
    access_points[2].bssid = NZ_MAC_ADDRESS_INITIALIZER(0x02, 11, 12, 13, 14, 15);
    access_points[2].channel = 11;
    access_points[2].rssi = -55;
    access_points[2].encrypted = true;

    nz_portal_init(portal);
    nz_portal_set_scan_results(portal, access_points, 3u);
}

static void test_portal_state(void) {
    nz_portal_t portal;
    nz_portal_access_point_t access_points[3];
    nz_mac_address_t station = NZ_MAC_ADDRESS_INITIALIZER(0x02, 0xaa, 0xbb, 0xcc, 0xdd, 0xee);
    nz_mac_address_t invalid_station =
        NZ_MAC_ADDRESS_INITIALIZER(0x03, 0xaa, 0xbb, 0xcc, 0xdd, 0xee);

    nz_test_portal_prepare(&portal, access_points);
    NZ_CHECK_EQ_INT(portal.access_point_count, 3);
    NZ_CHECK(strcmp(portal.access_points[0].ssid, "Lab \"A\"\\B") == 0);
    NZ_CHECK_EQ_INT(portal.access_points[0].rssi, -31);
    NZ_CHECK_EQ_INT(portal.access_points[1].rssi, -55);
    NZ_CHECK_EQ_INT(portal.access_points[2].rssi, -82);
    NZ_CHECK(portal.scan_completed);

    NZ_CHECK_EQ_INT(nz_portal_begin_attack(&portal, 99u, NULL, 15u, 5000u), NZ_ERR_NOT_FOUND);
    NZ_CHECK_EQ_INT(nz_portal_begin_attack(&portal, 0u, NULL, 4u, 5000u), NZ_ERR_INVALID_ARG);
    NZ_CHECK_EQ_INT(nz_portal_begin_attack(&portal, 0u, NULL, 61u, 5000u), NZ_ERR_INVALID_ARG);
    NZ_CHECK_EQ_INT(nz_portal_begin_attack(&portal, 0u, &invalid_station, 15u, 5000u),
                    NZ_ERR_INVALID_ARG);
    NZ_CHECK_EQ_INT(nz_portal_begin_attack(&portal, 0u, &portal.access_points[0].bssid, 15u, 5000u),
                    NZ_ERR_INVALID_ARG);

    portal.scanning = true;
    NZ_CHECK_EQ_INT(nz_portal_begin_attack(&portal, 0u, NULL, 15u, 5000u), NZ_ERR_STATE);
    portal.scanning = false;

    NZ_CHECK_EQ_INT(nz_portal_begin_attack(&portal, 0u, NULL, 15u, 5000u), NZ_OK);
    NZ_CHECK(portal.attack.active);
    NZ_CHECK(portal.attack.broadcast);
    NZ_CHECK_EQ_INT(portal.attack.channel, 6);
    NZ_CHECK_EQ_INT(portal.attack.started_time_milliseconds, 5000);
    NZ_CHECK_EQ_INT(portal.attack.ends_time_milliseconds, 20000);
    NZ_CHECK_EQ_INT(portal.attack.station.octets[0], 0xff);
    NZ_CHECK_EQ_INT(portal.attack.station.octets[5], 0xff);
    NZ_CHECK(nz_portal_attack_due(&portal, 5000u));
    NZ_CHECK(nz_portal_attack_due(&portal, 5100u));
    NZ_CHECK(!nz_portal_attack_expired(&portal, 19999u));
    NZ_CHECK(nz_portal_attack_expired(&portal, 20000u));
    NZ_CHECK(!nz_portal_attack_due(&portal, 20000u));
    NZ_CHECK_EQ_INT(nz_portal_begin_attack(&portal, 0u, NULL, 15u, 6000u), NZ_ERR_STATE);
    nz_portal_end_attack(&portal);
    NZ_CHECK(!portal.attack.active);
    NZ_CHECK(!nz_portal_attack_due(&portal, 6000u));

    NZ_CHECK_EQ_INT(nz_portal_begin_attack(&portal, 1u, &station, 15u, 6000u), NZ_OK);
    NZ_CHECK(!portal.attack.broadcast);
    NZ_CHECK_EQ_INT(portal.attack.channel, 11);
    NZ_CHECK_EQ_INT(portal.attack.station.octets[0], 0x02);
    NZ_CHECK_EQ_INT(portal.attack.station.octets[5], 0xee);
    NZ_CHECK(strcmp(portal.attack.ssid, "Middle AP") == 0);
    nz_portal_end_attack(&portal);

    memset(&portal, 0, sizeof(portal));
    nz_portal_init(&portal);
    nz_portal_set_scan_results(&portal, NULL, 99u);
    NZ_CHECK_EQ_INT(portal.access_point_count, 0);
}

static void test_portal_json(void) {
    nz_portal_t portal;
    nz_portal_access_point_t access_points[3];
    char json[4096];
    size_t length;

    nz_test_portal_prepare(&portal, access_points);
    nz_portal_set_message(&portal, "quoted \"message\"");

    length = nz_portal_format_status_json(&portal, true, true, 7000u, json, sizeof(json));
    NZ_CHECK(length > 0u);
    NZ_CHECK(strstr(json, "\"portal\":\"ready\"") != NULL);
    NZ_CHECK(strstr(json, "\"ssid\":\"NezhaCyber\"") != NULL);
    NZ_CHECK(strstr(json, "\"ip\":\"192.168.4.1\"") != NULL);
    NZ_CHECK(strstr(json, "\"channel\":1") != NULL);
    NZ_CHECK(strstr(json, "\"scanning\":false") != NULL);
    NZ_CHECK(strstr(json, "\"scan_count\":3") != NULL);
    NZ_CHECK(strstr(json, "\"attack_active\":false") != NULL);
    NZ_CHECK(strstr(json, "\"attack_station\":\"ff:ff:ff:ff:ff:ff\"") != NULL);
    NZ_CHECK(strstr(json, "\"attack_broadcast\":true") != NULL);
    NZ_CHECK(strstr(json, "\"raw_deauth\":true") != NULL);
    NZ_CHECK(strstr(json, "\"active_tx\":true") != NULL);
    NZ_CHECK(strstr(json, "\"led_mode\":\"idle\"") != NULL);
    NZ_CHECK(strstr(json, "\"message\":\"quoted \\\"message\\\"\"") != NULL);

    NZ_CHECK_EQ_INT(nz_portal_begin_attack(&portal, 0u, NULL, 15u, 5000u), NZ_OK);
    nz_portal_set_message(&portal, "line one\nline two");
    length = nz_portal_format_status_json(&portal, true, false, 7000u, json, sizeof(json));
    NZ_CHECK(length > 0u);
    NZ_CHECK(strstr(json, "\"attack_active\":true") != NULL);
    NZ_CHECK(strstr(json, "\"attack_ssid\":\"Lab \\\"A\\\"\\\\B\"") != NULL);
    NZ_CHECK(strstr(json, "\"attack_channel\":6") != NULL);
    NZ_CHECK(strstr(json, "\"attack_broadcast\":true") != NULL);
    NZ_CHECK(strstr(json, "\"attack_seconds_left\":13") != NULL);
    NZ_CHECK(strstr(json, "\"attack_frames_sent\":0") != NULL);
    NZ_CHECK(strstr(json, "\"attack_frames_failed\":0") != NULL);
    NZ_CHECK(strstr(json, "\"active_tx\":false") != NULL);
    NZ_CHECK(strstr(json, "\"led_mode\":\"attack\"") != NULL);
    NZ_CHECK(strstr(json, "\"message\":\"line one\\nline two\"") != NULL);

    portal.attack.frames_sent = 12u;
    portal.attack.frames_failed = 3u;
    length = nz_portal_format_status_json(&portal, false, false, 9000u, json, sizeof(json));
    NZ_CHECK(length > 0u);
    NZ_CHECK(strstr(json, "\"attack_seconds_left\":11") != NULL);
    NZ_CHECK(strstr(json, "\"attack_frames_sent\":12") != NULL);
    NZ_CHECK(strstr(json, "\"attack_frames_failed\":3") != NULL);

    nz_portal_end_attack(&portal);
    portal.scanning = true;
    length = nz_portal_format_status_json(&portal, true, true, 9000u, json, sizeof(json));
    NZ_CHECK(length > 0u);
    NZ_CHECK(strstr(json, "\"scanning\":true") != NULL);
    NZ_CHECK(strstr(json, "\"led_mode\":\"scan\"") != NULL);
    portal.scanning = false;

    length = nz_portal_format_access_points_json(&portal, json, sizeof(json));
    NZ_CHECK(length > 0u);
    NZ_CHECK(strstr(json, "\"count\":3") != NULL);
    NZ_CHECK(strstr(json, "\"index\":0") != NULL);
    NZ_CHECK(strstr(json, "\"ssid\":\"Lab \\\"A\\\"\\\\B\"") != NULL);
    NZ_CHECK(strstr(json, "\"bssid\":\"02:06:07:08:09:0a\"") != NULL);
    NZ_CHECK(strstr(json, "\"channel\":6") != NULL);
    NZ_CHECK(strstr(json, "\"rssi\":-31") != NULL);
    NZ_CHECK(strstr(json, "\"secure\":false") != NULL);
    NZ_CHECK(strstr(json, "\"secure\":true") != NULL);

    length = nz_portal_format_result_json(true, "done \"now\"", json, sizeof(json));
    NZ_CHECK(length > 0u);
    NZ_CHECK(strcmp(json, "{\"ok\":true,\"message\":\"done \\\"now\\\"\"}") == 0);
    length = nz_portal_format_result_json(false, "失败", json, sizeof(json));
    NZ_CHECK(length > 0u);
    NZ_CHECK(strcmp(json, "{\"ok\":false,\"message\":\"失败\"}") == 0);
    NZ_CHECK_EQ_INT(nz_portal_format_result_json(true, "x", NULL, 0), 0);
}

static void test_portal_deauth_frames(void) {
    nz_mac_address_t bssid = NZ_MAC_ADDRESS_INITIALIZER(0x02, 0x11, 0x22, 0x33, 0x44, 0x55);
    nz_mac_address_t station = NZ_MAC_ADDRESS_INITIALIZER(0x02, 0xaa, 0xbb, 0xcc, 0xdd, 0xee);
    nz_mac_address_t broadcast = NZ_MAC_ADDRESS_INITIALIZER(0xff, 0xff, 0xff, 0xff, 0xff, 0xff);
    uint8_t frame[NZ_80211_DEAUTH_FRAME_LENGTH];
    size_t length = 0;

    NZ_CHECK_EQ_INT(nz_80211_build_deauth_frame(&broadcast,
                                                &bssid,
                                                &bssid,
                                                0x123u,
                                                (uint16_t) NZ_80211_REASON_CLASS3,
                                                frame,
                                                sizeof(frame),
                                                &length),
                    NZ_OK);
    NZ_CHECK_EQ_INT(length, NZ_80211_DEAUTH_FRAME_LENGTH);
    NZ_CHECK_EQ_INT(frame[0], 0xc0);
    NZ_CHECK_EQ_INT(frame[1], 0x00);
    NZ_CHECK_EQ_INT(frame[4], 0xff);
    NZ_CHECK_EQ_INT(frame[9], 0xff);
    NZ_CHECK_EQ_INT(frame[10], 0x02);
    NZ_CHECK_EQ_INT(frame[15], 0x55);
    NZ_CHECK_EQ_INT(frame[16], 0x02);
    NZ_CHECK_EQ_INT(frame[21], 0x55);
    NZ_CHECK_EQ_INT(frame[22], 0x30);
    NZ_CHECK_EQ_INT(frame[23], 0x12);
    NZ_CHECK_EQ_INT(frame[24], 0x07);
    NZ_CHECK_EQ_INT(frame[25], 0x00);

    NZ_CHECK_EQ_INT(nz_80211_build_deauth_frame(&bssid,
                                                &station,
                                                &bssid,
                                                0x001u,
                                                (uint16_t) NZ_80211_REASON_CLASS3,
                                                frame,
                                                sizeof(frame),
                                                &length),
                    NZ_OK);
    NZ_CHECK_EQ_INT(frame[4], 0x02);
    NZ_CHECK_EQ_INT(frame[9], 0x55);
    NZ_CHECK_EQ_INT(frame[10], 0x02);
    NZ_CHECK_EQ_INT(frame[15], 0xee);

    NZ_CHECK_EQ_INT(nz_80211_build_deauth_frame(NULL,
                                                &bssid,
                                                &bssid,
                                                0u,
                                                (uint16_t) NZ_80211_REASON_CLASS3,
                                                frame,
                                                sizeof(frame),
                                                &length),
                    NZ_ERR_INVALID_ARG);
    NZ_CHECK_EQ_INT(length, 0);
    NZ_CHECK_EQ_INT(nz_80211_build_deauth_frame(&station,
                                                &bssid,
                                                &bssid,
                                                4096u,
                                                (uint16_t) NZ_80211_REASON_CLASS3,
                                                frame,
                                                sizeof(frame),
                                                &length),
                    NZ_ERR_INVALID_ARG);
    NZ_CHECK_EQ_INT(nz_80211_build_deauth_frame(&station,
                                                &bssid,
                                                &bssid,
                                                1u,
                                                0u,
                                                frame,
                                                sizeof(frame),
                                                &length),
                    NZ_ERR_INVALID_ARG);
    NZ_CHECK_EQ_INT(nz_80211_build_deauth_frame(&station,
                                                &bssid,
                                                &bssid,
                                                1u,
                                                (uint16_t) NZ_80211_REASON_CLASS3,
                                                frame,
                                                25u,
                                                &length),
                    NZ_ERR_BUFFER);
}

void nz_test_portal(void) {
    test_portal_state();
    test_portal_json();
    test_portal_deauth_frames();
}
