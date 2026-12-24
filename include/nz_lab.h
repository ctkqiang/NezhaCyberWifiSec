#ifndef NZ_LAB_H
#define NZ_LAB_H

#include "nz_80211.h"
#include "nz_config.h"
#include "nz_types.h"

#define NZ_LAB_ID_SIZE (NZ_LAB_ID_MAX + 1)

typedef struct {
    char id[NZ_LAB_ID_SIZE];
    nz_mac_t bssid;
    uint8_t channel;
    uint8_t station_count;
    nz_mac_t stations[NZ_LAB_MAX_STATIONS];
} nz_lab_profile_t;

typedef enum { NZ_LAB_LOCKED = 0, NZ_LAB_SURVEY, NZ_LAB_ARMED } nz_lab_state_t;

typedef struct {
    const nz_lab_profile_t *profiles;
    size_t profile_count;
    nz_lab_state_t state;
    size_t armed_index;
    uint32_t session_started_ms;
    uint32_t session_expires_ms;
    uint32_t tx_attempts;
    uint32_t last_tx_ms;
} nz_lab_t;

nz_result_t nz_lab_validate_profiles(const nz_lab_profile_t *profiles, size_t count);

nz_result_t nz_lab_init(nz_lab_t *lab, const nz_lab_profile_t *profiles, size_t count);

const nz_lab_profile_t *nz_lab_profile_find(const nz_lab_t *lab,
                                            const char *profile_id,
                                            size_t *out_index);
const nz_lab_profile_t *nz_lab_armed_profile(const nz_lab_t *lab);

nz_result_t nz_lab_begin_survey(nz_lab_t *lab, uint32_t now_ms);
nz_result_t nz_lab_arm(nz_lab_t *lab,
                       const char *profile_id,
                       const nz_mac_t *confirm_bssid,
                       uint32_t now_ms);
void nz_lab_disarm(nz_lab_t *lab);

bool nz_lab_tick(nz_lab_t *lab, uint32_t now_ms);

size_t nz_lab_collect_channels(const nz_lab_t *lab, uint8_t *out, size_t capacity);

nz_result_t nz_lab_authorize_deauth(nz_lab_t *lab,
                                    const uint8_t *frame,
                                    size_t len,
                                    uint32_t now_ms);

int nz_lab_match_profile(const nz_lab_t *lab, const nz_80211_view_t *view);

uint32_t nz_lab_remaining_ms(const nz_lab_t *lab, uint32_t now_ms);

#endif
