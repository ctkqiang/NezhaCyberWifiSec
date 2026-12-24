#ifndef NZ_80211_H
#define NZ_80211_H

#include "nz_types.h"

#define NZ_80211_HEADER_LEN 24u
#define NZ_80211_DEAUTH_FRAME_LEN 26u
#define NZ_80211_REASON_CLASS3 7u
#define NZ_80211_SEQUENCE_MAX 4095u

typedef struct {
  uint8_t version;
  uint8_t subtype;
  bool protected_frame;
  uint16_t duration;
  nz_mac_t addr1;
  nz_mac_t addr2;
  nz_mac_t addr3;
  uint16_t sequence_number;
  uint8_t fragment_number;
  const uint8_t *body;
  size_t body_len;
} nz_80211_view_t;

nz_result_t nz_80211_parse_mgmt(const uint8_t *frame, size_t len,
                                nz_80211_view_t *out);
bool nz_80211_view_is_deauth(const nz_80211_view_t *view);
nz_result_t nz_80211_deauth_reason(const nz_80211_view_t *view,
                                   uint16_t *out_reason);
const char *nz_80211_subtype_name(uint8_t subtype);

typedef struct {
  nz_mac_t bssid;
  nz_mac_t station;
  uint16_t sequence_number;
  uint16_t reason_code;
} nz_deauth_params_t;

nz_result_t nz_80211_build_deauth(const nz_deauth_params_t *params,
                                  uint8_t *out, size_t out_capacity,
                                  size_t *out_len);

#endif
