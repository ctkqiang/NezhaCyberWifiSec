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
                       void (*write)(void *user, const char *data, size_t len),
                       void *user) {
    if (telemetry == NULL) {
        return;
    }
    telemetry->write = write;
    telemetry->user = user;
}

void nz_telemetry_emit_frame(const nz_telemetry_t *telemetry, const nz_telemetry_frame_t *frame) {
    char line[NZ_TELEMETRY_LINE_MAX + 1u];
    char sa[NZ_MAC_TEXT_LEN + 1u];
    char da[NZ_MAC_TEXT_LEN + 1u];
    char bssid[NZ_MAC_TEXT_LEN + 1u];
    int written;
    size_t used;

    if (telemetry == NULL || telemetry->write == NULL || frame == NULL ||
        frame->profile_id == NULL || frame->view == NULL) {
        return;
    }

    nz_mac_format(&frame->view->addr2, sa);
    nz_mac_format(&frame->view->addr1, da);
    nz_mac_format(&frame->view->addr3, bssid);

    written = snprintf(line,
                       sizeof(line),
                       "RX ts_us=%" PRIu32 " ch=%u rssi=%d len=%u cap=%u trunc=%u "
                       "profile=%s mgmt=%s sa=%s da=%s bssid=%s seq=%u",
                       frame->timestamp_us,
                       (unsigned) frame->channel,
                       (int) frame->rssi,
                       (unsigned) frame->wire_len,
                       (unsigned) frame->captured_len,
                       (unsigned) (frame->truncated ? 1u : 0u),
                       frame->profile_id,
                       nz_80211_subtype_name(frame->view->subtype),
                       sa,
                       da,
                       bssid,
                       (unsigned) frame->view->sequence_number);
    if (written < 0 || (size_t) written >= sizeof(line)) {
        return;
    }
    used = (size_t) written;

    if (nz_80211_view_is_deauth(frame->view)) {
        uint16_t reason = 0;
        if (nz_80211_deauth_reason(frame->view, &reason) == NZ_OK) {
            written = snprintf(line + used, sizeof(line) - used, " reason=%u", (unsigned) reason);
            if (written < 0 || (size_t) written >= sizeof(line) - used) {
                return;
            }
            used += (size_t) written;
        }
    }

    if (used + 1u >= sizeof(line)) {
        return;
    }
    written = snprintf(line + used, sizeof(line) - used, "\n");
    if (written != 1) {
        return;
    }
    nz_telemetry_write(telemetry, line, used + 1u);
}

void nz_telemetry_emit_channel(const nz_telemetry_t *telemetry, uint8_t channel) {
    char line[48];
    int written;

    written = snprintf(line, sizeof(line), "EVENT event=channel channel=%u\n", (unsigned) channel);
    if (written > 0 && (size_t) written < sizeof(line)) {
        nz_telemetry_write(telemetry, line, (size_t) written);
    }
}

void nz_telemetry_emit_session_end(const nz_telemetry_t *telemetry, const char *reason) {
    char line[80];
    int written;

    if (reason == NULL) {
        return;
    }
    written = snprintf(line, sizeof(line), "EVENT event=session-end reason=%s\n", reason);
    if (written > 0 && (size_t) written < sizeof(line)) {
        nz_telemetry_write(telemetry, line, (size_t) written);
    }
}
