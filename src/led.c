#include "led.h"

#include "nz_config.h"

#ifndef NZ_STATUS_LED_GPIO
#define NZ_STATUS_LED_GPIO 48
#endif

#ifndef NZ_STATUS_LED_COUNT
#define NZ_STATUS_LED_COUNT 16
#endif

#ifndef NZ_STATUS_LED_BRIGHTNESS
#define NZ_STATUS_LED_BRIGHTNESS 32
#endif

#if NZ_STATUS_LED_COUNT < 1
#error "NZ_STATUS_LED_COUNT must be at least 1"
#endif

#if (NZ_STATUS_LED_BRIGHTNESS < 0) || (NZ_STATUS_LED_BRIGHTNESS > 255)
#error "NZ_STATUS_LED_BRIGHTNESS must be between 0 and 255"
#endif

#if defined(ESP_PLATFORM)

#include <stdbool.h>
#include <string.h>

#include "driver/rmt_encoder.h"
#include "driver/rmt_tx.h"
#include "esp_log.h"

#define NZ_LED_RESOLUTION_HZ 10000000u
#define NZ_LED_MEMORY_BLOCK_SYMBOLS 64u
#define NZ_LED_TRANSMIT_TIMEOUT_MILLISECONDS 1000
#define NZ_LED_REFRESH_INTERVAL_MILLISECONDS 20u

#define NZ_LED_BIT0_HIGH_TICKS 3u
#define NZ_LED_BIT0_LOW_TICKS 9u
#define NZ_LED_BIT1_HIGH_TICKS 9u
#define NZ_LED_BIT1_LOW_TICKS 3u
#define NZ_LED_RESET_TICKS 1500u

#define NZ_LED_BYTES_PER_PIXEL 3u
#define NZ_LED_SYMBOLS_PER_BYTE 8u
#define NZ_LED_SYMBOL_COUNT                                                                        \
    (NZ_STATUS_LED_COUNT * NZ_LED_BYTES_PER_PIXEL * NZ_LED_SYMBOLS_PER_BYTE + 1u)

#define NZ_LED_IDLE_PERIOD_MILLISECONDS 3000u
#define NZ_LED_IDLE_MINIMUM_LEVEL 80u
#define NZ_LED_IDLE_GREEN 180u

#define NZ_LED_SCAN_PERIOD_MILLISECONDS 600u
#define NZ_LED_SCAN_ON_MILLISECONDS 300u
#define NZ_LED_SCAN_GREEN 200u

#define NZ_LED_ATTACK_PERIOD_MILLISECONDS 120u
#define NZ_LED_ATTACK_ON_MILLISECONDS 60u

static const char *TAG = "nz_led";

typedef struct {
    uint8_t red;
    uint8_t green;
    uint8_t blue;
} nz_led_color_t;

static const rmt_symbol_word_t s_zero_symbol = {
    .duration0 = NZ_LED_BIT0_HIGH_TICKS,
    .level0 = 1,
    .duration1 = NZ_LED_BIT0_LOW_TICKS,
    .level1 = 0,
};

static const rmt_symbol_word_t s_one_symbol = {
    .duration0 = NZ_LED_BIT1_HIGH_TICKS,
    .level0 = 1,
    .duration1 = NZ_LED_BIT1_LOW_TICKS,
    .level1 = 0,
};

static const rmt_symbol_word_t s_reset_symbol = {
    .duration0 = NZ_LED_RESET_TICKS,
    .level0 = 0,
    .duration1 = NZ_LED_RESET_TICKS,
    .level1 = 0,
};

static const rmt_transmit_config_t s_transmit_configuration = {
    .loop_count = 0,
    .flags = {.eot_level = 0},
};

static const rmt_copy_encoder_config_t s_copy_encoder_configuration;

static rmt_symbol_word_t s_symbols[NZ_LED_SYMBOL_COUNT];
static uint8_t s_pixel_bytes[NZ_STATUS_LED_COUNT * NZ_LED_BYTES_PER_PIXEL];
static uint8_t s_transmitted_pixel_bytes[NZ_STATUS_LED_COUNT * NZ_LED_BYTES_PER_PIXEL];

static rmt_channel_handle_t s_channel;
static rmt_encoder_handle_t s_encoder;
static bool s_initialized;
static bool s_has_transmitted_pixels;
static bool s_has_refresh;
static nz_led_mode_t s_mode = NZ_LED_MODE_OFF;
static uint32_t s_mode_start_milliseconds;
static uint32_t s_last_tick_milliseconds;
static uint32_t s_last_refresh_milliseconds;

