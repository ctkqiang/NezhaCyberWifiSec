#include "nz_config.h"

#include <stdint.h>

#if NEZHA_ESP32S3_RAW_DEAUTH_BACKEND

int ieee80211_raw_frame_sanity_check(int32_t frame_type,
                                     int32_t frame_subtype,
                                     int32_t frame_reason,
                                     int32_t system_sequence);

int ieee80211_raw_frame_sanity_check(int32_t frame_type,
                                     int32_t frame_subtype,
                                     int32_t frame_reason,
                                     int32_t system_sequence) {
    (void) frame_type;
    (void) frame_subtype;
    (void) frame_reason;
    (void) system_sequence;
    return 0;
}

#endif
