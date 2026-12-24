#include "nz_lab.h"

#include <string.h>

static bool nz_lab_clock_reached(uint32_t now_ms, uint32_t deadline_ms) {
    return (int32_t) (now_ms - deadline_ms) >= 0;
}

static void nz_lab_lock(nz_lab_t *lab) {
    lab->state = NZ_LAB_LOCKED;
    lab->armed_index = 0;
    lab->session_started_ms = 0;
    lab->session_expires_ms = 0;
    lab->tx_attempts = 0;
    lab->last_tx_ms = 0;
}

static bool nz_lab_expire_if_due(nz_lab_t *lab, uint32_t now_ms) {
    if (lab->state == NZ_LAB_LOCKED) {
        return false;
    }
    if (!nz_lab_clock_reached(now_ms, lab->session_expires_ms)) {
        return false;
    }
    nz_lab_lock(lab);
    return true;
}

static bool nz_lab_id_char_ok(char value) {
    return (value >= 'a' && value <= 'z') || (value >= '0' && value <= '9') || value == '_' ||
           value == '-';
}

static bool nz_lab_id_valid(const char *id) {
    size_t length = 0;

    if (id == NULL) {
        return false;
    }
    while (length < NZ_LAB_ID_SIZE && id[length] != '\0') {
        if (!nz_lab_id_char_ok(id[length])) {
            return false;
        }
        ++length;
    }
    return length > 0 && length <= NZ_LAB_ID_MAX;
}

static bool nz_lab_station_allowed(const nz_lab_profile_t *profile, const nz_mac_t *station) {
    for (uint8_t i = 0; i < profile->station_count; ++i) {
        if (nz_mac_equal(&profile->stations[i], station)) {
            return true;
        }
    }
    return false;
}

nz_result_t nz_lab_validate_profiles(const nz_lab_profile_t *profiles, size_t count) {
    if (count > NZ_LAB_MAX_PROFILES) {
        return NZ_ERR_INVALID_PROFILE;
    }
    if (count > 0 && profiles == NULL) {
        return NZ_ERR_INVALID_PROFILE;
    }

    for (size_t i = 0; i < count; ++i) {
        const nz_lab_profile_t *profile = &profiles[i];

        if (!nz_lab_id_valid(profile->id)) {
            return NZ_ERR_INVALID_PROFILE;
        }
        if (profile->channel < NZ_LAB_CHANNEL_MIN || profile->channel > NZ_LAB_CHANNEL_MAX) {
            return NZ_ERR_INVALID_PROFILE;
        }
        if (!nz_mac_is_unicast(&profile->bssid)) {
            return NZ_ERR_INVALID_PROFILE;
        }
        if (profile->station_count == 0 || profile->station_count > NZ_LAB_MAX_STATIONS) {
            return NZ_ERR_INVALID_PROFILE;
        }

        for (size_t previous = 0; previous < i; ++previous) {
            if (strcmp(profile->id, profiles[previous].id) == 0 ||
                nz_mac_equal(&profile->bssid, &profiles[previous].bssid)) {
                return NZ_ERR_INVALID_PROFILE;
            }
        }

        for (uint8_t station_index = 0; station_index < profile->station_count; ++station_index) {
            const nz_mac_t *station = &profile->stations[station_index];

            if (!nz_mac_is_unicast(station) || nz_mac_equal(station, &profile->bssid)) {
                return NZ_ERR_INVALID_PROFILE;
            }
            for (uint8_t previous = 0; previous < station_index; ++previous) {
                if (nz_mac_equal(station, &profile->stations[previous])) {
                    return NZ_ERR_INVALID_PROFILE;
                }
            }
        }
    }

    return NZ_OK;
}

nz_result_t nz_lab_init(nz_lab_t *lab, const nz_lab_profile_t *profiles, size_t count) {
    nz_result_t validation;

    if (lab == NULL) {
        return NZ_ERR_INVALID_ARG;
    }
    memset(lab, 0, sizeof(*lab));
    lab->state = NZ_LAB_LOCKED;

    validation = nz_lab_validate_profiles(profiles, count);
    if (validation != NZ_OK) {
        return validation;
    }

    lab->profiles = (count == 0) ? NULL : profiles;
    lab->profile_count = count;
    return NZ_OK;
}

