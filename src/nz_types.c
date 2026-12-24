#include "nz_types.h"

#include <stdio.h>
#include <string.h>

const char *nz_result_text(nz_result_t result) {
    switch (result) {
        case NZ_OK:
            return "成功";
        case NZ_ERR_INVALID_ARG:
            return "参数无效";
        case NZ_ERR_INVALID_MAC:
            return "MAC 地址格式无效";
        case NZ_ERR_INVALID_PROFILE:
            return "实验室允许清单无效";
        case NZ_ERR_INVALID_FRAME:
            return "802.11 管理帧无效";
        case NZ_ERR_NOT_FOUND:
            return "未找到匹配条目";
        case NZ_ERR_STATE:
            return "当前状态不允许该操作";
        case NZ_ERR_DENIED:
            return "允许清单门控拒绝";
        case NZ_ERR_UNSUPPORTED:
            return "当前构建未启用该能力";
        case NZ_ERR_BACKEND:
            return "射频后端不可用或拒绝发送";
        case NZ_ERR_RATE_LIMIT:
            return "发送间隔不足（最小 250 ms）";
        case NZ_ERR_BUDGET:
            return "本会话发送预算已用尽";
        case NZ_ERR_FULL:
            return "缓冲区已满";
        case NZ_ERR_EMPTY:
            return "缓冲区为空";
        case NZ_ERR_BUFFER:
            return "文本或输入缓冲不足";
        case NZ_ERR_EXPIRED:
            return "会话已过期";
        default:
            return "未知错误";
    }
}

static int nz_hex_nibble(char value) {
    if (value >= '0' && value <= '9') {
        return (int) (value - '0');
    }
    if (value >= 'a' && value <= 'f') {
        return (int) (value - 'a') + 10;
    }
    if (value >= 'A' && value <= 'F') {
        return (int) (value - 'A') + 10;
    }
    return -1;
}

bool nz_mac_parse(const char *text, nz_mac_t *out) {
    nz_mac_t parsed;

    if (text == NULL || out == NULL) {
        return false;
    }

    for (size_t i = 0; i < NZ_MAC_TEXT_LEN; ++i) {
        if (text[i] == '\0') {
            return false;
        }
    }
    if (text[NZ_MAC_TEXT_LEN] != '\0') {
        return false;
    }

    for (size_t i = 0; i < NZ_MAC_LEN; ++i) {
        const size_t offset = i * 3u;
        const int high = nz_hex_nibble(text[offset]);
        const int low = nz_hex_nibble(text[offset + 1u]);

        if (high < 0 || low < 0) {
            return false;
        }
        if (i + 1u < NZ_MAC_LEN && text[offset + 2u] != ':') {
            return false;
        }
        parsed.octets[i] = (uint8_t) ((high << 4) | low);
    }

    *out = parsed;
    return true;
}

void nz_mac_format(const nz_mac_t *mac, char out[NZ_MAC_TEXT_LEN + 1u]) {
    if (out == NULL) {
        return;
    }
    if (mac == NULL) {
        out[0] = '\0';
        return;
    }

    (void) snprintf(out,
                    NZ_MAC_TEXT_LEN + 1u,
                    "%02x:%02x:%02x:%02x:%02x:%02x",
                    (unsigned) mac->octets[0],
                    (unsigned) mac->octets[1],
                    (unsigned) mac->octets[2],
                    (unsigned) mac->octets[3],
                    (unsigned) mac->octets[4],
                    (unsigned) mac->octets[5]);
}

bool nz_mac_equal(const nz_mac_t *left, const nz_mac_t *right) {
    if (left == NULL || right == NULL) {
        return false;
    }
    return memcmp(left->octets, right->octets, NZ_MAC_LEN) == 0;
}

bool nz_mac_is_zero(const nz_mac_t *mac) {
    if (mac == NULL) {
        return false;
    }
    for (size_t i = 0; i < NZ_MAC_LEN; ++i) {
        if (mac->octets[i] != 0) {
            return false;
        }
    }
    return true;
}

bool nz_mac_is_unicast(const nz_mac_t *mac) {
    if (mac == NULL || nz_mac_is_zero(mac)) {
        return false;
    }
    return (mac->octets[0] & 0x01u) == 0;
}
