#include "nz_80211.h"

#include <string.h>

#define NZ_80211_FRAME_CONTROL_0_VERSION_MASK 0x03u
#define NZ_80211_FRAME_CONTROL_0_TYPE_MASK 0x0cu
#define NZ_80211_FRAME_CONTROL_0_TYPE_SHIFT 2u
#define NZ_80211_FRAME_CONTROL_0_SUBTYPE_SHIFT 4u
#define NZ_80211_FRAME_CONTROL_0_SUBTYPE_MASK 0x0fu
#define NZ_80211_FRAME_CONTROL_1_PROTECTED_MASK 0x40u

#define NZ_80211_VERSION_CURRENT 0u
#define NZ_80211_TYPE_MANAGEMENT 0u

enum {
    NZ_80211_SUBTYPE_ASSOC_REQ = 0,
    NZ_80211_SUBTYPE_ASSOC_RESP = 1,
    NZ_80211_SUBTYPE_REASSOC_REQ = 2,
    NZ_80211_SUBTYPE_REASSOC_RESP = 3,
    NZ_80211_SUBTYPE_PROBE_REQ = 4,
    NZ_80211_SUBTYPE_PROBE_RESP = 5,
    NZ_80211_SUBTYPE_TIMING_ADV = 6,
    NZ_80211_SUBTYPE_BEACON = 8,
    NZ_80211_SUBTYPE_ATIM = 9,
    NZ_80211_SUBTYPE_DISASSOC = 10,
    NZ_80211_SUBTYPE_AUTH = 11,
    NZ_80211_SUBTYPE_DEAUTH = 12,
    NZ_80211_SUBTYPE_ACTION = 13,
    NZ_80211_SUBTYPE_ACTION_NO_ACK = 14
};

static uint16_t nz_80211_read_uint16_little_endian(const uint8_t *bytes) {
    return (uint16_t) ((uint16_t) bytes[0] | (uint16_t) ((uint16_t) bytes[1] << 8));
}

static void nz_80211_write_uint16_little_endian(uint8_t *bytes, uint16_t value) {
    bytes[0] = (uint8_t) (value & 0xffu);
    bytes[1] = (uint8_t) ((value >> 8) & 0xffu);
}

nz_result_t nz_80211_parse_management_frame(const uint8_t *frame,
                                            size_t length,
                                            nz_80211_view_t *output) {
    nz_80211_view_t view;
    uint8_t frame_control_0;
    uint8_t frame_control_1;
    uint16_t sequence_control;

    if (frame == NULL || output == NULL) {
        return NZ_ERR_INVALID_ARG;
    }
    if (length < NZ_80211_HEADER_LENGTH) {
        return NZ_ERR_INVALID_FRAME;
    }

    frame_control_0 = frame[0];
    frame_control_1 = frame[1];

    if ((frame_control_0 & NZ_80211_FRAME_CONTROL_0_VERSION_MASK) != NZ_80211_VERSION_CURRENT ||
        ((frame_control_0 & NZ_80211_FRAME_CONTROL_0_TYPE_MASK) >>
         NZ_80211_FRAME_CONTROL_0_TYPE_SHIFT) != NZ_80211_TYPE_MANAGEMENT) {
        return NZ_ERR_INVALID_FRAME;
    }

    view.version = (uint8_t) (frame_control_0 & NZ_80211_FRAME_CONTROL_0_VERSION_MASK);
    view.subtype = (uint8_t) ((frame_control_0 >> NZ_80211_FRAME_CONTROL_0_SUBTYPE_SHIFT) &
                              NZ_80211_FRAME_CONTROL_0_SUBTYPE_MASK);
    view.protected_frame = (frame_control_1 & NZ_80211_FRAME_CONTROL_1_PROTECTED_MASK) != 0u;
    view.duration = nz_80211_read_uint16_little_endian(frame + 2u);

    memcpy(view.destination_address.octets, frame + 4u, NZ_MAC_ADDRESS_LENGTH);
    memcpy(view.source_address.octets, frame + 10u, NZ_MAC_ADDRESS_LENGTH);
    memcpy(view.bssid.octets, frame + 16u, NZ_MAC_ADDRESS_LENGTH);

    sequence_control = nz_80211_read_uint16_little_endian(frame + 22u);
    view.sequence_number = (uint16_t) (sequence_control >> 4);
    view.fragment_number = (uint8_t) (sequence_control & 0x000fu);

    view.body = frame + NZ_80211_HEADER_LENGTH;
    view.body_length = length - NZ_80211_HEADER_LENGTH;

    *output = view;

    return NZ_OK;
}

bool nz_80211_view_is_deauth(const nz_80211_view_t *view) {
    if (view == NULL) {
        return false;
    }
    return view->version == NZ_80211_VERSION_CURRENT && view->subtype == NZ_80211_SUBTYPE_DEAUTH;
}

nz_result_t nz_80211_deauth_reason(const nz_80211_view_t *view, uint16_t *reason_output) {
    if (view == NULL || reason_output == NULL) {
        return NZ_ERR_INVALID_ARG;
    }
    if (!nz_80211_view_is_deauth(view)) {
        return NZ_ERR_INVALID_FRAME;
    }
    if (view->body == NULL || view->body_length < 2u) {
        return NZ_ERR_INVALID_FRAME;
    }
    *reason_output = nz_80211_read_uint16_little_endian(view->body);
    return NZ_OK;
}

