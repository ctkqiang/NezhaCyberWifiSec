#ifndef NZ_TYPES_H
#define NZ_TYPES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define NZ_MAC_ADDRESS_LENGTH 6u
#define NZ_MAC_TEXT_LENGTH 17u

#define NZ_MAC_ADDRESS_STATIC_INITIALIZER(a, b, c, d, e, f)                                        \
    {{(uint8_t) (a),                                                                               \
      (uint8_t) (b),                                                                               \
      (uint8_t) (c),                                                                               \
      (uint8_t) (d),                                                                               \
      (uint8_t) (e),                                                                               \
      (uint8_t) (f)}}

#define NZ_MAC_ADDRESS_INITIALIZER(a, b, c, d, e, f)                                               \
    ((nz_mac_address_t) NZ_MAC_ADDRESS_STATIC_INITIALIZER(a, b, c, d, e, f))

typedef struct {
    uint8_t octets[NZ_MAC_ADDRESS_LENGTH];
} nz_mac_address_t;

typedef enum {
    NZ_OK = 0,
    NZ_ERR_INVALID_ARG,
    NZ_ERR_INVALID_MAC_ADDRESS,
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

bool nz_mac_address_parse(const char *text, nz_mac_address_t *output);
void nz_mac_address_format(const nz_mac_address_t *mac_address,
                           char output[NZ_MAC_TEXT_LENGTH + 1u]);
bool nz_mac_address_equal(const nz_mac_address_t *left, const nz_mac_address_t *right);
bool nz_mac_address_is_zero(const nz_mac_address_t *mac_address);

bool nz_mac_address_is_unicast(const nz_mac_address_t *mac_address);

#endif
