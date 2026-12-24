#include "nz_selftest.h"

#include "fake_radio.h"
#include "nz_control.h"
#include "nz_engine.h"
#include "test_support.h"

#include <string.h>

static nz_engine_t s_engine;
static nz_fake_radio_t s_fake_radio;
static nz_radio_t s_radio;
static nz_test_capture_t s_output_capture;
static nz_telemetry_t s_telemetry;
static nz_control_t s_control;

static void setup_control(void) {
    nz_control_transport_t transport;

    nz_test_capture_init(&s_output_capture);
    nz_fake_radio_init(&s_fake_radio, &s_radio);
    s_fake_radio.current_time_milliseconds = 10000;
    nz_telemetry_init(&s_telemetry, nz_test_capture_write, &s_output_capture);
    NZ_CHECK_EQ_INT(nz_engine_init(&s_engine, &s_radio, nz_test_profiles, 2, &s_telemetry), NZ_OK);
    transport.write = nz_test_capture_write;
    transport.user = &s_output_capture;
    NZ_CHECK_EQ_INT(nz_control_init(&s_control, &s_engine, transport), NZ_OK);
    nz_test_capture_clear(&s_output_capture);
}

static void feed(const char *text) {
    nz_control_feed(&s_control, (const uint8_t *) text, strlen(text));
}

static void test_help_and_parser(void) {
    char long_line[NZ_CONTROL_LINE_MAX_LENGTH + 4u];

    setup_control();
    nz_control_greet(&s_control);
    NZ_CHECK_CONTAINS(&s_output_capture, "NezhaCyberWifiSec");
    NZ_CHECK_CONTAINS(&s_output_capture, "LOCKED");
    nz_test_capture_clear(&s_output_capture);

    feed("help\n");
    NZ_CHECK_CONTAINS(&s_output_capture, "deauth");
    NZ_CHECK_CONTAINS(&s_output_capture, "disarm");
    NZ_CHECK_CONTAINS(&s_output_capture, "允许清单");
    nz_test_capture_clear(&s_output_capture);

    feed("profiles\r\n");
    NZ_CHECK_CONTAINS(&s_output_capture, "lab-a");
    NZ_CHECK_CONTAINS(&s_output_capture, "lab-b");
    NZ_CHECK_CONTAINS(&s_output_capture, "station[0]");
    nz_test_capture_clear(&s_output_capture);

    feed("status\n");
    NZ_CHECK_CONTAINS(&s_output_capture, "状态:");
    NZ_CHECK_CONTAINS(&s_output_capture, "LOCKED");
    NZ_CHECK_CONTAINS(&s_output_capture, "fake-radio");
    NZ_CHECK_CONTAINS(&s_output_capture, "原始deauth能力: 已声明（未验证）");
    nz_test_capture_clear(&s_output_capture);

    feed("stats\n");
    NZ_CHECK_CONTAINS(&s_output_capture, "RING:");
    NZ_CHECK_CONTAINS(&s_output_capture, "RX:");
    nz_test_capture_clear(&s_output_capture);

    feed("nonsense\n");
    NZ_CHECK_CONTAINS(&s_output_capture, "未知命令");
    nz_test_capture_clear(&s_output_capture);

    feed("\n");
    NZ_CHECK_EQ_INT(s_output_capture.length, 0);

    nz_control_feed(&s_control, (const uint8_t *) "sta", 3);
    NZ_CHECK_EQ_INT(s_output_capture.length, 0);
    nz_control_feed(&s_control, (const uint8_t *) "tus\n", 4);
    NZ_CHECK_CONTAINS(&s_output_capture, "状态:");
    nz_test_capture_clear(&s_output_capture);

    feed("helpX\b\n");
    NZ_CHECK_CONTAINS(&s_output_capture, "命令（");
    nz_test_capture_clear(&s_output_capture);

    memset(long_line, 'a', NZ_CONTROL_LINE_MAX_LENGTH + 1u);
    long_line[NZ_CONTROL_LINE_MAX_LENGTH + 1u] = '\n';
    long_line[NZ_CONTROL_LINE_MAX_LENGTH + 2u] = '\0';
    feed(long_line);
    NZ_CHECK_CONTAINS(&s_output_capture, "输入行超过");
    nz_test_capture_clear(&s_output_capture);
    feed("status\n");
    NZ_CHECK_CONTAINS(&s_output_capture, "状态:");
    nz_test_capture_clear(&s_output_capture);

    feed("help extra\n");
    NZ_CHECK_CONTAINS(&s_output_capture, "用法: help");
    nz_test_capture_clear(&s_output_capture);
    feed("scan 50\n");
    NZ_CHECK_CONTAINS(&s_output_capture, "dwell_ms 范围");
    nz_test_capture_clear(&s_output_capture);
    feed("scan 100 200\n");
    NZ_CHECK_CONTAINS(&s_output_capture, "用法: scan");
    nz_test_capture_clear(&s_output_capture);
    feed("arm lab-a\n");
    NZ_CHECK_CONTAINS(&s_output_capture, "用法: arm");
    nz_test_capture_clear(&s_output_capture);
    feed("watch maybe\n");
    NZ_CHECK_CONTAINS(&s_output_capture, "用法: watch");
    nz_test_capture_clear(&s_output_capture);

    NZ_CHECK_EQ_INT(nz_control_init(NULL, &s_engine, s_control.transport), NZ_ERR_INVALID_ARG);
}

