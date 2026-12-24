#include "nz_lab.h"

#include <string.h>

static bool nz_lab_clock_reached(uint32_t current_time_milliseconds,
                                 uint32_t deadline_time_milliseconds) {
    return (int32_t) (current_time_milliseconds - deadline_time_milliseconds) >= 0;
}

static void nz_lab_lock(nz_lab_t *lab) {
    lab->state = NZ_LAB_LOCKED;
    lab->armed_index = 0;
    lab->session_started_time_milliseconds = 0;
    lab->session_expires_time_milliseconds = 0;
    lab->transmit_attempts = 0;
    lab->last_transmit_time_milliseconds = 0;
}

static bool nz_lab_expire_if_due(nz_lab_t *lab, uint32_t current_time_milliseconds) {
    if (lab->state == NZ_LAB_LOCKED) {
        return false;
    }
    if (!nz_lab_clock_reached(current_time_milliseconds, lab->session_expires_time_milliseconds)) {
        return false;
    }
    nz_lab_lock(lab);
    return true;
}

static bool nz_lab_profile_id_character_valid(char character) {
    return (character >= 'a' && character <= 'z') || (character >= '0' && character <= '9') ||
           character == '_' || character == '-';
}

static bool nz_lab_profile_id_valid(const char *profile_id) {
    size_t length = 0;

    if (profile_id == NULL) {
        return false;
    }
    while (length < NZ_LAB_PROFILE_ID_SIZE && profile_id[length] != '\0') {
        if (!nz_lab_profile_id_character_valid(profile_id[length])) {
            return false;
        }
        ++length;
    }
    return length > 0 && length <= NZ_LAB_PROFILE_ID_MAX_LENGTH;
}

