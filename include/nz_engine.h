#ifndef NZ_ENGINE_H
#define NZ_ENGINE_H

#include "nz_channel_hopper.h"
#include "nz_config.h"
#include "nz_lab.h"
#include "nz_radio.h"
#include "nz_receive_ring.h"
#include "nz_telemetry.h"
#include "nz_types.h"

typedef struct {
    bool initialized;
    bool radio_present;
    bool radio_receive_active;
    bool lab_build_enabled;
    bool active_transmit_build_enabled;
    bool raw_deauth_declared;
    bool frame_telemetry_enabled;
    const char *radio_name;

    nz_lab_state_t state;
    const nz_lab_profile_t *profiles;
    size_t profile_count;
    const nz_lab_profile_t *armed_profile;
    uint8_t current_channel;
    uint32_t session_remaining_milliseconds;
    uint32_t transmit_attempts;
    uint32_t transmit_remaining;

    size_t receive_ring_used_slots;
    size_t receive_ring_capacity;
    size_t receive_ring_static_bytes;
    uint32_t matched_frame_count;
    uint32_t filtered_frame_count;
    uint32_t malformed_frame_count;
    uint32_t stale_frame_count;
    uint32_t dropped_frame_count;
    uint32_t truncated_frame_count;
    uint32_t telemetry_skipped_count;
    uint32_t matched_frame_count_by_profile[NZ_LAB_MAX_PROFILES];

    uint32_t transmit_queued_count;
    uint32_t transmit_failed_count;
    uint32_t channel_switch_count;
    nz_result_t last_error;
} nz_engine_snapshot_t;

typedef struct {
    nz_lab_t lab;
    nz_receive_ring_t receive_ring;
    nz_channel_hopper_t hopper;
    nz_radio_t radio;
    nz_telemetry_t telemetry;
    uint32_t current_time_milliseconds;
    uint32_t session_epoch;
    uint32_t transmit_sequence_number;
    uint8_t current_channel;
    bool has_radio;
    bool has_telemetry;
    bool receive_active;
    bool frame_telemetry_enabled;
    bool initialized;
    nz_result_t last_error;
    uint32_t matched_frame_count_by_profile[NZ_LAB_MAX_PROFILES];
    uint32_t matched_frame_count;
    uint32_t filtered_frame_count;
    uint32_t malformed_frame_count;
    uint32_t stale_frame_count;
    uint32_t telemetry_skipped_count;
    uint32_t transmit_queued_count;
    uint32_t transmit_failed_count;
    uint32_t channel_switch_count;
} nz_engine_t;

nz_result_t nz_engine_init(nz_engine_t *engine,
                           const nz_radio_t *radio,
                           const nz_lab_profile_t *profiles,
                           size_t count,
                           const nz_telemetry_t *telemetry);

nz_result_t nz_engine_begin_survey(nz_engine_t *engine, uint32_t dwell_milliseconds);
nz_result_t nz_engine_arm(nz_engine_t *engine,
                          const char *profile_id,
                          const nz_mac_address_t *confirm_bssid);
nz_result_t nz_engine_disarm(nz_engine_t *engine);
nz_result_t nz_engine_deauth(nz_engine_t *engine,
                             const char *profile_id,
                             const nz_mac_address_t *station);

void nz_engine_tick(nz_engine_t *engine);
nz_result_t nz_engine_set_watch(nz_engine_t *engine, bool enabled);
void nz_engine_snapshot(const nz_engine_t *engine, nz_engine_snapshot_t *output);

#endif
