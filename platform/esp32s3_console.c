#include "esp32s3.h"

#include <driver/uart.h>
#include <string.h>

static uart_port_t nz_esp32s3_console_port(void) {
    return (uart_port_t) NZ_CONSOLE_UART_PORT;
}

static void nz_esp32s3_console_write(void *user, const char *data, size_t len) {
    (void) user;
    if (data == NULL || len == 0) {
        return;
    }
    (void) uart_write_bytes(nz_esp32s3_console_port(), data, (uint32_t) len);
}

nz_result_t nz_esp32s3_console_init(nz_control_io_t *io) {
    uart_port_t port = nz_esp32s3_console_port();
    uart_config_t config;
    esp_err_t ret;

    if (io == NULL) {
        return NZ_ERR_INVALID_ARG;
    }
    if (port < UART_NUM_0 || port >= UART_NUM_MAX) {
        return NZ_ERR_INVALID_ARG;
    }

    memset(&config, 0, sizeof(config));
    config.baud_rate = NZ_CONSOLE_UART_BAUD;
    config.data_bits = UART_DATA_8_BITS;
    config.parity = UART_PARITY_DISABLE;
    config.stop_bits = UART_STOP_BITS_1;
    config.flow_ctrl = UART_HW_FLOWCTRL_DISABLE;
    config.source_clk = UART_SCLK_DEFAULT;

    ret = uart_driver_install(port, 1024, 1024, 0, NULL, 0);
    if (ret != ESP_OK) {
        return NZ_ERR_BACKEND;
    }
    ret = uart_param_config(port, &config);
    if (ret == ESP_OK) {
        ret = uart_set_pin(port,
                           NZ_CONSOLE_UART_TX_GPIO,
                           NZ_CONSOLE_UART_RX_GPIO,
                           UART_PIN_NO_CHANGE,
                           UART_PIN_NO_CHANGE);
    }
    if (ret != ESP_OK) {
        (void) uart_driver_delete(port);
        return NZ_ERR_BACKEND;
    }
    (void) uart_flush_input(port);
    io->write = nz_esp32s3_console_write;
    io->user = NULL;
    return NZ_OK;
}

size_t nz_esp32s3_console_read(uint8_t *buffer, size_t capacity) {
    int count;

    if (buffer == NULL || capacity == 0) {
        return 0;
    }
    count = uart_read_bytes(nz_esp32s3_console_port(), buffer, (uint32_t) capacity, 0);
    return count > 0 ? (size_t) count : 0;
}
