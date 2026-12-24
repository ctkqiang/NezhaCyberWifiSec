#include "nz_engine.h"

#include "nz_80211.h"

#include <string.h>

static uint32_t nz_engine_sample_now(nz_engine_t *engine) {
    if (engine->has_radio && engine->radio.ops != NULL && engine->radio.ops->now_ms != NULL) {
        engine->now_ms = engine->radio.ops->now_ms(engine->radio.ctx);
    }
    return engine->now_ms;
}

static nz_result_t nz_engine_stop_rx(nz_engine_t *engine) {
    nz_result_t result;

    if (!engine->has_radio || !engine->rx_active) {
        engine->current_channel = 0;
        return NZ_OK;
    }
    result = engine->radio.ops->rx_stop(engine->radio.ctx);
    if (result == NZ_OK) {
        engine->rx_active = false;
        engine->current_channel = 0;
    } else {
        engine->last_error = result;
    }
    return result;
}

static nz_result_t nz_engine_apply_channel(nz_engine_t *engine, uint8_t channel) {
    nz_result_t result;

    if (!engine->has_radio) {
        return NZ_ERR_UNSUPPORTED;
    }
    if (channel < NZ_LAB_CHANNEL_MIN || channel > NZ_LAB_CHANNEL_MAX) {
        return NZ_ERR_INVALID_ARG;
    }
    result = engine->radio.ops->set_channel(engine->radio.ctx, channel);
    if (result != NZ_OK) {
        engine->last_error = result;
        return result;
    }
    engine->current_channel = channel;
    ++engine->channel_switches;
    if (engine->has_telemetry) {
        nz_telemetry_emit_channel(&engine->telemetry, channel);
    }
    return NZ_OK;
}

static nz_result_t nz_engine_start_rx(nz_engine_t *engine) {
    nz_result_t result;

    if (!engine->has_radio) {
        return NZ_ERR_UNSUPPORTED;
    }
    ++engine->session_epoch;
    if (engine->session_epoch == 0) {
        engine->session_epoch = 1;
    }
    engine->rx_active = true;
    result =
        engine->radio.ops->rx_start(engine->radio.ctx, &engine->rx_ring, engine->session_epoch);
    if (result != NZ_OK) {
        engine->last_error = result;
        (void) nz_engine_stop_rx(engine);
    }
    return result;
}

static void nz_engine_end_session(nz_engine_t *engine, const char *reason) {
    nz_lab_disarm(&engine->lab);
    (void) nz_engine_stop_rx(engine);
    if (engine->has_telemetry) {
        nz_telemetry_emit_session_end(&engine->telemetry, reason);
    }
}

static void nz_engine_drain_rx(nz_engine_t *engine) {
    size_t handled = 0;
    uint32_t telemetry_emitted = 0;

    while (handled < NZ_RX_DRAIN_LIMIT) {
        const nz_rx_slot_t *slot = nz_rx_ring_peek(&engine->rx_ring);
        nz_80211_view_t view;
        nz_result_t result;
        int profile_index;

        if (slot == NULL) {
            break;
        }
        if (slot->meta.session_epoch != engine->session_epoch ||
            engine->lab.state == NZ_LAB_LOCKED) {
            ++engine->rx_stale;
            nz_rx_ring_pop(&engine->rx_ring);
            ++handled;
            continue;
        }
        result = nz_80211_parse_mgmt(slot->data, slot->meta.captured_len, &view);
        if (result != NZ_OK) {
            ++engine->rx_malformed;
            nz_rx_ring_pop(&engine->rx_ring);
            ++handled;
            continue;
        }
        if (slot->meta.channel != engine->current_channel) {
            ++engine->rx_filtered;
            nz_rx_ring_pop(&engine->rx_ring);
            ++handled;
            continue;
        }
        profile_index = nz_lab_match_profile(&engine->lab, &view);
        if (profile_index < 0 ||
            slot->meta.channel != engine->lab.profiles[profile_index].channel) {
            ++engine->rx_filtered;
            nz_rx_ring_pop(&engine->rx_ring);
            ++handled;
            continue;
        }

        ++engine->rx_matched;
        if (profile_index < (int) NZ_LAB_MAX_PROFILES) {
            ++engine->rx_by_profile[profile_index];
        }
        if (engine->watch_frames && engine->has_telemetry) {
            if (telemetry_emitted < (uint32_t) NZ_TELEMETRY_MAX_PER_TICK) {
                nz_telemetry_frame_t event;
                event.profile_id = engine->lab.profiles[profile_index].id;
                event.timestamp_us = slot->meta.timestamp_us;
                event.wire_len = slot->meta.wire_len;
                event.captured_len = slot->meta.captured_len;
                event.rssi = slot->meta.rssi;
                event.channel = slot->meta.channel;
                event.truncated = slot->meta.truncated != 0;
                event.view = &view;
                nz_telemetry_emit_frame(&engine->telemetry, &event);
                ++telemetry_emitted;
            } else {
                ++engine->telemetry_skipped;
            }
        }
        nz_rx_ring_pop(&engine->rx_ring);
        ++handled;
    }
}

