#include "nz_portal.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

static const char *nz_portal_bool_text(bool value) {
    return value ? "true" : "false";
}

static nz_mac_address_t nz_portal_broadcast_address(void) {
    nz_mac_address_t address;

    memset(address.octets, 0xff, sizeof(address.octets));
    return address;
}

size_t nz_portal_json_escape(char *output, size_t capacity, const char *input) {
    size_t used = 0;

    if (output == NULL || capacity == 0) {
        return 0;
    }
    if (input == NULL) {
        input = "";
    }

    for (const unsigned char *cursor = (const unsigned char *) input; *cursor != 0u; ++cursor) {
        char escaped[8];
        const char *text = escaped;
        size_t text_length = 0;

        switch (*cursor) {
            case '"':
                text = "\\\"";
                text_length = 2;
                break;
            case '\\':
                text = "\\\\";
                text_length = 2;
                break;
            case '\b':
                text = "\\b";
                text_length = 2;
                break;
            case '\f':
                text = "\\f";
                text_length = 2;
                break;
            case '\n':
                text = "\\n";
                text_length = 2;
                break;
            case '\r':
                text = "\\r";
                text_length = 2;
                break;
            case '\t':
                text = "\\t";
                text_length = 2;
                break;
            default:
                if (*cursor < 0x20u) {
                    text_length =
                        (size_t) snprintf(escaped, sizeof(escaped), "\\u%04x", (unsigned) *cursor);
                } else {
                    escaped[0] = (char) *cursor;
                    escaped[1] = '\0';
                    text_length = 1;
                }
                break;
        }

        if (used + text_length >= capacity) {
            break;
        }
        memcpy(output + used, text, text_length);
        used += text_length;
    }
    output[used] = '\0';
    return used;
}

static size_t nz_portal_append(char *output,
                               size_t capacity,
                               size_t used,
                               const char *format,
                               ...) {
    va_list arguments;
    int written;

    if (output == NULL || capacity == 0 || used >= capacity) {
        return used;
    }

    va_start(arguments, format);
    written = vsnprintf(output + used, capacity - used, format, arguments);
    va_end(arguments);
    if (written < 0) {
        return used;
    }
    if ((size_t) written >= capacity - used) {
        return capacity - 1u;
    }
    return used + (size_t) written;
}

void nz_portal_init(nz_portal_t *portal) {
    if (portal == NULL) {
        return;
    }

    memset(portal, 0, sizeof(*portal));
    portal->current_channel = (uint8_t) NZ_PORTAL_AP_CHANNEL;
}

void nz_portal_set_message(nz_portal_t *portal, const char *message) {
    if (portal == NULL) {
        return;
    }
    if (message == NULL) {
        portal->message[0] = '\0';
        return;
    }
    (void) snprintf(portal->message, sizeof(portal->message), "%s", message);
}

void nz_portal_set_scan_results(nz_portal_t *portal,
                                const nz_portal_access_point_t *access_points,
                                size_t count) {
    size_t limited_count;

    if (portal == NULL) {
        return;
    }
    if (access_points == NULL) {
        count = 0;
    }
    limited_count = count > NZ_PORTAL_MAX_ACCESS_POINTS ? NZ_PORTAL_MAX_ACCESS_POINTS : count;
    portal->access_point_count = limited_count;
    for (size_t index = 0; index < limited_count; ++index) {
        portal->access_points[index] = access_points[index];
    }

    for (size_t index = 1; index < limited_count; ++index) {
        nz_portal_access_point_t current = portal->access_points[index];
        size_t target = index;

        while (target > 0u && portal->access_points[target - 1u].rssi < current.rssi) {
            portal->access_points[target] = portal->access_points[target - 1u];
            --target;
        }
        portal->access_points[target] = current;
    }
    portal->scan_completed = true;
}