static void test_survey_and_arm_flow(void) {
    nz_engine_snapshot_t snapshot;

    setup_control();
    feed("scan 300\n");
    NZ_CHECK_CONTAINS(&s_output_capture, "OK scan");
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.state, NZ_LAB_SURVEY);
    NZ_CHECK(s_fake_radio.receive_enabled);
    nz_test_capture_clear(&s_output_capture);

    feed("arm lab-a 02:00:00:00:00:01\n");
    NZ_CHECK_CONTAINS(&s_output_capture, "已有会话");
    nz_test_capture_clear(&s_output_capture);
    feed("scan 600\n");
    NZ_CHECK_CONTAINS(&s_output_capture, "已有会话");
    nz_test_capture_clear(&s_output_capture);
    feed("stop\n");
    NZ_CHECK_CONTAINS(&s_output_capture, "OK disarm");
    NZ_CHECK(!s_fake_radio.receive_enabled);
    nz_test_capture_clear(&s_output_capture);

    feed("arm lab-a 02:00:00:00:00:99\n");
    NZ_CHECK_CONTAINS(&s_output_capture, "不匹配");
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.state, NZ_LAB_LOCKED);
    nz_test_capture_clear(&s_output_capture);
    feed("arm nope 02:00:00:00:00:01\n");
    NZ_CHECK_CONTAINS(&s_output_capture, "未找到该档案");
    nz_test_capture_clear(&s_output_capture);

    feed("arm lab-a 02:00:00:00:00:01\n");
    NZ_CHECK_CONTAINS(&s_output_capture, "OK arm");
    NZ_CHECK_CONTAINS(&s_output_capture, "ttl_ms=120000");
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.state, NZ_LAB_ARMED);
    NZ_CHECK_EQ_INT(snapshot.current_channel, 6);
    nz_test_capture_clear(&s_output_capture);

    feed("arm lab-a 02:00:00:00:00:01\n");
    NZ_CHECK_CONTAINS(&s_output_capture, "已有会话");
    nz_test_capture_clear(&s_output_capture);
    feed("deauth lab-a 03:00:00:00:00:11\n");
    NZ_CHECK_CONTAINS(&s_output_capture, "仅允许非全零单播");
    nz_test_capture_clear(&s_output_capture);
    feed("deauth lab-a 02:00:00:00:00:99\n");
    NZ_CHECK_CONTAINS(&s_output_capture, "不在当前武装");
    NZ_CHECK_EQ_INT(s_fake_radio.transmit_call_count, 0);
    nz_test_capture_clear(&s_output_capture);

    feed("deauth lab-a 02:00:00:00:00:11\n");
    NZ_CHECK_CONTAINS(&s_output_capture, "OK deauth");
    NZ_CHECK_CONTAINS(&s_output_capture, "未确认空中送达");
    NZ_CHECK_EQ_INT(s_fake_radio.transmit_call_count, 1);
    nz_test_capture_clear(&s_output_capture);
    feed("deauth lab-a 02:00:00:00:00:11\n");
    NZ_CHECK_CONTAINS(&s_output_capture, "发送间隔不足");
    NZ_CHECK_EQ_INT(s_fake_radio.transmit_call_count, 1);
    nz_test_capture_clear(&s_output_capture);
    s_fake_radio.current_time_milliseconds += NZ_TRANSMIT_MINIMUM_INTERVAL_MILLISECONDS;
    feed("deauth lab-a 02:00:00:00:00:11\n");
    NZ_CHECK_CONTAINS(&s_output_capture, "OK deauth");
    NZ_CHECK_EQ_INT(s_fake_radio.transmit_call_count, 2);
    nz_test_capture_clear(&s_output_capture);

    feed("deauth lab-b 02:00:00:00:00:21\n");
    NZ_CHECK_CONTAINS(&s_output_capture, "不在当前武装");
    NZ_CHECK_EQ_INT(s_fake_radio.transmit_call_count, 2);
    nz_test_capture_clear(&s_output_capture);
    feed("disarm\n");
    NZ_CHECK_CONTAINS(&s_output_capture, "OK disarm");
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.state, NZ_LAB_LOCKED);
    nz_test_capture_clear(&s_output_capture);
    feed("deauth lab-a 02:00:00:00:00:11\n");
    NZ_CHECK_CONTAINS(&s_output_capture, "未定点武装");
    NZ_CHECK_EQ_INT(s_fake_radio.transmit_call_count, 2);

    nz_test_capture_clear(&s_output_capture);
    feed("watch off\n");
    NZ_CHECK_CONTAINS(&s_output_capture, "OK watch off");
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK(!snapshot.frame_telemetry_enabled);
    nz_test_capture_clear(&s_output_capture);
    feed("watch on\n");
    NZ_CHECK_CONTAINS(&s_output_capture, "OK watch on");
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK(snapshot.frame_telemetry_enabled);
}