nz_result_t nz_engine_init(nz_engine_t *engine,
                           const nz_radio_t *radio,
                           const nz_lab_profile_t *profiles,
                           size_t count,
                           const nz_telemetry_t *telemetry) {
    nz_result_t result;

    if (engine == NULL) {
        return NZ_ERR_INVALID_ARG;
    }
    memset(engine, 0, sizeof(*engine));

    if (radio != NULL) {
        const nz_radio_ops_t *ops = radio->ops;
        if (ops == NULL || ops->set_channel == NULL || ops->rx_start == NULL ||
            ops->rx_stop == NULL || ops->tx_deauth == NULL || ops->now_ms == NULL) {
            return NZ_ERR_INVALID_ARG;
        }
        engine->radio = *radio;
        engine->has_radio = true;
    }
    result = nz_lab_init(&engine->lab, profiles, count);
    if (result != NZ_OK) {
        memset(engine, 0, sizeof(*engine));
        return result;
    }
    if (telemetry != NULL && telemetry->write != NULL) {
        engine->telemetry = *telemetry;
        engine->has_telemetry = true;
    }
    nz_rx_ring_init(&engine->rx_ring);
    engine->watch_frames = true;
    engine->now_ms = engine->has_radio ? engine->radio.ops->now_ms(engine->radio.ctx) : 0;
    engine->initialized = true;
    return NZ_OK;
}

nz_result_t nz_engine_begin_survey(nz_engine_t *engine, uint32_t dwell_ms) {
    uint8_t channels[NZ_LAB_MAX_CHANNELS];
    size_t channel_count;
    uint32_t now_ms;
    nz_result_t result;

    if (engine == NULL) {
        return NZ_ERR_INVALID_ARG;
    }
    if (!engine->initialized) {
        return NZ_ERR_STATE;
    }
    if (NEZHA_ENABLE_LAB == 0 || !engine->has_radio) {
        return NZ_ERR_UNSUPPORTED;
    }
    if ((engine->radio.ops->capabilities & NZ_RADIO_CAP_PROMISCUOUS) == 0) {
        return NZ_ERR_BACKEND;
    }
    now_ms = nz_engine_sample_now(engine);
    if (engine->lab.state != NZ_LAB_LOCKED) {
        return NZ_ERR_STATE;
    }
    channel_count = nz_lab_collect_channels(&engine->lab, channels, NZ_LAB_MAX_CHANNELS);
    if (channel_count == 0) {
        return NZ_ERR_DENIED;
    }
    result = nz_channel_hopper_init(&engine->hopper, channels, channel_count, dwell_ms, now_ms);
    if (result != NZ_OK) {
        return result;
    }
    result = nz_lab_begin_survey(&engine->lab, now_ms);
    if (result != NZ_OK) {
        return result;
    }

    engine->tx_sequence = 0;
    result = nz_engine_apply_channel(engine, nz_channel_hopper_current(&engine->hopper));
    if (result == NZ_OK) {
        result = nz_engine_start_rx(engine);
    }
    if (result != NZ_OK) {
        nz_engine_end_session(engine, "start-error");
        return result;
    }
    engine->last_error = NZ_OK;
    return NZ_OK;
}

