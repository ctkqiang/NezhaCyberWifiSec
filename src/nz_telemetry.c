#include "nz_telemetry.h"

#include <inttypes.h>
#include <stdio.h>

static void nz_telemetry_write(const nz_telemetry_t *telemetry, const char *line, size_t length) {
    if (telemetry == NULL || telemetry->write == NULL || line == NULL || length == 0) {
        return;
    }
    telemetry->write(telemetry->user, line, length);
}

void nz_telemetry_init(nz_telemetry_t *telemetry,
                       void (*write)(void *user, const char *data, size_t length),
                       void *user) {
    if (telemetry == NULL) {
        return;
    }
    telemetry->write = write;
    telemetry->user = user;
}

void nz_telemetry_emit_frame(const nz_telemetry_t *telemetry, const nz_telemetry_frame_t *frame) {
    char line[NZ_TELEMETRY_LINE_MAX_LENGTH + 1u];
    char source_address_text[NZ_MAC_TEXT_LENGTH + 1u];
    char destination_address_text[NZ_MAC_TEXT_LENGTH + 1u];
    char bssid_text[NZ_MAC_TEXT_LENGTH + 1u];
    int written_length;
    size_t used_length;

    if (telemetry == NULL || telemetry->write == NULL || frame == NULL ||
        frame->profile_id == NULL || frame->view == NULL) {
        return;
    }

    nz_mac_address_format(&frame->view->source_address, source_address_text);
    nz_mac_address_format(&frame->view->destination_address, destination_address_text);
    nz_mac_address_format(&frame->view->bssid, bssid_text);

    written_length = snprintf(line,
                              sizeof(line),
                              "RX ts_us=%" PRIu32 " ch=%u rssi=%d len=%u cap=%u trunc=%u "
                              "profile=%s mgmt=%s sa=%s da=%s bssid=%s seq=%u",
                              frame->timestamp_microseconds,
                              (unsigned) frame->channel,
                              (int) frame->rssi,
                              (unsigned) frame->wire_length,
                              (unsigned) frame->captured_length,
                              (unsigned) (frame->truncated ? 1u : 0u),
                              frame->profile_id,
                              nz_80211_subtype_name(frame->view->subtype),
                              source_address_text,
                              destination_address_text,
                              bssid_text,
                              (unsigned) frame->view->sequence_number);
    if (written_length < 0 || (size_t) written_length >= sizeof(line)) {
        return;
    }
    used_length = (size_t) written_length;

    if (nz_80211_view_is_deauth(frame->view)) {
        uint16_t reason = 0;

        if (nz_80211_deauth_reason(frame->view, &reason) == NZ_OK) {
            written_length = snprintf(line + used_length,
                                      sizeof(line) - used_length,
                                      " reason=%u",
                                      (unsigned) reason);
            if (written_length < 0 || (size_t) written_length >= sizeof(line) - used_length) {
                return;
            }
            used_length += (size_t) written_length;
        }
    }

    if (used_length + 1u >= sizeof(line)) {
        return;
    }
    written_length = snprintf(line + used_length, sizeof(line) - used_length, "\n");
    if (written_length != 1) {
        return;
    }
    nz_telemetry_write(telemetry, line, used_length + 1u);
}

void nz_telemetry_emit_channel(const nz_telemetry_t *telemetry, uint8_t channel) {
    char line[48];
    int written_length;

    written_length =
        snprintf(line, sizeof(line), "EVENT event=channel channel=%u\n", (unsigned) channel);
    if (written_length > 0 && (size_t) written_length < sizeof(line)) {
        nz_telemetry_write(telemetry, line, (size_t) written_length);
    }
}

void nz_telemetry_emit_session_end(const nz_telemetry_t *telemetry, const char *reason) {
    char line[80];
    int written_length;

    if (reason == NULL) {
        return;
    }
    written_length = snprintf(line, sizeof(line), "EVENT event=session-end reason=%s\n", reason);
    if (written_length > 0 && (size_t) written_length < sizeof(line)) {
        nz_telemetry_write(telemetry, line, (size_t) written_length);
    }
}