nz_result_t nz_portal_begin_attack(nz_portal_t *portal,
                                   size_t access_point_index,
                                   const nz_mac_address_t *station,
                                   uint32_t seconds,
                                   uint32_t current_time_milliseconds) {
    const nz_portal_access_point_t *access_point;
    nz_mac_address_t broadcast = nz_portal_broadcast_address();
    nz_mac_address_t target_station;
    bool use_broadcast;

    if (portal == NULL) {
        return NZ_ERR_INVALID_ARG;
    }
    if (portal->scanning || portal->scan_requested) {
        return NZ_ERR_STATE;
    }
    if (portal->attack.active) {
        return NZ_ERR_STATE;
    }
    if (access_point_index >= portal->access_point_count) {
        return NZ_ERR_NOT_FOUND;
    }
    if (seconds < NZ_PORTAL_MIN_ATTACK_SECONDS || seconds > NZ_PORTAL_MAX_ATTACK_SECONDS) {
        return NZ_ERR_INVALID_ARG;
    }

    access_point = &portal->access_points[access_point_index];
    if (access_point->channel < NZ_LAB_CHANNEL_MIN || access_point->channel > NZ_LAB_CHANNEL_MAX) {
        return NZ_ERR_INVALID_ARG;
    }

    use_broadcast = station == NULL || nz_mac_address_equal(station, &broadcast);
    if (use_broadcast) {
        target_station = broadcast;
    } else {
        if (!nz_mac_address_is_unicast(station) ||
            nz_mac_address_equal(station, &access_point->bssid)) {
            return NZ_ERR_INVALID_ARG;
        }
        target_station = *station;
    }

    memset(&portal->attack, 0, sizeof(portal->attack));
    portal->attack.active = true;
    portal->attack.access_point_index = access_point_index;
    (void) snprintf(portal->attack.ssid, sizeof(portal->attack.ssid), "%s", access_point->ssid);
    portal->attack.bssid = access_point->bssid;
    portal->attack.station = target_station;
    portal->attack.broadcast = use_broadcast;
    portal->attack.channel = access_point->channel;
    portal->attack.started_time_milliseconds = current_time_milliseconds;
    portal->attack.ends_time_milliseconds = current_time_milliseconds + seconds * 1000u;
    portal->attack.next_send_time_milliseconds = current_time_milliseconds;
    portal->attack_stop_requested = false;

    return NZ_OK;
}

void nz_portal_end_attack(nz_portal_t *portal) {
    if (portal == NULL) {
        return;
    }

    portal->attack.active = false;
    portal->attack.next_send_time_milliseconds = 0u;
    portal->attack_stop_requested = false;
}

bool nz_portal_attack_due(const nz_portal_t *portal, uint32_t current_time_milliseconds) {
    if (portal == NULL || !portal->attack.active) {
        return false;
    }
    if (nz_portal_attack_expired(portal, current_time_milliseconds)) {
        return false;
    }
    return (int32_t) (current_time_milliseconds - portal->attack.next_send_time_milliseconds) >= 0;
}

bool nz_portal_attack_expired(const nz_portal_t *portal, uint32_t current_time_milliseconds) {
    if (portal == NULL || !portal->attack.active) {
        return false;
    }
    return (int32_t) (current_time_milliseconds - portal->attack.ends_time_milliseconds) >= 0;
}

