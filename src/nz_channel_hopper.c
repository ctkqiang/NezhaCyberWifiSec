#include "nz_channel_hopper.h"

#include <string.h>

static bool nz_hopper_due(uint32_t current_time_milliseconds, uint32_t due_time_milliseconds) {
    return (int32_t) (current_time_milliseconds - due_time_milliseconds) >= 0;
}

nz_result_t nz_channel_hopper_init(nz_channel_hopper_t *hopper,
                                   const uint8_t *channels,
                                   size_t count,
                                   uint32_t dwell_milliseconds,
                                   uint32_t current_time_milliseconds) {
    uint8_t sorted[NZ_LAB_MAX_CHANNELS];
    nz_result_t result = NZ_OK;
    size_t unique_channel_count = 0u;

    if (hopper == NULL) {
        return NZ_ERR_INVALID_ARG;
    }

    if (channels == NULL || count == 0u || count > NZ_LAB_MAX_CHANNELS) {
        result = NZ_ERR_INVALID_ARG;
    } else if (dwell_milliseconds < (uint32_t) NZ_HOPPER_MINIMUM_DWELL_MILLISECONDS ||
               dwell_milliseconds > (uint32_t) NZ_HOPPER_MAXIMUM_DWELL_MILLISECONDS) {
        result = NZ_ERR_INVALID_ARG;
    } else {
        for (size_t channel_index = 0u; channel_index < count; ++channel_index) {
            const uint8_t channel = channels[channel_index];

            if (channel < 1u || channel > 14u || channel < (uint8_t) NZ_LAB_CHANNEL_MIN ||
                channel > (uint8_t) NZ_LAB_CHANNEL_MAX) {
                result = NZ_ERR_INVALID_ARG;
                break;
            }
            sorted[channel_index] = channel;
        }
    }

    if (result == NZ_OK) {
        for (size_t source_index = 1u; source_index < count; ++source_index) {
            const uint8_t insertion_channel = sorted[source_index];
            size_t target_index = source_index;

            while (target_index > 0u && sorted[target_index - 1u] > insertion_channel) {
                sorted[target_index] = sorted[target_index - 1u];
                --target_index;
            }
            sorted[target_index] = insertion_channel;
        }

        for (size_t channel_index = 0u; channel_index < count; ++channel_index) {
            if (unique_channel_count == 0u ||
                sorted[channel_index] != sorted[unique_channel_count - 1u]) {
                sorted[unique_channel_count] = sorted[channel_index];
                ++unique_channel_count;
            }
        }
    }

    memset(hopper, 0, sizeof(*hopper));
    if (result != NZ_OK) {
        return result;
    }

    memcpy(hopper->channels, sorted, unique_channel_count);
    hopper->count = (uint8_t) unique_channel_count;
    hopper->index = 0u;
    hopper->dwell_milliseconds = dwell_milliseconds;
    hopper->next_due_time_milliseconds = current_time_milliseconds + dwell_milliseconds;
    hopper->initialized = true;

    return NZ_OK;
}

bool nz_channel_hopper_poll(nz_channel_hopper_t *hopper,
                            uint32_t current_time_milliseconds,
                            uint8_t *channel_output) {
    if (hopper == NULL || !hopper->initialized || hopper->count == 0u ||
        hopper->count > NZ_LAB_MAX_CHANNELS || hopper->index >= hopper->count) {
        if (channel_output != NULL) {
            *channel_output = 0u;
        }
        return false;
    }

    if (!nz_hopper_due(current_time_milliseconds, hopper->next_due_time_milliseconds)) {
        if (channel_output != NULL) {
            *channel_output = hopper->channels[hopper->index];
        }
        return false;
    }

    hopper->index = (uint8_t) ((hopper->index + 1u) % hopper->count);
    hopper->next_due_time_milliseconds = current_time_milliseconds + hopper->dwell_milliseconds;

    if (channel_output != NULL) {
        *channel_output = hopper->channels[hopper->index];
    }
    return true;
}

uint8_t nz_channel_hopper_current(const nz_channel_hopper_t *hopper) {
    if (hopper == NULL || !hopper->initialized || hopper->count == 0u ||
        hopper->count > NZ_LAB_MAX_CHANNELS || hopper->index >= hopper->count) {
        return 0u;
    }
    return hopper->channels[hopper->index];
}
