#ifndef NZ_RADIO_H
#define NZ_RADIO_H

#include "nz_config.h"
#include "nz_receive_ring.h"
#include "nz_types.h"

#define NZ_RADIO_CAP_PROMISCUOUS (1u << 0)
#define NZ_RADIO_CAP_RAW_DEAUTH_DECLARED (1u << 1)
#define NZ_RADIO_DEAUTH_FRAME_LENGTH 26u
#define NZ_RADIO_MAXIMUM_RAW_FRAME_LENGTH 1500u

typedef struct nz_radio_operations {
    const char *name;
    uint32_t capabilities;
    nz_result_t (*set_channel)(void *context, uint8_t channel);
    nz_result_t (*start_receive)(void *context,
                                 nz_receive_ring_t *receive_ring,
                                 uint32_t session_epoch);
    nz_result_t (*stop_receive)(void *context);
    nz_result_t (*transmit_deauth)(void *context,
                                   uint8_t channel,
                                   const uint8_t *frame,
                                   size_t length);
    uint32_t (*current_time_milliseconds)(void *context);
} nz_radio_operations_t;

typedef struct {
    const nz_radio_operations_t *operations;
    void *context;
} nz_radio_t;

#endif
