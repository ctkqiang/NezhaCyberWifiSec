#include "nz_channel_hopper.h"

#include <string.h>

static bool nz_hopper_due(uint32_t now_ms, uint32_t due_ms) {
    return (int32_t) (now_ms - due_ms) >= 0;
}

nz_result_t nz_channel_hopper_init(nz_channel_hopper_t *hopper,
                                   const uint8_t *channels,
                                   size_t count,
                                   uint32_t dwell_ms,
                                   uint32_t now_ms) {
    uint8_t sorted[NZ_LAB_MAX_CHANNELS];
    nz_result_t result = NZ_OK;
    size_t unique = 0u;

    if (hopper == NULL) {
        return NZ_ERR_INVALID_ARG;
    }

    if (channels == NULL || count == 0u || count > NZ_LAB_MAX_CHANNELS) {
        result = NZ_ERR_INVALID_ARG;
    } else if (dwell_ms < (uint32_t) NZ_HOPPER_DWELL_MIN_MS ||
               dwell_ms > (uint32_t) NZ_HOPPER_DWELL_MAX_MS) {
        result = NZ_ERR_INVALID_ARG;
    } else {
        for (size_t i = 0u; i < count; ++i) {
            const uint8_t channel = channels[i];
            if (channel < 1u || channel > 14u || channel < (uint8_t) NZ_LAB_CHANNEL_MIN ||
                channel > (uint8_t) NZ_LAB_CHANNEL_MAX) {
                result = NZ_ERR_INVALID_ARG;
                break;
            }
            sorted[i] = channel;
        }
    }

    if (result == NZ_OK) {
        for (size_t i = 1u; i < count; ++i) {
            const uint8_t key = sorted[i];
            size_t j = i;
            while (j > 0u && sorted[j - 1u] > key) {
                sorted[j] = sorted[j - 1u];
                --j;
            }
            sorted[j] = key;
        }

        for (size_t i = 0u; i < count; ++i) {
            if (unique == 0u || sorted[i] != sorted[unique - 1u]) {
                sorted[unique] = sorted[i];
                ++unique;
            }
        }
    }

    memset(hopper, 0, sizeof(*hopper));
    if (result != NZ_OK) {
        return result;
    }

    memcpy(hopper->channels, sorted, unique);
    hopper->count = (uint8_t) unique;
    hopper->index = 0u;
    hopper->dwell_ms = dwell_ms;
    hopper->next_due_ms = now_ms + dwell_ms;
    hopper->initialized = true;
    return NZ_OK;
}

bool nz_channel_hopper_poll(nz_channel_hopper_t *hopper, uint32_t now_ms, uint8_t *out_channel) {
    if (hopper == NULL || !hopper->initialized || hopper->count == 0u ||
        hopper->count > NZ_LAB_MAX_CHANNELS || hopper->index >= hopper->count) {
        if (out_channel != NULL) {
            *out_channel = 0u;
        }
        return false;
    }

    if (!nz_hopper_due(now_ms, hopper->next_due_ms)) {
        if (out_channel != NULL) {
            *out_channel = hopper->channels[hopper->index];
        }
        return false;
    }

    hopper->index = (uint8_t) ((hopper->index + 1u) % hopper->count);
    hopper->next_due_ms = now_ms + hopper->dwell_ms;
    if (out_channel != NULL) {
        *out_channel = hopper->channels[hopper->index];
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