static bool nz_lab_station_allowed(const nz_lab_profile_t *profile,
                                   const nz_mac_address_t *station) {
    for (uint8_t station_index = 0; station_index < profile->station_count; ++station_index) {
        if (nz_mac_address_equal(&profile->stations[station_index], station)) {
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

    for (size_t profile_index = 0; profile_index < count; ++profile_index) {
        const nz_lab_profile_t *profile = &profiles[profile_index];

        if (!nz_lab_profile_id_valid(profile->profile_id)) {
            return NZ_ERR_INVALID_PROFILE;
        }
        if (profile->channel < NZ_LAB_CHANNEL_MIN || profile->channel > NZ_LAB_CHANNEL_MAX) {
            return NZ_ERR_INVALID_PROFILE;
        }
        if (!nz_mac_address_is_unicast(&profile->bssid)) {
            return NZ_ERR_INVALID_PROFILE;
        }
        if (profile->station_count == 0 || profile->station_count > NZ_LAB_MAX_STATIONS) {
            return NZ_ERR_INVALID_PROFILE;
        }

        for (size_t previous_profile_index = 0; previous_profile_index < profile_index;
             ++previous_profile_index) {
            if (strcmp(profile->profile_id, profiles[previous_profile_index].profile_id) == 0 ||
                nz_mac_address_equal(&profile->bssid, &profiles[previous_profile_index].bssid)) {
                return NZ_ERR_INVALID_PROFILE;
            }
        }

        for (uint8_t station_index = 0; station_index < profile->station_count; ++station_index) {
            const nz_mac_address_t *station = &profile->stations[station_index];

            if (!nz_mac_address_is_unicast(station) ||
                nz_mac_address_equal(station, &profile->bssid)) {
                return NZ_ERR_INVALID_PROFILE;
            }
            for (uint8_t previous_station_index = 0; previous_station_index < station_index;
                 ++previous_station_index) {
                if (nz_mac_address_equal(station, &profile->stations[previous_station_index])) {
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
                                            size_t *index_output) {
    if (lab == NULL || profile_id == NULL || lab->profiles == NULL) {
        return NULL;
    }
    for (size_t profile_index = 0; profile_index < lab->profile_count; ++profile_index) {
        if (strcmp(lab->profiles[profile_index].profile_id, profile_id) == 0) {
            if (index_output != NULL) {
                *index_output = profile_index;
            }
            return &lab->profiles[profile_index];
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

nz_result_t nz_lab_begin_survey(nz_lab_t *lab, uint32_t current_time_milliseconds) {
    if (lab == NULL) {
        return NZ_ERR_INVALID_ARG;
    }
    if (NEZHA_ENABLE_LAB == 0) {
        return NZ_ERR_UNSUPPORTED;
    }

    (void) nz_lab_expire_if_due(lab, current_time_milliseconds);
    if (lab->state != NZ_LAB_LOCKED) {
        return NZ_ERR_STATE;
    }
    if (lab->profile_count == 0) {
        return NZ_ERR_DENIED;
    }

    lab->state = NZ_LAB_SURVEY;
    lab->armed_index = 0;
    lab->session_started_time_milliseconds = current_time_milliseconds;
    lab->session_expires_time_milliseconds =
        current_time_milliseconds + (uint32_t) NZ_LAB_ARM_DURATION_MILLISECONDS;
    lab->transmit_attempts = 0;
    lab->last_transmit_time_milliseconds = 0;
    return NZ_OK;
}

nz_result_t nz_lab_arm(nz_lab_t *lab,
                       const char *profile_id,
                       const nz_mac_address_t *confirm_bssid,
                       uint32_t current_time_milliseconds) {
    const nz_lab_profile_t *profile;
    size_t index = 0;

    if (lab == NULL || profile_id == NULL || confirm_bssid == NULL) {
        return NZ_ERR_INVALID_ARG;
    }
    if (NEZHA_ENABLE_LAB == 0) {
        return NZ_ERR_UNSUPPORTED;
    }

    (void) nz_lab_expire_if_due(lab, current_time_milliseconds);
    if (lab->state != NZ_LAB_LOCKED) {
        return NZ_ERR_STATE;
    }
    profile = nz_lab_profile_find(lab, profile_id, &index);
    if (profile == NULL) {
        return NZ_ERR_NOT_FOUND;
    }
    if (!nz_mac_address_equal(&profile->bssid, confirm_bssid)) {
        return NZ_ERR_DENIED;
    }

    lab->state = NZ_LAB_ARMED;
    lab->armed_index = index;
    lab->session_started_time_milliseconds = current_time_milliseconds;
    lab->session_expires_time_milliseconds =
        current_time_milliseconds + (uint32_t) NZ_LAB_ARM_DURATION_MILLISECONDS;
    lab->transmit_attempts = 0;
    lab->last_transmit_time_milliseconds = 0;
    return NZ_OK;
}

void nz_lab_disarm(nz_lab_t *lab) {
    if (lab == NULL) {
        return;
    }
    nz_lab_lock(lab);
}

bool nz_lab_tick(nz_lab_t *lab, uint32_t current_time_milliseconds) {
    if (lab == NULL) {
        return false;
    }
    return nz_lab_expire_if_due(lab, current_time_milliseconds);
}

size_t nz_lab_collect_channels(const nz_lab_t *lab, uint8_t *output, size_t capacity) {
    size_t unique_channel_count = 0;

    if (lab == NULL || output == NULL || lab->profiles == NULL) {
        return 0;
    }
    for (size_t profile_index = 0;
         profile_index < lab->profile_count && unique_channel_count < capacity;
         ++profile_index) {
        const uint8_t channel = lab->profiles[profile_index].channel;
        bool duplicate = false;

        for (size_t existing_channel_index = 0; existing_channel_index < unique_channel_count;
             ++existing_channel_index) {
            if (output[existing_channel_index] == channel) {
                duplicate = true;
                break;
            }
        }
        if (!duplicate) {
            output[unique_channel_count++] = channel;
        }
    }
    return unique_channel_count;
}

int nz_lab_match_profile(const nz_lab_t *lab, const nz_80211_view_t *view) {
    if (lab == NULL || view == NULL || lab->profiles == NULL || lab->state == NZ_LAB_LOCKED ||
        lab->profile_count == 0) {
        return -1;
    }

    if (lab->state == NZ_LAB_ARMED) {
        if (lab->armed_index < lab->profile_count &&
            nz_mac_address_equal(&lab->profiles[lab->armed_index].bssid, &view->bssid)) {
            return (int) lab->armed_index;
        }
        return -1;
    }

    if (lab->state == NZ_LAB_SURVEY) {
        for (size_t profile_index = 0; profile_index < lab->profile_count; ++profile_index) {
            if (nz_mac_address_equal(&lab->profiles[profile_index].bssid, &view->bssid)) {
                return (int) profile_index;
            }
        }
    }
    return -1;
}

uint32_t nz_lab_remaining_milliseconds(const nz_lab_t *lab, uint32_t current_time_milliseconds) {
    if (lab == NULL || lab->state == NZ_LAB_LOCKED ||
        nz_lab_clock_reached(current_time_milliseconds, lab->session_expires_time_milliseconds)) {
        return 0;
    }
    return lab->session_expires_time_milliseconds - current_time_milliseconds;
}

nz_result_t nz_lab_authorize_deauth(nz_lab_t *lab,
                                    const uint8_t *frame,
                                    size_t length,
                                    uint32_t current_time_milliseconds) {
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
    if (nz_lab_expire_if_due(lab, current_time_milliseconds)) {
        return NZ_ERR_EXPIRED;
    }

    if (length != (size_t) NZ_80211_DEAUTH_FRAME_LENGTH || frame[0] != 0xC0u || frame[1] != 0x00u) {
        return NZ_ERR_INVALID_FRAME;
    }
    result = nz_80211_parse_management_frame(frame, length, &view);
    if (result != NZ_OK || !nz_80211_view_is_deauth(&view) || view.fragment_number != 0 ||
        view.body_length != 2u) {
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
    if (!nz_mac_address_equal(&view.source_address, &profile->bssid) ||
        !nz_mac_address_equal(&view.bssid, &profile->bssid)) {
        return NZ_ERR_DENIED;
    }
    if (!nz_lab_station_allowed(profile, &view.destination_address)) {
        return NZ_ERR_DENIED;
    }
    if (lab->transmit_attempts >= (uint32_t) NZ_TRANSMIT_SESSION_BUDGET) {
        return NZ_ERR_BUDGET;
    }
    if (lab->transmit_attempts > 0 &&
        (uint32_t) (current_time_milliseconds - lab->last_transmit_time_milliseconds) <
            (uint32_t) NZ_TRANSMIT_MINIMUM_INTERVAL_MILLISECONDS) {
        return NZ_ERR_RATE_LIMIT;
    }

    ++lab->transmit_attempts;
    lab->last_transmit_time_milliseconds = current_time_milliseconds;
    return NZ_OK;
}
