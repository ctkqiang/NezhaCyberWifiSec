#ifndef NZ_LED_H
#define NZ_LED_H

#include "nz_config.h"

#include <stdint.h>

typedef enum {
    NZ_LED_MODE_OFF = 0,
    NZ_LED_MODE_IDLE,
    NZ_LED_MODE_SCAN,
    NZ_LED_MODE_ATTACK,
    NZ_LED_MODE_ERROR,
} nz_led_mode_t;

void nz_led_init(void);
void nz_led_set_mode(nz_led_mode_t mode);
void nz_led_tick(uint32_t current_time_milliseconds);

#endif