static uint8_t nz_led_scale_brightness(uint8_t value) {
    const uint32_t brightness = (uint32_t) NZ_STATUS_LED_BRIGHTNESS;

    return (uint8_t) (((uint32_t) value * brightness + 127u) / 255u);
}

static uint32_t nz_led_breathing_level(uint32_t elapsed_milliseconds) {
    const uint32_t half_period = NZ_LED_IDLE_PERIOD_MILLISECONDS / 2u;
    uint32_t phase = elapsed_milliseconds % NZ_LED_IDLE_PERIOD_MILLISECONDS;

    if (phase > half_period) {
        phase = NZ_LED_IDLE_PERIOD_MILLISECONDS - phase;
    }

    return NZ_LED_IDLE_MINIMUM_LEVEL + ((255u - NZ_LED_IDLE_MINIMUM_LEVEL) * phase) / half_period;
}

static nz_led_color_t nz_led_mode_color(nz_led_mode_t mode, uint32_t elapsed_milliseconds) {
    nz_led_color_t color = {0};
    uint32_t breathing_level;

    switch (mode) {
        case NZ_LED_MODE_IDLE:
            breathing_level = nz_led_breathing_level(elapsed_milliseconds);
            color.green = (uint8_t) ((NZ_LED_IDLE_GREEN * breathing_level) / 255u);
            color.blue = (uint8_t) breathing_level;
            break;
        case NZ_LED_MODE_SCAN:
            if ((elapsed_milliseconds % NZ_LED_SCAN_PERIOD_MILLISECONDS) <
                NZ_LED_SCAN_ON_MILLISECONDS) {
                color.red = 255u;
                color.green = (uint8_t) NZ_LED_SCAN_GREEN;
            }
            break;
        case NZ_LED_MODE_ATTACK:
            if ((elapsed_milliseconds % NZ_LED_ATTACK_PERIOD_MILLISECONDS) <
                NZ_LED_ATTACK_ON_MILLISECONDS) {
                color.red = 255u;
            }
            break;
        case NZ_LED_MODE_ERROR:
            color.red = 255u;
            break;
        case NZ_LED_MODE_OFF:
        default:
            break;
    }

    return color;
}

static void nz_led_build_pixels(uint32_t current_time_milliseconds) {
    const uint32_t elapsed_milliseconds = current_time_milliseconds - s_mode_start_milliseconds;
    const nz_led_color_t color = nz_led_mode_color(s_mode, elapsed_milliseconds);
    const uint8_t green = nz_led_scale_brightness(color.green);
    const uint8_t red = nz_led_scale_brightness(color.red);
    const uint8_t blue = nz_led_scale_brightness(color.blue);

    for (size_t pixel_index = 0u; pixel_index < (size_t) NZ_STATUS_LED_COUNT; ++pixel_index) {
        const size_t offset = pixel_index * NZ_LED_BYTES_PER_PIXEL;

        s_pixel_bytes[offset] = green;
        s_pixel_bytes[offset + 1u] = red;
        s_pixel_bytes[offset + 2u] = blue;
    }
}

static void nz_led_build_symbols(void) {
    size_t symbol_index = 0u;

    for (size_t pixel_index = 0u; pixel_index < (size_t) NZ_STATUS_LED_COUNT; ++pixel_index) {
        const size_t pixel_offset = pixel_index * NZ_LED_BYTES_PER_PIXEL;

        for (size_t byte_index = 0u; byte_index < NZ_LED_BYTES_PER_PIXEL; ++byte_index) {
            const uint8_t byte = s_pixel_bytes[pixel_offset + byte_index];

            for (size_t bit_index = 0u; bit_index < NZ_LED_SYMBOLS_PER_BYTE; ++bit_index) {
                const uint8_t bit_mask = (uint8_t) (0x80u >> bit_index);

                s_symbols[symbol_index] = (byte & bit_mask) != 0u ? s_one_symbol : s_zero_symbol;
                ++symbol_index;
            }
        }
    }

    s_symbols[symbol_index] = s_reset_symbol;
}

