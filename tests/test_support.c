#include "test_support.h"

#include <stdio.h>
#include <string.h>

int nz_test_checks = 0;
int nz_test_failures = 0;

const nz_lab_profile_t nz_test_profiles[2] = {
    {
        .id = "lab-a",
        .bssid = NZ_MAC_INIT(0x02, 0x00, 0x00, 0x00, 0x00, 0x01),
        .channel = 6,
        .station_count = 2,
        .stations =
            {
                NZ_MAC_INIT(0x02, 0x00, 0x00, 0x00, 0x00, 0x11),
                NZ_MAC_INIT(0x02, 0x00, 0x00, 0x00, 0x00, 0x12),
            },
    },
    {
        .id = "lab-b",
        .bssid = NZ_MAC_INIT(0x02, 0x00, 0x00, 0x00, 0x00, 0x02),
        .channel = 11,
        .station_count = 1,
        .stations =
            {
                NZ_MAC_INIT(0x02, 0x00, 0x00, 0x00, 0x00, 0x21),
            },
    },
};

void nz_test_capture_init(nz_test_capture_t *capture) {
    if (capture == NULL) {
        return;
    }
    memset(capture, 0, sizeof(*capture));
}

void nz_test_capture_clear(nz_test_capture_t *capture) {
    if (capture == NULL) {
        return;
    }
    capture->length = 0;
    capture->overflow = false;
    capture->data[0] = '\0';
}

void nz_test_capture_write(void *user, const char *data, size_t len) {
    nz_test_capture_t *capture = (nz_test_capture_t *) user;
    size_t available;

    if (capture == NULL || data == NULL || len == 0) {
        return;
    }
    if (capture->length >= sizeof(capture->data) - 1u) {
        capture->overflow = true;
        return;
    }
    available = sizeof(capture->data) - 1u - capture->length;
    if (len > available) {
        len = available;
        capture->overflow = true;
    }
    memcpy(capture->data + capture->length, data, len);
    capture->length += len;
    capture->data[capture->length] = '\0';
}

bool nz_test_capture_contains(const nz_test_capture_t *capture, const char *text) {
    if (capture == NULL || text == NULL) {
        return false;
    }
    return strstr(capture->data, text) != NULL;
}

size_t nz_test_build_mgmt(uint8_t *out,
                          size_t capacity,
                          uint8_t subtype,
                          const nz_mac_t *da,
                          const nz_mac_t *sa,
                          const nz_mac_t *bssid,
                          uint16_t sequence_number) {
    uint16_t sequence_control;

    if (out == NULL || da == NULL || sa == NULL || bssid == NULL ||
        capacity < NZ_80211_HEADER_LEN) {
        return 0;
    }
    memset(out, 0, NZ_80211_HEADER_LEN);
    out[0] = (uint8_t) ((subtype & 0x0fu) << 4u);
    memcpy(out + 4u, da->octets, NZ_MAC_LEN);
    memcpy(out + 10u, sa->octets, NZ_MAC_LEN);
    memcpy(out + 16u, bssid->octets, NZ_MAC_LEN);
    sequence_control = (uint16_t) ((sequence_number & 0x0fffu) << 4u);
    out[22] = (uint8_t) (sequence_control & 0xffu);
    out[23] = (uint8_t) ((sequence_control >> 8u) & 0xffu);
    return NZ_80211_HEADER_LEN;
}