const nz_lab_profile_t *nz_lab_profile_find(const nz_lab_t *lab,
                                            const char *profile_id,
                                            size_t *out_index) {
    if (lab == NULL || profile_id == NULL || lab->profiles == NULL) {
        return NULL;
    }
    for (size_t i = 0; i < lab->profile_count; ++i) {
        if (strcmp(lab->profiles[i].id, profile_id) == 0) {
            if (out_index != NULL) {
                *out_index = i;
            }
            return &lab->profiles[i];
        }
    }
    return NULL;
}

const nz_lab_profile_t *nz_lab_armed_profile(const nz_lab_t *lab) {
    if (lab == NULL || lab->state != NZ_LAB_ARMED || lab->profiles == NULL ||
        lab->armed_index >= lab->profile_count) {
        return NULL;
    }
    return &lab->profiles[lab->armed_index];
}

nz_result_t nz_lab_begin_survey(nz_lab_t *lab, uint32_t now_ms) {
    if (lab == NULL) {
        return NZ_ERR_INVALID_ARG;
    }
    if (NEZHA_ENABLE_LAB == 0) {
        return NZ_ERR_UNSUPPORTED;
    }

    (void) nz_lab_expire_if_due(lab, now_ms);
    if (lab->state != NZ_LAB_LOCKED) {
        return NZ_ERR_STATE;
    }
    if (lab->profile_count == 0) {
        return NZ_ERR_DENIED;
    }

    lab->state = NZ_LAB_SURVEY;
    lab->armed_index = 0;
    lab->session_started_ms = now_ms;
    lab->session_expires_ms = now_ms + (uint32_t) NZ_LAB_ARM_TTL_MS;
    lab->tx_attempts = 0;
    lab->last_tx_ms = 0;
    return NZ_OK;
}

nz_result_t nz_lab_arm(nz_lab_t *lab,
                       const char *profile_id,
                       const nz_mac_t *confirm_bssid,
                       uint32_t now_ms) {
    const nz_lab_profile_t *profile;
    size_t index = 0;

    if (lab == NULL || profile_id == NULL || confirm_bssid == NULL) {
        return NZ_ERR_INVALID_ARG;
    }
    if (NEZHA_ENABLE_LAB == 0) {
        return NZ_ERR_UNSUPPORTED;
    }

    (void) nz_lab_expire_if_due(lab, now_ms);
    if (lab->state != NZ_LAB_LOCKED) {
        return NZ_ERR_STATE;
    }
    profile = nz_lab_profile_find(lab, profile_id, &index);
    if (profile == NULL) {
        return NZ_ERR_NOT_FOUND;
    }
    if (!nz_mac_equal(&profile->bssid, confirm_bssid)) {
        return NZ_ERR_DENIED;
    }

    lab->state = NZ_LAB_ARMED;
    lab->armed_index = index;
    lab->session_started_ms = now_ms;
    lab->session_expires_ms = now_ms + (uint32_t) NZ_LAB_ARM_TTL_MS;
    lab->tx_attempts = 0;
    lab->last_tx_ms = 0;
    return NZ_OK;
}

void nz_lab_disarm(nz_lab_t *lab) {
    if (lab == NULL) {
        return;
    }
    nz_lab_lock(lab);
}

bool nz_lab_tick(nz_lab_t *lab, uint32_t now_ms) {
    if (lab == NULL) {
        return false;
    }
    return nz_lab_expire_if_due(lab, now_ms);
}

