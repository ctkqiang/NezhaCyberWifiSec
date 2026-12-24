#ifndef NZ_TEST_SUPPORT_H
#define NZ_TEST_SUPPORT_H

#include "nz_lab.h"
#include "nz_types.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

extern int nz_test_checks;
extern int nz_test_failures;
extern const nz_lab_profile_t nz_test_profiles[2];

#define NZ_CHECK(condition)                                                                        \
    do {                                                                                           \
        ++nz_test_checks;                                                                          \
        if (!(condition)) {                                                                        \
            ++nz_test_failures;                                                                    \
            (void) printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition);                     \
        }                                                                                          \
    } while (0)

#define NZ_CHECK_EQ_INT(actual, expected)                                                          \
    do {                                                                                           \
        const long long nz_actual_value = (long long) (actual);                                    \
        const long long nz_expected_value = (long long) (expected);                                \
        ++nz_test_checks;                                                                          \
        if (nz_actual_value != nz_expected_value) {                                                \
            ++nz_test_failures;                                                                    \
            (void) printf("FAIL %s:%d: %s=%lld expected %lld\n",                                   \
                          __FILE__,                                                                \
                          __LINE__,                                                                \
                          #actual,                                                                 \
                          nz_actual_value,                                                         \
                          nz_expected_value);                                                      \
        }                                                                                          \
    } while (0)

typedef struct {
    char data[16384];
    size_t length;
    bool overflow;
} nz_test_capture_t;

void nz_test_capture_init(nz_test_capture_t *capture);
void nz_test_capture_clear(nz_test_capture_t *capture);
void nz_test_capture_write(void *user, const char *data, size_t length);
bool nz_test_capture_contains(const nz_test_capture_t *capture, const char *text);

#define NZ_CHECK_CONTAINS(capture, text)                                                           \
    do {                                                                                           \
        ++nz_test_checks;                                                                          \
        if (!nz_test_capture_contains((capture), (text))) {                                        \
            ++nz_test_failures;                                                                    \
            (void) printf("FAIL %s:%d: missing text: %s\n", __FILE__, __LINE__, (text));           \
        }                                                                                          \
    } while (0)

size_t nz_test_build_management_frame(uint8_t *output,
                                      size_t capacity,
                                      uint8_t subtype,
                                      const nz_mac_address_t *da,
                                      const nz_mac_address_t *sa,
                                      const nz_mac_address_t *bssid,
                                      uint16_t sequence_number);

#endif
