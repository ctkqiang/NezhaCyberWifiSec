#ifndef NZ_ENGINE_H
#define NZ_ENGINE_H

#include "nz_channel_hopper.h"
#include "nz_config.h"
#include "nz_lab.h"
#include "nz_radio.h"
#include "nz_rx_ring.h"
#include "nz_telemetry.h"
#include "nz_types.h"

typedef struct {
    bool initialized;
    bool radio_present;
    bool radio_rx_active;
    bool lab_build_enabled;
    bool active_tx_build_enabled;
    bool raw_deauth_declared;
    bool watch_frames;
    const char *radio_name;

    nz_lab_state_t state;
    const nz_lab_profile_t *profiles;
    size_t profile_count;
    const nz_lab_profile_t *armed_profile;
    uint8_t current_channel;
    uint32_t session_remaining_ms;
    uint32_t tx_attempts;
    uint32_t tx_remaining;

    size_t ring_used;
    size_t ring_capacity;
    size_t ring_static_bytes;
    uint32_t rx_matched;
    uint32_t rx_filtered;
    uint32_t rx_malformed;
    uint32_t rx_stale;
    uint32_t rx_dropped;
    uint32_t rx_truncated;
    uint32_t rx_telemetry_skipped;
    uint32_t rx_by_profile[NZ_LAB_MAX_PROFILES];

    uint32_t tx_queued;
    uint32_t tx_failed;
    uint32_t channel_switches;
    nz_result_t last_error;
} nz_engine_snapshot_t;

typedef struct {
    nz_lab_t lab;
    nz_rx_ring_t rx_ring;
    nz_channel_hopper_t hopper;
    nz_radio_t radio;
    nz_telemetry_t telemetry;
    uint32_t now_ms;
    uint32_t session_epoch;
    uint32_t tx_sequence;
    uint8_t current_channel;
    bool has_radio;
    bool has_telemetry;
    bool rx_active;
    bool watch_frames;
    bool initialized;
    nz_result_t last_error;
    uint32_t rx_by_profile[NZ_LAB_MAX_PROFILES];
    uint32_t rx_matched;
    uint32_t rx_filtered;
    uint32_t rx_malformed;
    uint32_t rx_stale;
    uint32_t telemetry_skipped;
    uint32_t tx_queued;
    uint32_t tx_failed;
    uint32_t channel_switches;
} nz_engine_t;

nz_result_t nz_engine_init(nz_engine_t *engine,
                           const nz_radio_t *radio,
                           const nz_lab_profile_t *profiles,
                           size_t count,
                           const nz_telemetry_t *telemetry);

nz_result_t nz_engine_begin_survey(nz_engine_t *engine, uint32_t dwell_ms);
nz_result_t nz_engine_arm(nz_engine_t *engine,
                          const char *profile_id,
                          const nz_mac_t *confirm_bssid);
nz_result_t nz_engine_disarm(nz_engine_t *engine);
nz_result_t nz_engine_deauth(nz_engine_t *engine, const char *profile_id, const nz_mac_t *station);

void nz_engine_tick(nz_engine_t *engine);
nz_result_t nz_engine_set_watch(nz_engine_t *engine, bool enabled);
void nz_engine_snapshot(const nz_engine_t *engine, nz_engine_snapshot_t *out);

#endif
