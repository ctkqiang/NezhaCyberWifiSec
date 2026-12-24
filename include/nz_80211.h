#ifndef NZ_80211_H
#define NZ_80211_H

#include "nz_types.h"

#define NZ_80211_HEADER_LENGTH 24u
#define NZ_80211_DEAUTH_FRAME_LENGTH 26u
#define NZ_80211_REASON_CLASS3 7u
#define NZ_80211_SEQUENCE_MAX 4095u

typedef struct {
    uint8_t version;
    uint8_t subtype;
    bool protected_frame;
    uint16_t duration;
    nz_mac_address_t destination_address;
    nz_mac_address_t source_address;
    nz_mac_address_t bssid;
    uint16_t sequence_number;
    uint8_t fragment_number;
    const uint8_t *body;
    size_t body_length;
} nz_80211_view_t;

nz_result_t nz_80211_parse_management_frame(const uint8_t *frame,
                                            size_t length,
                                            nz_80211_view_t *output);
bool nz_80211_view_is_deauth(const nz_80211_view_t *view);
nz_result_t nz_80211_deauth_reason(const nz_80211_view_t *view, uint16_t *reason_output);
const char *nz_80211_subtype_name(uint8_t subtype);

typedef struct {
    nz_mac_address_t bssid;
    nz_mac_address_t station;
    uint16_t sequence_number;
    uint16_t reason_code;
} nz_deauth_parameters_t;

nz_result_t nz_80211_build_deauth(const nz_deauth_parameters_t *parameters,
                                  uint8_t *output,
                                  size_t output_capacity,
                                  size_t *output_length);
nz_result_t nz_80211_build_deauth_frame(const nz_mac_address_t *destination_address,
                                        const nz_mac_address_t *source_address,
                                        const nz_mac_address_t *bssid,
                                        uint16_t sequence_number,
                                        uint16_t reason_code,
                                        uint8_t *output,
                                        size_t output_capacity,
                                        size_t *output_length);

#endif
