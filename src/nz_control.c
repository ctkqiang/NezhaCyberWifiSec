#include "nz_control.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#define NZ_CONTROL_REPLY_BUFFER 640u
#define NZ_CONTROL_MAX_TOKENS 4u

static void nz_control_write_formatted(nz_control_t *control, const char *format, ...) {
    char buffer[NZ_CONTROL_REPLY_BUFFER];
    va_list arguments;
    int written;
    size_t length;

    if (control == NULL || !control->initialized || control->transport.write == NULL) {
        return;
    }
    va_start(arguments, format);
    written = vsnprintf(buffer, sizeof(buffer), format, arguments);
    va_end(arguments);
    if (written < 0) {
        return;
    }
    length = (size_t) written;
    if (length >= sizeof(buffer)) {
        length = sizeof(buffer) - 1u;
    }
    control->transport.write(control->transport.user, buffer, length);
}

static const char *nz_control_state_text(nz_lab_state_t state) {
    switch (state) {
        case NZ_LAB_LOCKED:
            return "LOCKED（已锁定）";
        case NZ_LAB_SURVEY:
            return "SURVEY（仅被动巡检）";
        case NZ_LAB_ARMED:
            return "ARMED（定点武装）";
        default:
            return "UNKNOWN";
    }
}

static const char *nz_control_on_off(bool enabled) {
    return enabled ? "开" : "关";
}

static bool nz_control_parse_uint32(const char *text, uint32_t *output) {
    uint32_t value = 0;

    if (text == NULL || output == NULL || *text == '\0') {
        return false;
    }
    for (size_t character_index = 0; text[character_index] != '\0'; ++character_index) {
        uint32_t digit;

        if (text[character_index] < '0' || text[character_index] > '9') {
            return false;
        }
        digit = (uint32_t) (text[character_index] - '0');
        if (value > (UINT32_MAX - digit) / 10u) {
            return false;
        }
        value = value * 10u + digit;
    }
    *output = value;
    return true;
}

static size_t nz_control_tokenize(char *line, char *tokens[], size_t capacity) {
    size_t count = 0;
    char *cursor = line;

    for (;;) {
        while (*cursor == ' ') {
            ++cursor;
        }
        if (*cursor == '\0') {
            break;
        }
        if (count >= capacity) {
            return (size_t) -1;
        }
        tokens[count++] = cursor;
        while (*cursor != '\0' && *cursor != ' ') {
            ++cursor;
        }
        if (*cursor == ' ') {
            *cursor++ = '\0';
        }
    }
    return count;
}

static void nz_control_snapshot(nz_control_t *control, nz_engine_snapshot_t *snapshot) {
    memset(snapshot, 0, sizeof(*snapshot));
    nz_engine_snapshot(control->engine, snapshot);
}

static void nz_control_print_help(nz_control_t *control) {
    static const char *const lines[] = {
        "命令（行尾回车；仅可操作编译期允许清单内的授权目标）:",
        "  help                         显示本帮助",
        "  status                       当前门控、构建、驱动与计数",
        "  profiles                     列出编译期授权档案",
        "  scan [dwell_ms]              被动巡检：仅允许清单内信道，不发帧",
        "  arm <档案id> <确认BSSID>     定点武装，120 秒自动过期",
        "  deauth <档案id> <终端MAC>    发送 1 帧单播 deauth（需已武装）",
        "  disarm | stop                停止会话并关闭混杂接收",
        "  watch on|off                 开关 RX 帧遥测流",
        "  stats                        显示累计计数与固定内存信息",
    };

    for (size_t line_index = 0; line_index < sizeof(lines) / sizeof(lines[0]); ++line_index) {
        nz_control_write_formatted(control, "%s\n", lines[line_index]);
    }
    nz_control_write_formatted(
        control,
        "默认状态 LOCKED；没有运行期追加允许清单的命令。原始 deauth 受构建开关与"
        "驱动后端双重约束。\n");
}

