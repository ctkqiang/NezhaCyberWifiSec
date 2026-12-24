#ifndef NZ_TELEMETRY_H
#define NZ_TELEMETRY_H

#include "nz_80211.h"
#include "nz_config.h"
#include "nz_types.h"

typedef struct {
  void (*write)(void *user, const char *data, size_t len);
  void *user;
} nz_telemetry_t;

typedef struct {
  const char *profile_id;
  uint32_t timestamp_us;
  uint16_t wire_len;
  uint16_t captured_len;
  int8_t rssi;
  uint8_t channel;
  bool truncated;
  const nz_80211_view_t *view;
} nz_telemetry_frame_t;

void nz_telemetry_init(nz_telemetry_t *telemetry,
                       void (*write)(void *user, const char *data, size_t len),
                       void *user);
void nz_telemetry_emit_frame(const nz_telemetry_t *telemetry,
                             const nz_telemetry_frame_t *frame);
void nz_telemetry_emit_channel(const nz_telemetry_t *telemetry,
                               uint8_t channel);
void nz_telemetry_emit_session_end(const nz_telemetry_t *telemetry,
                                   const char *reason);

#endif
