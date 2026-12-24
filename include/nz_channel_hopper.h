#ifndef NZ_CHANNEL_HOPPER_H
#define NZ_CHANNEL_HOPPER_H

#include "nz_config.h"
#include "nz_types.h"

typedef struct {
    uint8_t channels[NZ_LAB_MAX_CHANNELS];
    uint8_t count;
    uint8_t index;
    uint32_t dwell_ms;
    uint32_t next_due_ms;
    bool initialized;
} nz_channel_hopper_t;

nz_result_t nz_channel_hopper_init(nz_channel_hopper_t *hopper,
                                   const uint8_t *channels,
                                   size_t count,
                                   uint32_t dwell_ms,
                                   uint32_t now_ms);

bool nz_channel_hopper_poll(nz_channel_hopper_t *hopper, uint32_t now_ms, uint8_t *out_channel);
uint8_t nz_channel_hopper_current(const nz_channel_hopper_t *hopper);

#endif
