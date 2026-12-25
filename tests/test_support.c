#include "test_support.h"

#include <stdio.h>
#include <string.h>

int nz_test_checks = 0;
int nz_test_failures = 0;

const nz_lab_profile_t nz_test_profiles[2] = {
    {
        .profile_id = "lab-a",
        .bssid = NZ_MAC_ADDRESS_STATIC_INITIALIZER(0x02, 0x00, 0x00, 0x00, 0x00, 0x01),
        .channel = 6,
        .station_count = 2,
        .stations =
            {
                NZ_MAC_ADDRESS_STATIC_INITIALIZER(0x02, 0x00, 0x00, 0x00, 0x00, 0x11),
                NZ_MAC_ADDRESS_STATIC_INITIALIZER(0x02, 0x00, 0x00, 0x00, 0x00, 0x12),
            },
    },
    {
        .profile_id = "lab-b",
        .bssid = NZ_MAC_ADDRESS_STATIC_INITIALIZER(0x02, 0x00, 0x00, 0x00, 0x00, 0x02),
        .channel = 11,
        .station_count = 1,
        .stations =
            {
                NZ_MAC_ADDRESS_STATIC_INITIALIZER(0x02, 0x00, 0x00, 0x00, 0x00, 0x21),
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

void nz_test_capture_write(void *user, const char *data, size_t length) {
    nz_test_capture_t *capture = (nz_test_capture_t *) user;
    size_t available;

    if (capture == NULL || data == NULL || length == 0) {
        return;
    }
    if (capture->length >= sizeof(capture->data) - 1u) {
        capture->overflow = true;
        return;
    }
    available = sizeof(capture->data) - 1u - capture->length;
    if (length > available) {
        length = available;
        capture->overflow = true;
    }
    memcpy(capture->data + capture->length, data, length);
    capture->length += length;
    capture->data[capture->length] = '\0';
}

bool nz_test_capture_contains(const nz_test_capture_t *capture, const char *text) {
    if (capture == NULL || text == NULL) {
        return false;
    }
    return strstr(capture->data, text) != NULL;
}

size_t nz_test_build_management_frame(uint8_t *output,
                                      size_t capacity,
                                      uint8_t subtype,
                                      const nz_mac_address_t *da,
                                      const nz_mac_address_t *sa,
                                      const nz_mac_address_t *bssid,
                                      uint16_t sequence_number) {
    uint16_t sequence_control;

    if (output == NULL || da == NULL || sa == NULL || bssid == NULL ||
        capacity < NZ_80211_HEADER_LENGTH) {
        return 0;
    }
    memset(output, 0, NZ_80211_HEADER_LENGTH);
    output[0] = (uint8_t) ((subtype & 0x0fu) << 4u);
    memcpy(output + 4u, da->octets, NZ_MAC_ADDRESS_LENGTH);
    memcpy(output + 10u, sa->octets, NZ_MAC_ADDRESS_LENGTH);
    memcpy(output + 16u, bssid->octets, NZ_MAC_ADDRESS_LENGTH);
    sequence_control = (uint16_t) ((sequence_number & 0x0fffu) << 4u);
    output[22] = (uint8_t) (sequence_control & 0xffu);
    output[23] = (uint8_t) ((sequence_control >> 8u) & 0xffu);
    return NZ_80211_HEADER_LENGTH;
}