nz_result_t nz_engine_arm(nz_engine_t *engine,
                          const char *profile_id,
                          const nz_mac_t *confirm_bssid) {
    const nz_lab_profile_t *profile;
    uint32_t now_ms;
    nz_result_t result;

    if (engine == NULL || profile_id == NULL || confirm_bssid == NULL) {
        return NZ_ERR_INVALID_ARG;
    }
    if (!engine->initialized) {
        return NZ_ERR_STATE;
    }
    if (NEZHA_ENABLE_LAB == 0 || !engine->has_radio) {
        return NZ_ERR_UNSUPPORTED;
    }
    if ((engine->radio.ops->capabilities & NZ_RADIO_CAP_PROMISCUOUS) == 0) {
        return NZ_ERR_BACKEND;
    }
    now_ms = nz_engine_sample_now(engine);
    if (engine->lab.state != NZ_LAB_LOCKED) {
        return NZ_ERR_STATE;
    }
    result = nz_lab_arm(&engine->lab, profile_id, confirm_bssid, now_ms);
    if (result != NZ_OK) {
        return result;
    }
    profile = nz_lab_armed_profile(&engine->lab);
    if (profile == NULL) {
        nz_lab_disarm(&engine->lab);
        return NZ_ERR_STATE;
    }

    engine->tx_sequence = 0;
    result = nz_engine_apply_channel(engine, profile->channel);
    if (result == NZ_OK) {
        result = nz_engine_start_rx(engine);
    }
    if (result != NZ_OK) {
        nz_engine_end_session(engine, "start-error");
        return result;
    }
    engine->last_error = NZ_OK;
    return NZ_OK;
}

nz_result_t nz_engine_disarm(nz_engine_t *engine) {
    nz_lab_state_t previous_state;
    nz_result_t result;

    if (engine == NULL) {
        return NZ_ERR_INVALID_ARG;
    }
    if (!engine->initialized) {
        return NZ_ERR_STATE;
    }

    previous_state = engine->lab.state;
    nz_lab_disarm(&engine->lab);
    result = nz_engine_stop_rx(engine);
    engine->tx_sequence = 0;
    if (previous_state != NZ_LAB_LOCKED && engine->has_telemetry) {
        nz_telemetry_emit_session_end(&engine->telemetry, "disarmed");
    }
    if (result != NZ_OK) {
        engine->last_error = result;
        return result;
    }
    engine->last_error = NZ_OK;
    return NZ_OK;
}

nz_result_t nz_engine_deauth(nz_engine_t *engine, const char *profile_id, const nz_mac_t *station) {
    const nz_lab_profile_t *profile;
    nz_deauth_params_t params;
    uint8_t frame[NZ_80211_DEAUTH_FRAME_LEN];
    size_t frame_len = 0;
    uint32_t now_ms;
    nz_result_t result;

    if (engine == NULL || profile_id == NULL || station == NULL) {
        return NZ_ERR_INVALID_ARG;
    }
    if (!engine->initialized) {
        return NZ_ERR_STATE;
    }
    if (NEZHA_ENABLE_LAB == 0 || NEZHA_ENABLE_ACTIVE_TX == 0) {
        return NZ_ERR_UNSUPPORTED;
    }
    if (engine->lab.state != NZ_LAB_ARMED) {
        return NZ_ERR_STATE;
    }
    profile = nz_lab_armed_profile(&engine->lab);
    if (profile == NULL) {
        return NZ_ERR_STATE;
    }
    if (strcmp(profile->id, profile_id) != 0) {
        return NZ_ERR_DENIED;
    }
    if (!engine->has_radio ||
        (engine->radio.ops->capabilities & NZ_RADIO_CAP_RAW_DEAUTH_DECLARED) == 0) {
        return NZ_ERR_BACKEND;
    }
    if (!engine->rx_active || engine->current_channel != profile->channel) {
        return NZ_ERR_STATE;
    }

    memset(&params, 0, sizeof(params));
    params.bssid = profile->bssid;
    params.station = *station;
    params.sequence_number = (uint16_t) engine->tx_sequence;
    params.reason_code = (uint16_t) NZ_80211_REASON_CLASS3;
    result = nz_80211_build_deauth(&params, frame, sizeof(frame), &frame_len);
    if (result != NZ_OK) {
        return result;
    }

    now_ms = nz_engine_sample_now(engine);
    result = nz_lab_authorize_deauth(&engine->lab, frame, frame_len, now_ms);
    if (result != NZ_OK) {
        return result;
    }
    engine->tx_sequence = (engine->tx_sequence + 1u) % (NZ_80211_SEQUENCE_MAX + 1u);

    result = engine->radio.ops->tx_deauth(engine->radio.ctx, profile->channel, frame, frame_len);
    if (result == NZ_OK) {
        ++engine->tx_queued;
    } else {
        ++engine->tx_failed;
        engine->last_error = result;
    }
    return result;
}