size_t nz_lab_collect_channels(const nz_lab_t *lab, uint8_t *out, size_t capacity) {
    size_t count = 0;

    if (lab == NULL || out == NULL || lab->profiles == NULL) {
        return 0;
    }
    for (size_t i = 0; i < lab->profile_count && count < capacity; ++i) {
        const uint8_t channel = lab->profiles[i].channel;
        bool duplicate = false;

        for (size_t existing = 0; existing < count; ++existing) {
            if (out[existing] == channel) {
                duplicate = true;
                break;
            }
        }
        if (!duplicate) {
            out[count++] = channel;
        }
    }
    return count;
}

int nz_lab_match_profile(const nz_lab_t *lab, const nz_80211_view_t *view) {
    if (lab == NULL || view == NULL || lab->profiles == NULL || lab->state == NZ_LAB_LOCKED ||
        lab->profile_count == 0) {
        return -1;
    }

    if (lab->state == NZ_LAB_ARMED) {
        if (lab->armed_index < lab->profile_count &&
            nz_mac_equal(&lab->profiles[lab->armed_index].bssid, &view->addr3)) {
            return (int) lab->armed_index;
        }
        return -1;
    }

    if (lab->state == NZ_LAB_SURVEY) {
        for (size_t i = 0; i < lab->profile_count; ++i) {
            if (nz_mac_equal(&lab->profiles[i].bssid, &view->addr3)) {
                return (int) i;
            }
        }
    }
    return -1;
}

uint32_t nz_lab_remaining_ms(const nz_lab_t *lab, uint32_t now_ms) {
    if (lab == NULL || lab->state == NZ_LAB_LOCKED ||
        nz_lab_clock_reached(now_ms, lab->session_expires_ms)) {
        return 0;
    }
    return lab->session_expires_ms - now_ms;
}

nz_result_t nz_lab_authorize_deauth(nz_lab_t *lab,
                                    const uint8_t *frame,
                                    size_t len,
                                    uint32_t now_ms) {
    const nz_lab_profile_t *profile;
    nz_80211_view_t view;
    uint16_t reason = 0;
    nz_result_t result;

    if (lab == NULL || frame == NULL) {
        return NZ_ERR_INVALID_ARG;
    }
    if (NEZHA_ENABLE_LAB == 0 || NEZHA_ENABLE_ACTIVE_TX == 0) {
        return NZ_ERR_UNSUPPORTED;
    }
    if (lab->state != NZ_LAB_ARMED) {
        return NZ_ERR_STATE;
    }
    if (nz_lab_expire_if_due(lab, now_ms)) {
        return NZ_ERR_EXPIRED;
    }

    if (len != (size_t) NZ_80211_DEAUTH_FRAME_LEN || frame[0] != 0xC0u || frame[1] != 0x00u) {
        return NZ_ERR_INVALID_FRAME;
    }
    result = nz_80211_parse_mgmt(frame, len, &view);
    if (result != NZ_OK || !nz_80211_view_is_deauth(&view) || view.fragment_number != 0 ||
        view.body_len != 2u) {
        return NZ_ERR_INVALID_FRAME;
    }
    result = nz_80211_deauth_reason(&view, &reason);
    if (result != NZ_OK || reason != NZ_80211_REASON_CLASS3) {
        return NZ_ERR_INVALID_FRAME;
    }

    profile = nz_lab_armed_profile(lab);
    if (profile == NULL) {
        return NZ_ERR_STATE;
    }
    if (!nz_mac_equal(&view.addr2, &profile->bssid) ||
        !nz_mac_equal(&view.addr3, &profile->bssid)) {
        return NZ_ERR_DENIED;
    }
    if (!nz_lab_station_allowed(profile, &view.addr1)) {
        return NZ_ERR_DENIED;
    }
    if (lab->tx_attempts >= (uint32_t) NZ_TX_SESSION_BUDGET) {
        return NZ_ERR_BUDGET;
    }
    if (lab->tx_attempts > 0 &&
        (uint32_t) (now_ms - lab->last_tx_ms) < (uint32_t) NZ_TX_MIN_INTERVAL_MS) {
        return NZ_ERR_RATE_LIMIT;
    }

    ++lab->tx_attempts;
    lab->last_tx_ms = now_ms;
    return NZ_OK;
}