size_t nz_portal_format_status_json(const nz_portal_t *portal,
                                    bool raw_deauth_enabled,
                                    bool active_transmit_enabled,
                                    uint32_t current_time_milliseconds,
                                    char *output,
                                    size_t capacity) {
    char escaped_message[NZ_PORTAL_MESSAGE_MAX_LENGTH * 6u + 1u];
    char escaped_attack_ssid[NZ_PORTAL_SSID_MAX_LENGTH * 6u + 1u];
    char bssid_text[NZ_MAC_TEXT_LENGTH + 1u];
    char station_text[NZ_MAC_TEXT_LENGTH + 1u];
    nz_mac_address_t broadcast_address;
    const nz_mac_address_t *station_address;
    uint32_t seconds_left = 0;
    size_t used = 0;
    const char *led_mode;

    if (output == NULL || capacity == 0 || portal == NULL) {
        return 0;
    }
    output[0] = '\0';

    if (portal->attack.active) {
        int32_t remaining =
            (int32_t) (portal->attack.ends_time_milliseconds - current_time_milliseconds);
        if (remaining > 0) {
            seconds_left = (uint32_t) ((remaining + 999) / 1000);
        }
        station_address = &portal->attack.station;
        nz_mac_address_format(&portal->attack.bssid, bssid_text);
        nz_portal_json_escape(escaped_attack_ssid,
                              sizeof(escaped_attack_ssid),
                              portal->attack.ssid);
    } else {
        broadcast_address = nz_portal_broadcast_address();
        station_address = &broadcast_address;
        bssid_text[0] = '\0';
        escaped_attack_ssid[0] = '\0';
    }
    nz_mac_address_format(station_address, station_text);
    nz_portal_json_escape(escaped_message, sizeof(escaped_message), portal->message);
    led_mode = portal->scanning ? "scan" : (portal->attack.active ? "attack" : "idle");

    used = nz_portal_append(
        output,
        capacity,
        used,
        "{\"portal\":\"ready\",\"ssid\":\"%s\",\"ip\":\"%s\","
        "\"channel\":%u,\"scanning\":%s,\"scan_count\":%lu,"
        "\"attack_active\":%s,\"attack_ssid\":\"%s\","
        "\"attack_bssid\":\"%s\",\"attack_channel\":%u,"
        "\"attack_station\":\"%s\",\"attack_broadcast\":%s,"
        "\"attack_seconds_left\":%lu,\"attack_frames_sent\":%lu,"
        "\"attack_frames_failed\":%lu,\"raw_deauth\":%s,"
        "\"active_tx\":%s,\"led_mode\":\"%s\",\"message\":\"%s\"}",
        NZ_PORTAL_SSID,
        NZ_PORTAL_IP_ADDRESS,
        (unsigned) portal->current_channel,
        nz_portal_bool_text(portal->scanning),
        (unsigned long) portal->access_point_count,
        nz_portal_bool_text(portal->attack.active),
        escaped_attack_ssid,
        bssid_text,
        portal->attack.active ? (unsigned) portal->attack.channel : 0u,
        station_text,
        nz_portal_bool_text(portal->attack.active ? portal->attack.broadcast : true),
        (unsigned long) seconds_left,
        (unsigned long) portal->attack.frames_sent,
        (unsigned long) portal->attack.frames_failed,
        nz_portal_bool_text(raw_deauth_enabled),
        nz_portal_bool_text(active_transmit_enabled),
        led_mode,
        escaped_message);
    return used;
}

size_t nz_portal_format_access_points_json(const nz_portal_t *portal,
                                           char *output,
                                           size_t capacity) {
    size_t used = 0;

    if (output == NULL || capacity == 0 || portal == NULL) {
        return 0;
    }
    output[0] = '\0';
    used = nz_portal_append(output,
                            capacity,
                            used,
                            "{\"count\":%lu,\"aps\":[",
                            (unsigned long) portal->access_point_count);

    for (size_t index = 0; index < portal->access_point_count; ++index) {
        const nz_portal_access_point_t *access_point = &portal->access_points[index];
        char escaped_ssid[NZ_PORTAL_SSID_MAX_LENGTH * 6u + 1u];
        char bssid_text[NZ_MAC_TEXT_LENGTH + 1u];

        nz_portal_json_escape(escaped_ssid, sizeof(escaped_ssid), access_point->ssid);
        nz_mac_address_format(&access_point->bssid, bssid_text);
        used = nz_portal_append(output,
                                capacity,
                                used,
                                "%s{\"index\":%lu,\"ssid\":\"%s\",\"bssid\":\"%s\","
                                "\"channel\":%u,\"rssi\":%d,\"secure\":%s}",
                                index == 0u ? "" : ",",
                                (unsigned long) index,
                                escaped_ssid,
                                bssid_text,
                                (unsigned) access_point->channel,
                                (int) access_point->rssi,
                                nz_portal_bool_text(access_point->encrypted));
    }
    used = nz_portal_append(output, capacity, used, "]}");
    return used;
}

size_t nz_portal_format_result_json(bool success,
                                    const char *message,
                                    char *output,
                                    size_t capacity) {
    char escaped_message[NZ_PORTAL_MESSAGE_MAX_LENGTH * 6u + 1u];
    size_t used;

    if (output == NULL || capacity == 0) {
        return 0;
    }
    output[0] = '\0';
    nz_portal_json_escape(escaped_message, sizeof(escaped_message), message);
    used = nz_portal_append(output,
                            capacity,
                            0,
                            "{\"ok\":%s,\"message\":\"%s\"}",
                            nz_portal_bool_text(success),
                            escaped_message);
    return used;
}