static void nz_control_print_status(nz_control_t *control) {
    nz_engine_snapshot_t snapshot;
    char mac_address[NZ_MAC_TEXT_LENGTH + 1u];

    nz_control_snapshot(control, &snapshot);
    nz_control_write_formatted(control,
                               "状态: %s\n实验构建: %s | 主动TX构建: %s | 原始deauth能力: %s\n"
                               "驱动: %s | RX运行中: %s | 帧遥测: %s\n",
                               nz_control_state_text(snapshot.state),
                               nz_control_on_off(snapshot.lab_build_enabled),
                               nz_control_on_off(snapshot.active_transmit_build_enabled),
                               snapshot.raw_deauth_declared ? "已声明（未验证）" : "未声明",
                               snapshot.radio_name,
                               nz_control_on_off(snapshot.radio_receive_active),
                               nz_control_on_off(snapshot.frame_telemetry_enabled));

    if (snapshot.armed_profile != NULL) {
        nz_mac_address_format(&snapshot.armed_profile->bssid, mac_address);
        nz_control_write_formatted(control,
                                   "武装档案: %s | BSSID: %s | 信道: %u\n",
                                   snapshot.armed_profile->profile_id,
                                   mac_address,
                                   (unsigned) snapshot.current_channel);
    } else if (snapshot.state == NZ_LAB_SURVEY) {
        nz_control_write_formatted(control,
                                   "巡检模式: 允许清单信道 | 当前信道: %u\n",
                                   (unsigned) snapshot.current_channel);
    } else {
        nz_control_write_formatted(control,
                                   "当前档案: 无 | 当前信道: %u\n",
                                   (unsigned) snapshot.current_channel);
    }

    nz_control_write_formatted(control,
                               "会话剩余: %lu ms | TX: %lu/%u（剩余 %lu）| 最小间隔: %u ms\n",
                               (unsigned long) snapshot.session_remaining_milliseconds,
                               (unsigned long) snapshot.transmit_attempts,
                               (unsigned) NZ_TRANSMIT_SESSION_BUDGET,
                               (unsigned long) snapshot.transmit_remaining,
                               (unsigned) NZ_TRANSMIT_MINIMUM_INTERVAL_MILLISECONDS);
    nz_control_write_formatted(control,
                               "RX: matched=%lu filtered=%lu malformed=%lu stale=%lu dropped=%lu "
                               "truncated=%lu telemetry_skipped=%lu\n",
                               (unsigned long) snapshot.matched_frame_count,
                               (unsigned long) snapshot.filtered_frame_count,
                               (unsigned long) snapshot.malformed_frame_count,
                               (unsigned long) snapshot.stale_frame_count,
                               (unsigned long) snapshot.dropped_frame_count,
                               (unsigned long) snapshot.truncated_frame_count,
                               (unsigned long) snapshot.telemetry_skipped_count);
    nz_control_write_formatted(
        control,
        "TX: queued=%lu failed=%lu | CH切换: %lu | 环形: %lu/%lu（静态 %lu B）\n",
        (unsigned long) snapshot.transmit_queued_count,
        (unsigned long) snapshot.transmit_failed_count,
        (unsigned long) snapshot.channel_switch_count,
        (unsigned long) snapshot.receive_ring_used_slots,
        (unsigned long) snapshot.receive_ring_capacity,
        (unsigned long) snapshot.receive_ring_static_bytes);
    if (snapshot.last_error != NZ_OK) {
        nz_control_write_formatted(control, "最近错误: %s\n", nz_result_text(snapshot.last_error));
    }
    if (snapshot.active_transmit_build_enabled) {
        if (!snapshot.raw_deauth_declared) {
            nz_control_write_formatted(
                control,
                "提示: stock ESP-IDF 5.5.4 拒绝 deauth 原始帧；未声明 deauth 后端时"
                "发送会被拒绝。\n");
        } else {
            nz_control_write_formatted(
                control,
                "提示: 原始 deauth 能力为编译期声明，未做运行时或空中验证；驱动仍可能"
                "拒绝。\n");
        }
    }
}

