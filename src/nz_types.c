#include "nz_types.h"

#include <stdio.h>
#include <string.h>

const char *nz_result_text(nz_result_t result) {
    switch (result) {
        case NZ_OK:
            return "成功";
        case NZ_ERR_INVALID_ARG:
            return "参数无效";
        case NZ_ERR_INVALID_MAC_ADDRESS:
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

static int nz_hex_nibble(char character) {
    if (character >= '0' && character <= '9') {
        return (int) (character - '0');
    }
    if (character >= 'a' && character <= 'f') {
        return (int) (character - 'a') + 10;
    }
    if (character >= 'A' && character <= 'F') {
        return (int) (character - 'A') + 10;
    }
    return -1;
}

bool nz_mac_address_parse(const char *text, nz_mac_address_t *output) {
    nz_mac_address_t parsed_address;

    if (text == NULL || output == NULL) {
        return false;
    }

    for (size_t character_index = 0; character_index < NZ_MAC_TEXT_LENGTH; ++character_index) {
        if (text[character_index] == '\0') {
            return false;
        }
    }
    if (text[NZ_MAC_TEXT_LENGTH] != '\0') {
        return false;
    }

    for (size_t octet_index = 0; octet_index < NZ_MAC_ADDRESS_LENGTH; ++octet_index) {
        const size_t character_offset = octet_index * 3u;
        const int high_nibble = nz_hex_nibble(text[character_offset]);
        const int low_nibble = nz_hex_nibble(text[character_offset + 1u]);

        if (high_nibble < 0 || low_nibble < 0) {
            return false;
        }
        if (octet_index + 1u < NZ_MAC_ADDRESS_LENGTH && text[character_offset + 2u] != ':') {
            return false;
        }
        parsed_address.octets[octet_index] = (uint8_t) ((high_nibble << 4) | low_nibble);
    }

    *output = parsed_address;
    return true;
}

void nz_mac_address_format(const nz_mac_address_t *mac_address,
                           char output[NZ_MAC_TEXT_LENGTH + 1u]) {
    if (output == NULL) {
        return;
    }
    if (mac_address == NULL) {
        output[0] = '\0';
        return;
    }

    (void) snprintf(output,
                    NZ_MAC_TEXT_LENGTH + 1u,
                    "%02x:%02x:%02x:%02x:%02x:%02x",
                    (unsigned) mac_address->octets[0],
                    (unsigned) mac_address->octets[1],
                    (unsigned) mac_address->octets[2],
                    (unsigned) mac_address->octets[3],
                    (unsigned) mac_address->octets[4],
                    (unsigned) mac_address->octets[5]);
}

bool nz_mac_address_equal(const nz_mac_address_t *left, const nz_mac_address_t *right) {
    if (left == NULL || right == NULL) {
        return false;
    }
    return memcmp(left->octets, right->octets, NZ_MAC_ADDRESS_LENGTH) == 0;
}

bool nz_mac_address_is_zero(const nz_mac_address_t *mac_address) {
    if (mac_address == NULL) {
        return false;
    }
    for (size_t octet_index = 0; octet_index < NZ_MAC_ADDRESS_LENGTH; ++octet_index) {
        if (mac_address->octets[octet_index] != 0) {
            return false;
        }
    }
    return true;
}

bool nz_mac_address_is_unicast(const nz_mac_address_t *mac_address) {
    if (mac_address == NULL || nz_mac_address_is_zero(mac_address)) {
        return false;
    }
    return (mac_address->octets[0] & 0x01u) == 0;
}