const char *nz_80211_subtype_name(uint8_t subtype) {
    switch (subtype) {
        case NZ_80211_SUBTYPE_ASSOC_REQ:
            return "assoc-req";
        case NZ_80211_SUBTYPE_ASSOC_RESP:
            return "assoc-resp";
        case NZ_80211_SUBTYPE_REASSOC_REQ:
            return "reassoc-req";
        case NZ_80211_SUBTYPE_REASSOC_RESP:
            return "reassoc-resp";
        case NZ_80211_SUBTYPE_PROBE_REQ:
            return "probe-req";
        case NZ_80211_SUBTYPE_PROBE_RESP:
            return "probe-resp";
        case NZ_80211_SUBTYPE_TIMING_ADV:
            return "timing-adv";
        case NZ_80211_SUBTYPE_BEACON:
            return "beacon";
        case NZ_80211_SUBTYPE_ATIM:
            return "atim";
        case NZ_80211_SUBTYPE_DISASSOC:
            return "disassoc";
        case NZ_80211_SUBTYPE_AUTH:
            return "auth";
        case NZ_80211_SUBTYPE_DEAUTH:
            return "deauth";
        case NZ_80211_SUBTYPE_ACTION:
            return "action";
        case NZ_80211_SUBTYPE_ACTION_NO_ACK:
            return "action-no-ack";
        default:
            return "unknown";
    }
}

nz_result_t nz_80211_build_deauth(const nz_deauth_parameters_t *parameters,
                                  uint8_t *output,
                                  size_t output_capacity,
                                  size_t *output_length) {
    uint16_t sequence_control;

    if (output_length == NULL) {
        return NZ_ERR_INVALID_ARG;
    }
    *output_length = 0;
    if (parameters == NULL || output == NULL) {
        return NZ_ERR_INVALID_ARG;
    }
    if (output_capacity < NZ_80211_DEAUTH_FRAME_LENGTH) {
        return NZ_ERR_BUFFER;
    }
    if (!nz_mac_address_is_unicast(&parameters->station) ||
        !nz_mac_address_is_unicast(&parameters->bssid)) {
        return NZ_ERR_INVALID_MAC_ADDRESS;
    }
    if (nz_mac_address_equal(&parameters->station, &parameters->bssid)) {
        return NZ_ERR_INVALID_ARG;
    }
    if ((uint32_t) parameters->sequence_number > NZ_80211_SEQUENCE_MAX) {
        return NZ_ERR_INVALID_ARG;
    }
    if (parameters->reason_code == 0) {
        return NZ_ERR_INVALID_ARG;
    }

    output[0] = 0xc0u;
    output[1] = 0x00u;
    output[2] = 0x00u;
    output[3] = 0x00u;
    memcpy(output + 4u, parameters->station.octets, NZ_MAC_ADDRESS_LENGTH);
    memcpy(output + 10u, parameters->bssid.octets, NZ_MAC_ADDRESS_LENGTH);
    memcpy(output + 16u, parameters->bssid.octets, NZ_MAC_ADDRESS_LENGTH);

    sequence_control = (uint16_t) (((uint32_t) parameters->sequence_number & 0x0fffu) << 4u);
    nz_80211_write_uint16_little_endian(output + 22u, sequence_control);
    nz_80211_write_uint16_little_endian(output + 24u, parameters->reason_code);

    *output_length = NZ_80211_DEAUTH_FRAME_LENGTH;
    return NZ_OK;
}

nz_result_t nz_80211_build_deauth_frame(const nz_mac_address_t *destination_address,
                                        const nz_mac_address_t *source_address,
                                        const nz_mac_address_t *bssid,
                                        uint16_t sequence_number,
                                        uint16_t reason_code,
                                        uint8_t *output,
                                        size_t output_capacity,
                                        size_t *output_length) {
    uint16_t sequence_control;

    if (output_length == NULL) {
        return NZ_ERR_INVALID_ARG;
    }
    *output_length = 0;
    if (destination_address == NULL || source_address == NULL || bssid == NULL || output == NULL) {
        return NZ_ERR_INVALID_ARG;
    }
    if (output_capacity < NZ_80211_DEAUTH_FRAME_LENGTH) {
        return NZ_ERR_BUFFER;
    }
    if ((uint32_t) sequence_number > NZ_80211_SEQUENCE_MAX || reason_code == 0u) {
        return NZ_ERR_INVALID_ARG;
    }

    output[0] = 0xc0u;
    output[1] = 0x00u;
    output[2] = 0x00u;
    output[3] = 0x00u;
    memcpy(output + 4u, destination_address->octets, NZ_MAC_ADDRESS_LENGTH);
    memcpy(output + 10u, source_address->octets, NZ_MAC_ADDRESS_LENGTH);
    memcpy(output + 16u, bssid->octets, NZ_MAC_ADDRESS_LENGTH);

    sequence_control = (uint16_t) (((uint32_t) sequence_number & 0x0fffu) << 4u);
    nz_80211_write_uint16_little_endian(output + 22u, sequence_control);
    nz_80211_write_uint16_little_endian(output + 24u, reason_code);

    *output_length = NZ_80211_DEAUTH_FRAME_LENGTH;
    return NZ_OK;
}
