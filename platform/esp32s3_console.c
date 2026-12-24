#include "esp32s3.h"

#include <driver/uart.h>
#include <string.h>

static uart_port_t nz_esp32s3_console_port(void) {
    return (uart_port_t) NZ_CONSOLE_UART_PORT;
}

static void nz_esp32s3_console_write(void *user, const char *data, size_t length) {
    (void) user;

    if (data == NULL || length == 0) {
        return;
    }

    (void) uart_write_bytes(nz_esp32s3_console_port(), data, (uint32_t) length);
}

nz_result_t nz_esp32s3_console_init(nz_control_transport_t *transport) {
    uart_port_t port = nz_esp32s3_console_port();
    uart_config_t config;
    esp_err_t result;

    if (transport == NULL) {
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

    result = uart_driver_install(port, 1024, 1024, 0, NULL, 0);
    if (result != ESP_OK) {
        return NZ_ERR_BACKEND;
    }

    result = uart_param_config(port, &config);
    if (result == ESP_OK) {
        result = uart_set_pin(port,
                              NZ_CONSOLE_UART_TRANSMIT_GPIO,
                              NZ_CONSOLE_UART_RECEIVE_GPIO,
                              UART_PIN_NO_CHANGE,
                              UART_PIN_NO_CHANGE);
    }
    if (result != ESP_OK) {
        (void) uart_driver_delete(port);
        return NZ_ERR_BACKEND;
    }

    (void) uart_flush_input(port);
    transport->write = nz_esp32s3_console_write;
    transport->user = NULL;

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