static void test_backend_and_stop_failure(void) {
    nz_engine_snapshot_t snapshot;

    setup_control();
    nz_fake_radio_set_capabilities(&s_radio, NZ_RADIO_CAP_PROMISCUOUS);
    s_engine.radio = s_radio;
    feed("arm lab-a 02:00:00:00:00:01\n");
    NZ_CHECK_CONTAINS(&s_output_capture, "OK arm");
    NZ_CHECK_CONTAINS(&s_output_capture, "原始 deauth 后端未声明");
    nz_test_capture_clear(&s_output_capture);
    feed("deauth lab-a 02:00:00:00:00:11\n");
    NZ_CHECK_CONTAINS(&s_output_capture, "原始 deauth 后端不可用");
    NZ_CHECK_CONTAINS(&s_output_capture, "stock ESP-IDF 5.5.4");
    NZ_CHECK_EQ_INT(s_fake_radio.transmit_call_count, 0);
    nz_test_capture_clear(&s_output_capture);
    feed("disarm\n");
    NZ_CHECK_CONTAINS(&s_output_capture, "OK disarm");
    nz_test_capture_clear(&s_output_capture);

    setup_control();
    NZ_CHECK_EQ_INT(nz_engine_arm(&s_engine, "lab-a", &nz_test_profiles[0].bssid), NZ_OK);
    s_fake_radio.receive_stop_result = NZ_ERR_BACKEND;
    feed("disarm\n");
    NZ_CHECK_CONTAINS(&s_output_capture, "关闭混杂接收失败");
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK_EQ_INT(snapshot.state, NZ_LAB_LOCKED);
    NZ_CHECK(snapshot.radio_receive_active);
    s_fake_radio.receive_stop_result = NZ_OK;
    nz_engine_tick(&s_engine);
    nz_engine_snapshot(&s_engine, &snapshot);
    NZ_CHECK(!snapshot.radio_receive_active);
    NZ_CHECK(!s_fake_radio.receive_enabled);
}

void nz_test_control(void) {
    test_help_and_parser();
    test_survey_and_arm_flow();
    test_backend_and_stop_failure();
}