static void nz_control_print_profiles(nz_control_t *control) {
    nz_engine_snapshot_t snapshot;
    char mac_address[NZ_MAC_TEXT_LENGTH + 1u];

    nz_control_snapshot(control, &snapshot);
    if (snapshot.profile_count == 0) {
        nz_control_write_formatted(
            control,
            "授权档案: 0 条。请在 src/nz_lab_allowlist.c 中登记经书面授权的实验室目标"
            "并重新构建；运行期不提供追加命令。\n");
        return;
    }

    nz_control_write_formatted(control,
                               "授权档案: %lu 条（编译期静态允许清单）\n",
                               (unsigned long) snapshot.profile_count);
    for (size_t profile_index = 0; profile_index < snapshot.profile_count; ++profile_index) {
        const nz_lab_profile_t *profile = &snapshot.profiles[profile_index];

        nz_mac_address_format(&profile->bssid, mac_address);
        nz_control_write_formatted(control,
                                   "profile[%lu] id=%s bssid=%s ch=%u stations=%u\n",
                                   (unsigned long) profile_index,
                                   profile->profile_id,
                                   mac_address,
                                   (unsigned) profile->channel,
                                   (unsigned) profile->station_count);
        for (uint8_t station_index = 0; station_index < profile->station_count; ++station_index) {
            nz_mac_address_format(&profile->stations[station_index], mac_address);
            nz_control_write_formatted(control,
                                       "  station[%u]=%s\n",
                                       (unsigned) station_index,
                                       mac_address);
        }
    }
}

static void nz_control_print_stats(nz_control_t *control) {
    nz_engine_snapshot_t snapshot;

    nz_control_snapshot(control, &snapshot);
    nz_control_write_formatted(control,
                               "RX: matched=%lu filtered=%lu malformed=%lu stale=%lu dropped=%lu "
                               "truncated=%lu telemetry_skipped=%lu\n",
                               (unsigned long) snapshot.matched_frame_count,
                               (unsigned long) snapshot.filtered_frame_count,
                               (unsigned long) snapshot.malformed_frame_count,
                               (unsigned long) snapshot.stale_frame_count,
                               (unsigned long) snapshot.dropped_frame_count,
                               (unsigned long) snapshot.truncated_frame_count,
                               (unsigned long) snapshot.telemetry_skipped_count);
    for (size_t profile_index = 0; profile_index < snapshot.profile_count; ++profile_index) {
        nz_control_write_formatted(
            control,
            "RX profile[%lu] id=%s matched=%lu\n",
            (unsigned long) profile_index,
            snapshot.profiles[profile_index].profile_id,
            (unsigned long) snapshot.matched_frame_count_by_profile[profile_index]);
    }
    nz_control_write_formatted(
        control,
        "TX: queued=%lu failed=%lu attempts=%lu | CH: switches=%lu current=%u\n",
        (unsigned long) snapshot.transmit_queued_count,
        (unsigned long) snapshot.transmit_failed_count,
        (unsigned long) snapshot.transmit_attempts,
        (unsigned long) snapshot.channel_switch_count,
        (unsigned) snapshot.current_channel);
    nz_control_write_formatted(control,
                               "RING: used=%lu capacity=%lu static_bytes=%lu | 会话剩余=%lu ms\n",
                               (unsigned long) snapshot.receive_ring_used_slots,
                               (unsigned long) snapshot.receive_ring_capacity,
                               (unsigned long) snapshot.receive_ring_static_bytes,
                               (unsigned long) snapshot.session_remaining_milliseconds);
}

