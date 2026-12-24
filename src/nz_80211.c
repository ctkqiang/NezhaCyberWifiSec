#include "nz_80211.h"

#include <string.h>

#define NZ_80211_FC0_VERSION_MASK 0x03u
#define NZ_80211_FC0_TYPE_MASK 0x0cu
#define NZ_80211_FC0_TYPE_SHIFT 2u
#define NZ_80211_FC0_SUBTYPE_SHIFT 4u
#define NZ_80211_FC0_SUBTYPE_MASK 0x0fu
#define NZ_80211_FC1_PROTECTED_MASK 0x40u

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

static uint16_t nz_80211_read_le16(const uint8_t *bytes) {
    return (uint16_t) ((uint16_t) bytes[0] | (uint16_t) ((uint16_t) bytes[1] << 8));
}

static void nz_80211_write_le16(uint8_t *bytes, uint16_t value) {
    bytes[0] = (uint8_t) (value & 0xffu);
    bytes[1] = (uint8_t) ((value >> 8) & 0xffu);
}

nz_result_t nz_80211_parse_mgmt(const uint8_t *frame, size_t len, nz_80211_view_t *out) {
    nz_80211_view_t view;
    uint8_t fc0;
    uint8_t fc1;
    uint16_t sequence_control;

    if (frame == NULL || out == NULL) {
        return NZ_ERR_INVALID_ARG;
    }
    if (len < NZ_80211_HEADER_LEN) {
        return NZ_ERR_INVALID_FRAME;
    }

    fc0 = frame[0];
    fc1 = frame[1];

    if ((fc0 & NZ_80211_FC0_VERSION_MASK) != NZ_80211_VERSION_CURRENT ||
        ((fc0 & NZ_80211_FC0_TYPE_MASK) >> NZ_80211_FC0_TYPE_SHIFT) != NZ_80211_TYPE_MANAGEMENT) {
        return NZ_ERR_INVALID_FRAME;
    }

    view.version = (uint8_t) (fc0 & NZ_80211_FC0_VERSION_MASK);
    view.subtype = (uint8_t) ((fc0 >> NZ_80211_FC0_SUBTYPE_SHIFT) & NZ_80211_FC0_SUBTYPE_MASK);
    view.protected_frame = (fc1 & NZ_80211_FC1_PROTECTED_MASK) != 0u;
    view.duration = nz_80211_read_le16(frame + 2u);
    memcpy(view.addr1.octets, frame + 4u, NZ_MAC_LEN);
    memcpy(view.addr2.octets, frame + 10u, NZ_MAC_LEN);
    memcpy(view.addr3.octets, frame + 16u, NZ_MAC_LEN);

    sequence_control = nz_80211_read_le16(frame + 22u);
    view.sequence_number = (uint16_t) (sequence_control >> 4);
    view.fragment_number = (uint8_t) (sequence_control & 0x000fu);

    view.body = frame + NZ_80211_HEADER_LEN;
    view.body_len = len - NZ_80211_HEADER_LEN;

    *out = view;
    return NZ_OK;
}

bool nz_80211_view_is_deauth(const nz_80211_view_t *view) {
    if (view == NULL) {
        return false;
    }
    return view->version == NZ_80211_VERSION_CURRENT && view->subtype == NZ_80211_SUBTYPE_DEAUTH;
}

nz_result_t nz_80211_deauth_reason(const nz_80211_view_t *view, uint16_t *out_reason) {
    if (view == NULL || out_reason == NULL) {
        return NZ_ERR_INVALID_ARG;
    }
    if (!nz_80211_view_is_deauth(view)) {
        return NZ_ERR_INVALID_FRAME;
    }
    if (view->body == NULL || view->body_len < 2u) {
        return NZ_ERR_INVALID_FRAME;
    }
    *out_reason = nz_80211_read_le16(view->body);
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

nz_result_t nz_80211_build_deauth(const nz_deauth_params_t *params,
                                  uint8_t *out,
                                  size_t out_capacity,
                                  size_t *out_len) {
    uint16_t sequence_control;

    if (out_len == NULL) {
        return NZ_ERR_INVALID_ARG;
    }
    *out_len = 0;
    if (params == NULL || out == NULL) {
        return NZ_ERR_INVALID_ARG;
    }
    if (out_capacity < NZ_80211_DEAUTH_FRAME_LEN) {
        return NZ_ERR_BUFFER;
    }
    if (!nz_mac_is_unicast(&params->station) || !nz_mac_is_unicast(&params->bssid)) {
        return NZ_ERR_INVALID_MAC;
    }
    if (nz_mac_equal(&params->station, &params->bssid)) {
        return NZ_ERR_INVALID_ARG;
    }
    if ((uint32_t) params->sequence_number > NZ_80211_SEQUENCE_MAX) {
        return NZ_ERR_INVALID_ARG;
    }
    if (params->reason_code == 0) {
        return NZ_ERR_INVALID_ARG;
    }

    out[0] = 0xc0u;
    out[1] = 0x00u;
    out[2] = 0x00u;
    out[3] = 0x00u;
    memcpy(out + 4u, params->station.octets, NZ_MAC_LEN);
    memcpy(out + 10u, params->bssid.octets, NZ_MAC_LEN);
    memcpy(out + 16u, params->bssid.octets, NZ_MAC_LEN);

    sequence_control = (uint16_t) (((uint32_t) params->sequence_number & 0x0fffu) << 4u);
    nz_80211_write_le16(out + 22u, sequence_control);
    nz_80211_write_le16(out + 24u, params->reason_code);

    *out_len = NZ_80211_DEAUTH_FRAME_LEN;
    return NZ_OK;
}
