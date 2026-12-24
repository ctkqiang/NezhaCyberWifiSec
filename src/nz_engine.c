#include "nz_engine.h"

#include "nz_80211.h"

#include <string.h>

static uint32_t nz_engine_sample_current_time(nz_engine_t *engine) {
    if (engine->has_radio && engine->radio.operations != NULL &&
        engine->radio.operations->current_time_milliseconds != NULL) {
        engine->current_time_milliseconds =
            engine->radio.operations->current_time_milliseconds(engine->radio.context);
    }
    return engine->current_time_milliseconds;
}

static nz_result_t nz_engine_stop_receive(nz_engine_t *engine) {
    nz_result_t result;

    if (!engine->has_radio || !engine->receive_active) {
        engine->current_channel = 0;
        return NZ_OK;
    }
    result = engine->radio.operations->stop_receive(engine->radio.context);
    if (result == NZ_OK) {
        engine->receive_active = false;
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
    result = engine->radio.operations->set_channel(engine->radio.context, channel);
    if (result != NZ_OK) {
        engine->last_error = result;
        return result;
    }
    engine->current_channel = channel;
    ++engine->channel_switch_count;
    if (engine->has_telemetry) {
        nz_telemetry_emit_channel(&engine->telemetry, channel);
    }
    return NZ_OK;
}

static nz_result_t nz_engine_start_receive(nz_engine_t *engine) {
    nz_result_t result;

    if (!engine->has_radio) {
        return NZ_ERR_UNSUPPORTED;
    }
    ++engine->session_epoch;
    if (engine->session_epoch == 0) {
        engine->session_epoch = 1;
    }
    engine->receive_active = true;
    result = engine->radio.operations->start_receive(engine->radio.context,
                                                     &engine->receive_ring,
                                                     engine->session_epoch);
    if (result != NZ_OK) {
        engine->last_error = result;
        (void) nz_engine_stop_receive(engine);
    }
    return result;
}

static void nz_engine_end_session(nz_engine_t *engine, const char *reason) {
    nz_lab_disarm(&engine->lab);
    (void) nz_engine_stop_receive(engine);
    if (engine->has_telemetry) {
        nz_telemetry_emit_session_end(&engine->telemetry, reason);
    }
}

static void nz_engine_drain_receive(nz_engine_t *engine) {
    size_t processed_frame_count = 0;
    uint32_t telemetry_emitted_count = 0;

    while (processed_frame_count < NZ_RECEIVE_DRAIN_LIMIT) {
        const nz_receive_slot_t *receive_slot = nz_receive_ring_peek(&engine->receive_ring);
        nz_80211_view_t view;
        nz_result_t result;
        int profile_index;

        if (receive_slot == NULL) {
            break;
        }
        if (receive_slot->metadata.session_epoch != engine->session_epoch ||
            engine->lab.state == NZ_LAB_LOCKED) {
            ++engine->stale_frame_count;
            nz_receive_ring_pop(&engine->receive_ring);
            ++processed_frame_count;
            continue;
        }
        result = nz_80211_parse_management_frame(receive_slot->frame_bytes,
                                                 receive_slot->metadata.captured_length,
                                                 &view);
        if (result != NZ_OK) {
            ++engine->malformed_frame_count;
            nz_receive_ring_pop(&engine->receive_ring);
            ++processed_frame_count;
            continue;
        }
        if (receive_slot->metadata.channel != engine->current_channel) {
            ++engine->filtered_frame_count;
            nz_receive_ring_pop(&engine->receive_ring);
            ++processed_frame_count;
            continue;
        }
        profile_index = nz_lab_match_profile(&engine->lab, &view);
        if (profile_index < 0 ||
            receive_slot->metadata.channel != engine->lab.profiles[profile_index].channel) {
            ++engine->filtered_frame_count;
            nz_receive_ring_pop(&engine->receive_ring);
            ++processed_frame_count;
            continue;
        }

        ++engine->matched_frame_count;
        if (profile_index < (int) NZ_LAB_MAX_PROFILES) {
            ++engine->matched_frame_count_by_profile[profile_index];
        }
        if (engine->frame_telemetry_enabled && engine->has_telemetry) {
            if (telemetry_emitted_count < (uint32_t) NZ_TELEMETRY_MAX_PER_TICK) {
                nz_telemetry_frame_t telemetry_event;
                telemetry_event.profile_id = engine->lab.profiles[profile_index].profile_id;
                telemetry_event.timestamp_microseconds =
                    receive_slot->metadata.timestamp_microseconds;
                telemetry_event.wire_length = receive_slot->metadata.wire_length;
                telemetry_event.captured_length = receive_slot->metadata.captured_length;
                telemetry_event.rssi = receive_slot->metadata.rssi;
                telemetry_event.channel = receive_slot->metadata.channel;
                telemetry_event.truncated = receive_slot->metadata.truncated != 0;
                telemetry_event.view = &view;
                nz_telemetry_emit_frame(&engine->telemetry, &telemetry_event);
                ++telemetry_emitted_count;
            } else {
                ++engine->telemetry_skipped_count;
            }
        }
        nz_receive_ring_pop(&engine->receive_ring);
        ++processed_frame_count;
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
        const nz_radio_operations_t *operations = radio->operations;
        if (operations == NULL || operations->set_channel == NULL ||
            operations->start_receive == NULL || operations->stop_receive == NULL ||
            operations->transmit_deauth == NULL || operations->current_time_milliseconds == NULL) {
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
    nz_receive_ring_init(&engine->receive_ring);
    engine->frame_telemetry_enabled = true;

    if (engine->has_radio) {
        engine->current_time_milliseconds =
            engine->radio.operations->current_time_milliseconds(engine->radio.context);
    }

    engine->initialized = true;
    return NZ_OK;
}

nz_result_t nz_engine_begin_survey(nz_engine_t *engine, uint32_t dwell_milliseconds) {
    uint8_t channels[NZ_LAB_MAX_CHANNELS];
    size_t channel_count;
    uint32_t current_time_milliseconds;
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
    if ((engine->radio.operations->capabilities & NZ_RADIO_CAP_PROMISCUOUS) == 0) {
        return NZ_ERR_BACKEND;
    }
    current_time_milliseconds = nz_engine_sample_current_time(engine);
    if (engine->lab.state != NZ_LAB_LOCKED) {
        return NZ_ERR_STATE;
    }
    channel_count = nz_lab_collect_channels(&engine->lab, channels, NZ_LAB_MAX_CHANNELS);
    if (channel_count == 0) {
        return NZ_ERR_DENIED;
    }
    result = nz_channel_hopper_init(&engine->hopper,
                                    channels,
                                    channel_count,
                                    dwell_milliseconds,
                                    current_time_milliseconds);
    if (result != NZ_OK) {
        return result;
    }
    result = nz_lab_begin_survey(&engine->lab, current_time_milliseconds);
    if (result != NZ_OK) {
        return result;
    }

    engine->transmit_sequence_number = 0;
    result = nz_engine_apply_channel(engine, nz_channel_hopper_current(&engine->hopper));
    if (result == NZ_OK) {
        result = nz_engine_start_receive(engine);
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
                          const nz_mac_address_t *confirm_bssid) {
    const nz_lab_profile_t *profile;
    uint32_t current_time_milliseconds;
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
    if ((engine->radio.operations->capabilities & NZ_RADIO_CAP_PROMISCUOUS) == 0) {
        return NZ_ERR_BACKEND;
    }
    current_time_milliseconds = nz_engine_sample_current_time(engine);
    if (engine->lab.state != NZ_LAB_LOCKED) {
        return NZ_ERR_STATE;
    }
    result = nz_lab_arm(&engine->lab, profile_id, confirm_bssid, current_time_milliseconds);
    if (result != NZ_OK) {
        return result;
    }
    profile = nz_lab_armed_profile(&engine->lab);
    if (profile == NULL) {
        nz_lab_disarm(&engine->lab);
        return NZ_ERR_STATE;
    }

    engine->transmit_sequence_number = 0;
    result = nz_engine_apply_channel(engine, profile->channel);
    if (result == NZ_OK) {
        result = nz_engine_start_receive(engine);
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
    result = nz_engine_stop_receive(engine);
    engine->transmit_sequence_number = 0;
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

nz_result_t nz_engine_deauth(nz_engine_t *engine,
                             const char *profile_id,
                             const nz_mac_address_t *station) {
    const nz_lab_profile_t *profile;
    nz_deauth_parameters_t parameters;
    uint8_t frame[NZ_80211_DEAUTH_FRAME_LENGTH];
    size_t frame_length = 0;
    uint32_t current_time_milliseconds;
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
    if (strcmp(profile->profile_id, profile_id) != 0) {
        return NZ_ERR_DENIED;
    }
    if (!engine->has_radio ||
        (engine->radio.operations->capabilities & NZ_RADIO_CAP_RAW_DEAUTH_DECLARED) == 0) {
        return NZ_ERR_BACKEND;
    }
    if (!engine->receive_active || engine->current_channel != profile->channel) {
        return NZ_ERR_STATE;
    }

    memset(&parameters, 0, sizeof(parameters));
    parameters.bssid = profile->bssid;
    parameters.station = *station;
    parameters.sequence_number = (uint16_t) engine->transmit_sequence_number;
    parameters.reason_code = (uint16_t) NZ_80211_REASON_CLASS3;
    result = nz_80211_build_deauth(&parameters, frame, sizeof(frame), &frame_length);
    if (result != NZ_OK) {
        return result;
    }

    current_time_milliseconds = nz_engine_sample_current_time(engine);
    result = nz_lab_authorize_deauth(&engine->lab, frame, frame_length, current_time_milliseconds);
    if (result != NZ_OK) {
        return result;
    }
    engine->transmit_sequence_number =
        (engine->transmit_sequence_number + 1u) % (NZ_80211_SEQUENCE_MAX + 1u);

    result = engine->radio.operations->transmit_deauth(engine->radio.context,
                                                       profile->channel,
                                                       frame,
                                                       frame_length);
    if (result == NZ_OK) {
        ++engine->transmit_queued_count;
    } else {
        ++engine->transmit_failed_count;
        engine->last_error = result;
    }
    return result;
}

void nz_engine_tick(nz_engine_t *engine) {
    uint32_t current_time_milliseconds;
    bool expired;

    if (engine == NULL || !engine->initialized) {
        return;
    }
    current_time_milliseconds = nz_engine_sample_current_time(engine);
    expired = nz_lab_tick(&engine->lab, current_time_milliseconds);
    if (expired) {
        (void) nz_engine_stop_receive(engine);
        if (engine->has_telemetry) {
            nz_telemetry_emit_session_end(&engine->telemetry, "timeout");
        }
    }

    nz_engine_drain_receive(engine);

    if (!engine->has_radio) {
        return;
    }
    if (engine->lab.state == NZ_LAB_LOCKED) {
        if (engine->receive_active) {
            (void) nz_engine_stop_receive(engine);
        }
        return;
    }
    if (engine->lab.state == NZ_LAB_SURVEY) {
        uint8_t next_channel = 0;
        if (nz_channel_hopper_poll(&engine->hopper, current_time_milliseconds, &next_channel) &&
            next_channel != engine->current_channel) {
            nz_result_t result = nz_engine_apply_channel(engine, next_channel);
            if (result != NZ_OK) {
                nz_lab_disarm(&engine->lab);
                (void) nz_engine_stop_receive(engine);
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
    engine->frame_telemetry_enabled = enabled;
    return NZ_OK;
}

void nz_engine_snapshot(const nz_engine_t *engine, nz_engine_snapshot_t *output) {
    nz_receive_ring_statistics_t ring_statistics;
    bool raw_deauth_declared;
    uint32_t transmit_remaining = 0;

    if (output == NULL) {
        return;
    }
    memset(output, 0, sizeof(*output));
    if (engine == NULL) {
        return;
    }

    memset(&ring_statistics, 0, sizeof(ring_statistics));
    if (engine->initialized) {
        nz_receive_ring_get_statistics(&engine->receive_ring, &ring_statistics);
    }

    raw_deauth_declared = engine->has_radio && (engine->radio.operations->capabilities &
                                                NZ_RADIO_CAP_RAW_DEAUTH_DECLARED) != 0;
    if (engine->lab.state == NZ_LAB_ARMED &&
        engine->lab.transmit_attempts < (uint32_t) NZ_TRANSMIT_SESSION_BUDGET) {
        transmit_remaining = (uint32_t) NZ_TRANSMIT_SESSION_BUDGET - engine->lab.transmit_attempts;
    }

    output->initialized = engine->initialized;
    output->radio_present = engine->has_radio;
    output->radio_receive_active = engine->receive_active;
    output->lab_build_enabled = NEZHA_ENABLE_LAB != 0;
    output->active_transmit_build_enabled = NEZHA_ENABLE_ACTIVE_TX != 0;
    output->raw_deauth_declared = raw_deauth_declared;
    output->frame_telemetry_enabled = engine->frame_telemetry_enabled;
    output->radio_name = "未初始化";
    if (engine->has_radio) {
        output->radio_name =
            engine->radio.operations->name != NULL ? engine->radio.operations->name : "未命名驱动";
    }

    output->state = engine->lab.state;
    output->profiles = engine->lab.profiles;
    output->profile_count = engine->lab.profile_count;
    output->armed_profile = nz_lab_armed_profile(&engine->lab);
    output->current_channel = engine->current_channel;
    output->session_remaining_milliseconds =
        nz_lab_remaining_milliseconds(&engine->lab, engine->current_time_milliseconds);
    output->transmit_attempts = engine->lab.transmit_attempts;
    output->transmit_remaining = transmit_remaining;

    output->receive_ring_used_slots = ring_statistics.used_slot_count;
    output->receive_ring_capacity = ring_statistics.capacity;
    output->receive_ring_static_bytes = sizeof(nz_receive_ring_t);
    output->matched_frame_count = engine->matched_frame_count;
    output->filtered_frame_count = engine->filtered_frame_count;
    output->malformed_frame_count = engine->malformed_frame_count;
    output->stale_frame_count = engine->stale_frame_count;
    output->dropped_frame_count = ring_statistics.dropped_frame_count;
    output->truncated_frame_count = ring_statistics.truncated_frame_count;
    output->telemetry_skipped_count = engine->telemetry_skipped_count;
    for (size_t profile_index = 0; profile_index < NZ_LAB_MAX_PROFILES; ++profile_index) {
        output->matched_frame_count_by_profile[profile_index] =
            engine->matched_frame_count_by_profile[profile_index];
    }
    output->transmit_queued_count = engine->transmit_queued_count;
    output->transmit_failed_count = engine->transmit_failed_count;
    output->channel_switch_count = engine->channel_switch_count;
    output->last_error = engine->last_error;
}