static void nz_control_scan(nz_control_t *control, size_t count, char *tokens[]) {
    uint32_t dwell_milliseconds = (uint32_t) NZ_HOPPER_DEFAULT_DWELL_MILLISECONDS;
    nz_result_t result;

    if (count > 2) {
        nz_control_write_formatted(control, "ERR 用法: scan [dwell_ms]\n");
        return;
    }
    if (count == 2) {
        if (!nz_control_parse_uint32(tokens[1], &dwell_milliseconds) ||
            dwell_milliseconds < (uint32_t) NZ_HOPPER_MINIMUM_DWELL_MILLISECONDS ||
            dwell_milliseconds > (uint32_t) NZ_HOPPER_MAXIMUM_DWELL_MILLISECONDS) {
            nz_control_write_formatted(control,
                                       "ERR dwell_ms 范围: %u..%u\n",
                                       (unsigned) NZ_HOPPER_MINIMUM_DWELL_MILLISECONDS,
                                       (unsigned) NZ_HOPPER_MAXIMUM_DWELL_MILLISECONDS);
            return;
        }
    }
    result = nz_engine_begin_survey(control->engine, dwell_milliseconds);
    if (result == NZ_OK) {
        nz_control_write_formatted(
            control,
            "OK scan 已进入被动巡检（仅允许清单信道，不发送任何帧，dwell_ms=%lu）\n",
            (unsigned long) dwell_milliseconds);
    } else if (result == NZ_ERR_STATE) {
        nz_control_write_formatted(control, "ERR scan: 已有会话；请先 disarm。\n");
    } else if (result == NZ_ERR_DENIED) {
        nz_control_write_formatted(control, "ERR scan: 允许清单为空，拒绝巡检。\n");
    } else if (result == NZ_ERR_UNSUPPORTED) {
        nz_control_write_formatted(control, "ERR scan: 实验室构建或射频未启用。\n");
    } else {
        nz_control_write_formatted(control, "ERR scan: %s\n", nz_result_text(result));
    }
}

static void nz_control_arm(nz_control_t *control, size_t count, char *tokens[]) {
    nz_mac_address_t confirm_bssid;
    nz_engine_snapshot_t snapshot;
    nz_result_t result;

    if (count != 3) {
        nz_control_write_formatted(control, "ERR 用法: arm <档案id> <确认BSSID>\n");
        return;
    }
    if (!nz_mac_address_parse(tokens[2], &confirm_bssid)) {
        nz_control_write_formatted(control, "ERR arm: 确认 BSSID 必须是 aa:bb:cc:dd:ee:ff。\n");
        return;
    }
    result = nz_engine_arm(control->engine, tokens[1], &confirm_bssid);
    if (result == NZ_OK) {
        nz_control_snapshot(control, &snapshot);
        nz_control_write_formatted(
            control,
            "OK arm 已武装档案=%s 信道=%u ttl_ms=%lu（全程仅限该档案的允许终端）\n",
            snapshot.armed_profile != NULL ? snapshot.armed_profile->profile_id : "?",
            (unsigned) snapshot.current_channel,
            (unsigned long) snapshot.session_remaining_milliseconds);
        if (!snapshot.active_transmit_build_enabled) {
            nz_control_write_formatted(control, "提示: 当前构建未启用主动发送，仅可监听。\n");
        } else if (!snapshot.raw_deauth_declared) {
            nz_control_write_formatted(
                control,
                "提示: 原始 deauth 后端未声明；deauth 将被拒绝（stock ESP-IDF 5.5.4 "
                "不允许 deauth 原始帧）。\n");
        } else {
            nz_control_write_formatted(
                control,
                "提示: 原始 deauth 为编译期声明（未验证）；驱动仍可能拒绝。\n");
        }
        return;
    }
    if (result == NZ_ERR_NOT_FOUND) {
        nz_control_write_formatted(control, "ERR arm: 未找到该档案。\n");
    } else if (result == NZ_ERR_DENIED) {
        nz_control_write_formatted(control, "ERR arm: 确认 BSSID 与档案不匹配，拒绝武装。\n");
    } else if (result == NZ_ERR_STATE) {
        nz_control_write_formatted(control, "ERR arm: 已有会话；请先 disarm。\n");
    } else if (result == NZ_ERR_UNSUPPORTED) {
        nz_control_write_formatted(control, "ERR arm: 实验室构建或射频未启用。\n");
    } else {
        nz_control_write_formatted(control, "ERR arm: %s\n", nz_result_text(result));
    }
}

