#ifndef NZ_RADIO_H
#define NZ_RADIO_H

#include "nz_config.h"
#include "nz_rx_ring.h"
#include "nz_types.h"

#define NZ_RADIO_CAP_PROMISCUOUS (1u << 0)
#define NZ_RADIO_CAP_RAW_DEAUTH_DECLARED (1u << 1)
#define NZ_RADIO_DEAUTH_FRAME_LEN 26u
#define NZ_RADIO_MAX_RAW_FRAME_LEN 1500u

typedef struct nz_radio_ops {
  const char *name;
  uint32_t capabilities;
  nz_result_t (*set_channel)(void *ctx, uint8_t channel);
  nz_result_t (*rx_start)(void *ctx, nz_rx_ring_t *ring, uint32_t session_epoch);
  nz_result_t (*rx_stop)(void *ctx);
  nz_result_t (*tx_deauth)(void *ctx, uint8_t channel, const uint8_t *frame,
                           size_t len);
  uint32_t (*now_ms)(void *ctx);
} nz_radio_ops_t;

typedef struct {
  const nz_radio_ops_t *ops;
  void *ctx;
} nz_radio_t;

#endif