static void nz_led_refresh(uint32_t current_time_milliseconds) {
    esp_err_t result;

    s_last_refresh_milliseconds = current_time_milliseconds;
    s_has_refresh = true;
    nz_led_build_pixels(current_time_milliseconds);

    if (s_has_transmitted_pixels &&
        memcmp(s_pixel_bytes, s_transmitted_pixel_bytes, sizeof(s_pixel_bytes)) == 0) {
        return;
    }

    result = rmt_tx_wait_all_done(s_channel, NZ_LED_TRANSMIT_TIMEOUT_MILLISECONDS);
    if (result != ESP_OK) {
        s_has_transmitted_pixels = false;
        ESP_LOGW(TAG, "LED channel busy: %s", esp_err_to_name(result));
        return;
    }

    nz_led_build_symbols();
    result =
        rmt_transmit(s_channel, s_encoder, s_symbols, sizeof(s_symbols), &s_transmit_configuration);
    if (result != ESP_OK) {
        ESP_LOGE(TAG, "LED frame queueing failed: %s", esp_err_to_name(result));
        return;
    }

    result = rmt_tx_wait_all_done(s_channel, NZ_LED_TRANSMIT_TIMEOUT_MILLISECONDS);
    if (result != ESP_OK) {
        s_has_transmitted_pixels = false;
        ESP_LOGW(TAG, "LED frame transmission did not finish: %s", esp_err_to_name(result));
        return;
    }

    memcpy(s_transmitted_pixel_bytes, s_pixel_bytes, sizeof(s_transmitted_pixel_bytes));
    s_has_transmitted_pixels = true;
}

void nz_led_init(void) {
    rmt_tx_channel_config_t channel_configuration = {
        .gpio_num = (gpio_num_t) NZ_STATUS_LED_GPIO,
        .clk_src = RMT_CLK_SRC_DEFAULT,
        .resolution_hz = NZ_LED_RESOLUTION_HZ,
        .mem_block_symbols = NZ_LED_MEMORY_BLOCK_SYMBOLS,
        .trans_queue_depth = 1,
    };
    esp_err_t result;

    if (s_initialized) {
        return;
    }

    result = rmt_new_tx_channel(&channel_configuration, &s_channel);
    if (result != ESP_OK) {
        s_channel = NULL;
        ESP_LOGE(TAG, "LED channel creation failed: %s", esp_err_to_name(result));
        return;
    }

    result = rmt_new_copy_encoder(&s_copy_encoder_configuration, &s_encoder);
    if (result != ESP_OK) {
        s_encoder = NULL;
        ESP_LOGE(TAG, "LED encoder creation failed: %s", esp_err_to_name(result));
        (void) rmt_del_channel(s_channel);
        s_channel = NULL;
        return;
    }

    result = rmt_enable(s_channel);
    if (result != ESP_OK) {
        ESP_LOGE(TAG, "LED channel enable failed: %s", esp_err_to_name(result));
        (void) rmt_del_encoder(s_encoder);
        s_encoder = NULL;
        (void) rmt_del_channel(s_channel);
        s_channel = NULL;
        return;
    }

    s_initialized = true;
    s_has_transmitted_pixels = false;
    s_has_refresh = false;
    s_mode_start_milliseconds = s_last_tick_milliseconds;
    nz_led_refresh(s_last_tick_milliseconds);
}

void nz_led_set_mode(nz_led_mode_t mode) {
    switch (mode) {
        case NZ_LED_MODE_OFF:
        case NZ_LED_MODE_IDLE:
        case NZ_LED_MODE_SCAN:
        case NZ_LED_MODE_ATTACK:
        case NZ_LED_MODE_ERROR:
            break;
        default:
            ESP_LOGW(TAG, "Ignoring unknown LED mode: %d", (int) mode);
            return;
    }

    if (mode == s_mode) {
        return;
    }

    s_mode = mode;
    s_mode_start_milliseconds = s_last_tick_milliseconds;
    if (s_initialized) {
        nz_led_refresh(s_mode_start_milliseconds);
    }
}

void nz_led_tick(uint32_t current_time_milliseconds) {
    s_last_tick_milliseconds = current_time_milliseconds;

    if (!s_initialized) {
        return;
    }

    if (s_has_refresh && (uint32_t) (current_time_milliseconds - s_last_refresh_milliseconds) <
                             NZ_LED_REFRESH_INTERVAL_MILLISECONDS) {
        return;
    }

    nz_led_refresh(current_time_milliseconds);
}

#else

void nz_led_init(void) {
}

void nz_led_set_mode(nz_led_mode_t mode) {
    (void) mode;
}

void nz_led_tick(uint32_t current_time_milliseconds) {
    (void) current_time_milliseconds;
}

#endif