static void nz_control_deauth(nz_control_t *control, size_t count, char *tokens[]) {
    nz_mac_address_t station;
    nz_engine_snapshot_t snapshot;
    nz_result_t result;

    if (count != 3) {
        nz_control_write_formatted(control, "ERR 用法: deauth <档案id> <终端MAC>\n");
        return;
    }
    if (!nz_mac_address_parse(tokens[2], &station)) {
        nz_control_write_formatted(control, "ERR deauth: 终端 MAC 必须是 aa:bb:cc:dd:ee:ff。\n");
        return;
    }
    if (!nz_mac_address_is_unicast(&station)) {
        nz_control_write_formatted(control,
                                   "ERR deauth: 仅允许非全零单播终端地址，禁止广播/组播。\n");
        return;
    }
    result = nz_engine_deauth(control->engine, tokens[1], &station);
    if (result == NZ_OK) {
        nz_control_snapshot(control, &snapshot);
        nz_control_write_formatted(
            control,
            "OK deauth 已向驱动提交 1 帧（未确认空中送达）终端=%s 剩余预算=%lu\n",
            tokens[2],
            (unsigned long) snapshot.transmit_remaining);
    } else if (result == NZ_ERR_STATE) {
        nz_control_write_formatted(control, "ERR deauth: 未定点武装、会话已过期或信道不匹配。\n");
    } else if (result == NZ_ERR_BACKEND) {
        nz_control_write_formatted(
            control,
            "ERR deauth: 原始 deauth 后端不可用或驱动拒绝；stock ESP-IDF 5.5.4 会拒绝 "
            "deauth。\n");
    } else if (result == NZ_ERR_UNSUPPORTED) {
        nz_control_write_formatted(control, "ERR deauth: 主动发送构建未启用。\n");
    } else if (result == NZ_ERR_DENIED) {
        nz_control_write_formatted(control, "ERR deauth: 目标终端或档案不在当前武装允许范围内。\n");
    } else if (result == NZ_ERR_RATE_LIMIT) {
        nz_control_write_formatted(control, "ERR deauth: %s。\n", nz_result_text(result));
    } else if (result == NZ_ERR_BUDGET) {
        nz_control_write_formatted(control,
                                   "ERR deauth: %s；请 disarm 后重新开始会话。\n",
                                   nz_result_text(result));
    } else {
        nz_control_write_formatted(control, "ERR deauth: %s\n", nz_result_text(result));
    }
}

static void nz_control_disarm(nz_control_t *control, size_t count) {
    nz_result_t result;

    if (count != 1) {
        nz_control_write_formatted(control, "ERR 用法: disarm | stop\n");
        return;
    }
    result = nz_engine_disarm(control->engine);
    if (result == NZ_OK) {
        nz_control_write_formatted(control, "OK disarm 门控已锁定，混杂接收已关闭。\n");
    } else if (result == NZ_ERR_BACKEND) {
        nz_control_write_formatted(
            control,
            "ERR disarm: 关闭混杂接收失败；门控已锁定，主循环将继续重试关闭。\n");
    } else {
        nz_control_write_formatted(control, "ERR disarm: %s\n", nz_result_text(result));
    }
}

static void nz_control_watch(nz_control_t *control, size_t count, char *tokens[]) {
    bool enabled;
    nz_result_t result;

    if (count != 2 || (strcmp(tokens[1], "on") != 0 && strcmp(tokens[1], "off") != 0)) {
        nz_control_write_formatted(control, "ERR 用法: watch on|off\n");
        return;
    }
    enabled = strcmp(tokens[1], "on") == 0;
    result = nz_engine_set_watch(control->engine, enabled);
    if (result == NZ_OK) {
        nz_control_write_formatted(control, "OK watch %s\n", enabled ? "on" : "off");
    } else {
        nz_control_write_formatted(control, "ERR watch: %s\n", nz_result_text(result));
    }
}

