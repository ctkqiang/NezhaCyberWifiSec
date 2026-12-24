#ifndef NZ_TYPES_H
#define NZ_TYPES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define NZ_MAC_LEN 6u
#define NZ_MAC_TEXT_LEN 17u

#define NZ_MAC_INIT(a, b, c, d, e, f)                                                              \
    ((nz_mac_t) {{(uint8_t) (a),                                                                   \
                  (uint8_t) (b),                                                                   \
                  (uint8_t) (c),                                                                   \
                  (uint8_t) (d),                                                                   \
                  (uint8_t) (e),                                                                   \
                  (uint8_t) (f)}})

typedef struct {
    uint8_t octets[NZ_MAC_LEN];
} nz_mac_t;

typedef enum {
    NZ_OK = 0,
    NZ_ERR_INVALID_ARG,
    NZ_ERR_INVALID_MAC,
    NZ_ERR_INVALID_PROFILE,
    NZ_ERR_INVALID_FRAME,
    NZ_ERR_NOT_FOUND,
    NZ_ERR_STATE,
    NZ_ERR_DENIED,
    NZ_ERR_UNSUPPORTED,
    NZ_ERR_BACKEND,
    NZ_ERR_RATE_LIMIT,
    NZ_ERR_BUDGET,
    NZ_ERR_FULL,
    NZ_ERR_EMPTY,
    NZ_ERR_BUFFER,
    NZ_ERR_EXPIRED
} nz_result_t;

const char *nz_result_text(nz_result_t result);

bool nz_mac_parse(const char *text, nz_mac_t *out);
void nz_mac_format(const nz_mac_t *mac, char out[NZ_MAC_TEXT_LEN + 1u]);
bool nz_mac_equal(const nz_mac_t *left, const nz_mac_t *right);
bool nz_mac_is_zero(const nz_mac_t *mac);

bool nz_mac_is_unicast(const nz_mac_t *mac);

#endif