void nz_engine_tick(nz_engine_t *engine) {
    uint32_t now_ms;
    bool expired;

    if (engine == NULL || !engine->initialized) {
        return;
    }
    now_ms = nz_engine_sample_now(engine);
    expired = nz_lab_tick(&engine->lab, now_ms);
    if (expired) {
        (void) nz_engine_stop_rx(engine);
        if (engine->has_telemetry) {
            nz_telemetry_emit_session_end(&engine->telemetry, "timeout");
        }
    }

    nz_engine_drain_rx(engine);

    if (!engine->has_radio) {
        return;
    }
    if (engine->lab.state == NZ_LAB_LOCKED) {
        if (engine->rx_active) {
            (void) nz_engine_stop_rx(engine);
        }
        return;
    }
    if (engine->lab.state == NZ_LAB_SURVEY) {
        uint8_t next_channel = 0;
        if (nz_channel_hopper_poll(&engine->hopper, now_ms, &next_channel) &&
            next_channel != engine->current_channel) {
            nz_result_t result = nz_engine_apply_channel(engine, next_channel);
            if (result != NZ_OK) {
                nz_lab_disarm(&engine->lab);
                (void) nz_engine_stop_rx(engine);
                engine->last_error = result;
                if (engine->has_telemetry) {
                    nz_telemetry_emit_session_end(&engine->telemetry, "hop-error");
                }
            }
        }
    }
}

nz_result_t nz_engine_set_watch(nz_engine_t *engine, bool enabled) {
    if (engine == NULL) {
        return NZ_ERR_INVALID_ARG;
    }
    if (!engine->initialized) {
        return NZ_ERR_STATE;
    }
    engine->watch_frames = enabled;
    return NZ_OK;
}

void nz_engine_snapshot(const nz_engine_t *engine, nz_engine_snapshot_t *out) {
    nz_rx_ring_stats_t ring_stats;

    if (out == NULL) {
        return;
    }
    memset(out, 0, sizeof(*out));
    if (engine == NULL) {
        return;
    }

    memset(&ring_stats, 0, sizeof(ring_stats));
    if (engine->initialized) {
        nz_rx_ring_get_stats(&engine->rx_ring, &ring_stats);
    }
    out->initialized = engine->initialized;
    out->radio_present = engine->has_radio;
    out->radio_rx_active = engine->rx_active;
    out->lab_build_enabled = NEZHA_ENABLE_LAB != 0;
    out->active_tx_build_enabled = NEZHA_ENABLE_ACTIVE_TX != 0;
    out->raw_deauth_declared = engine->has_radio && (engine->radio.ops->capabilities &
                                                     NZ_RADIO_CAP_RAW_DEAUTH_DECLARED) != 0;
    out->watch_frames = engine->watch_frames;
    out->radio_name = "未初始化";
    if (engine->has_radio) {
        out->radio_name = engine->radio.ops->name != NULL ? engine->radio.ops->name : "未命名驱动";
    }

    out->state = engine->lab.state;
    out->profiles = engine->lab.profiles;
    out->profile_count = engine->lab.profile_count;
    out->armed_profile = nz_lab_armed_profile(&engine->lab);
    out->current_channel = engine->current_channel;
    out->session_remaining_ms = nz_lab_remaining_ms(&engine->lab, engine->now_ms);
    out->tx_attempts = engine->lab.tx_attempts;
    out->tx_remaining = engine->lab.state == NZ_LAB_ARMED &&
                                engine->lab.tx_attempts < (uint32_t) NZ_TX_SESSION_BUDGET
                            ? (uint32_t) NZ_TX_SESSION_BUDGET - engine->lab.tx_attempts
                            : 0;

    out->ring_used = ring_stats.used;
    out->ring_capacity = ring_stats.capacity;
    out->ring_static_bytes = sizeof(nz_rx_ring_t);
    out->rx_matched = engine->rx_matched;
    out->rx_filtered = engine->rx_filtered;
    out->rx_malformed = engine->rx_malformed;
    out->rx_stale = engine->rx_stale;
    out->rx_dropped = ring_stats.dropped;
    out->rx_truncated = ring_stats.truncated;
    out->rx_telemetry_skipped = engine->telemetry_skipped;
    for (size_t i = 0; i < NZ_LAB_MAX_PROFILES; ++i) {
        out->rx_by_profile[i] = engine->rx_by_profile[i];
    }
    out->tx_queued = engine->tx_queued;
    out->tx_failed = engine->tx_failed;
    out->channel_switches = engine->channel_switches;
    out->last_error = engine->last_error;
}