static void nz_control_execute(nz_control_t *control, char *line) {
    char *tokens[NZ_CONTROL_MAX_TOKENS];
    size_t count = nz_control_tokenize(line, tokens, NZ_CONTROL_MAX_TOKENS);

    if (count == 0) {
        return;
    }
    if (count == (size_t) -1) {
        nz_control_write_formatted(control, "ERR 参数过多；输入 help 查看用法。\n");
        return;
    }

    if (strcmp(tokens[0], "help") == 0) {
        if (count != 1) {
            nz_control_write_formatted(control, "ERR 用法: help\n");
            return;
        }
        nz_control_print_help(control);
    } else if (strcmp(tokens[0], "status") == 0) {
        if (count != 1) {
            nz_control_write_formatted(control, "ERR 用法: status\n");
            return;
        }
        nz_control_print_status(control);
    } else if (strcmp(tokens[0], "profiles") == 0) {
        if (count != 1) {
            nz_control_write_formatted(control, "ERR 用法: profiles\n");
            return;
        }
        nz_control_print_profiles(control);
    } else if (strcmp(tokens[0], "stats") == 0) {
        if (count != 1) {
            nz_control_write_formatted(control, "ERR 用法: stats\n");
            return;
        }
        nz_control_print_stats(control);
    } else if (strcmp(tokens[0], "scan") == 0) {
        nz_control_scan(control, count, tokens);
    } else if (strcmp(tokens[0], "arm") == 0) {
        nz_control_arm(control, count, tokens);
    } else if (strcmp(tokens[0], "deauth") == 0) {
        nz_control_deauth(control, count, tokens);
    } else if (strcmp(tokens[0], "disarm") == 0 || strcmp(tokens[0], "stop") == 0) {
        nz_control_disarm(control, count);
    } else if (strcmp(tokens[0], "watch") == 0) {
        nz_control_watch(control, count, tokens);
    } else {
        nz_control_write_formatted(control, "ERR 未知命令；输入 help 查看可用命令。\n");
    }
}

nz_result_t nz_control_init(nz_control_t *control,
                            nz_engine_t *engine,
                            nz_control_transport_t transport) {
    if (control == NULL || engine == NULL || transport.write == NULL) {
        return NZ_ERR_INVALID_ARG;
    }
    if (!engine->initialized) {
        return NZ_ERR_STATE;
    }
    memset(control, 0, sizeof(*control));
    control->engine = engine;
    control->transport = transport;
    control->initialized = true;
    return NZ_OK;
}

void nz_control_feed(nz_control_t *control, const uint8_t *bytes, size_t length) {
    if (control == NULL || !control->initialized || bytes == NULL) {
        return;
    }

    for (size_t byte_index = 0; byte_index < length; ++byte_index) {
        uint8_t value = bytes[byte_index];

        if (value == '\r' || value == '\n') {
            if (control->overflow) {
                nz_control_write_formatted(control,
                                           "ERR 输入行超过 %u 字节，已整行丢弃。\n",
                                           (unsigned) NZ_CONTROL_LINE_MAX_LENGTH);
            } else if (control->length > 0) {
                control->line[control->length] = '\0';
                nz_control_execute(control, control->line);
            }
            control->length = 0;
            control->overflow = false;
            continue;
        }
        if (value == '\b' || value == 0x7fu) {
            if (!control->overflow && control->length > 0) {
                --control->length;
            }
            continue;
        }
        if (value == '\t') {
            value = ' ';
        }
        if (value < 0x20u || value > 0x7eu) {
            continue;
        }
        if (control->overflow) {
            continue;
        }
        if (control->length >= (size_t) NZ_CONTROL_LINE_MAX_LENGTH) {
            control->overflow = true;
            control->length = 0;
            continue;
        }
        control->line[control->length++] = (char) value;
    }
}

void nz_control_greet(nz_control_t *control) {
    nz_control_write_formatted(control,
                               "NezhaCyberWifiSec 无线安全实验室原型\n"
                               "仅限经书面授权、隔离的实验室环境；初始状态 LOCKED。\n"
                               "输入 help 查看命令。\n");
}
