#include "esp32s3_log_stream.h"

#include "nz_log_ring.h"

#include <esp_log.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NZ_LOG_STREAM_CLIENT_CAPACITY 8u
#define NZ_LOG_STREAM_SOCKET_CAPACITY 8u
#define NZ_LOG_STREAM_BATCH_SIZE 4096u
#define NZ_LOG_STREAM_INTERVAL_MILLISECONDS 200u
#define NZ_LOG_STREAM_TASK_STACK_SIZE 8192u
#define NZ_LOG_STREAM_TASK_PRIORITY 4u

typedef struct {
    int socket;
    uint32_t next_sequence;
    bool in_use;
} nz_log_stream_client_t;

static const char *TAG = "NezhaLog";
static nz_log_ring_t s_log_ring;
static portMUX_TYPE s_log_ring_lock = portMUX_INITIALIZER_UNLOCKED;
static vprintf_like_t s_previous_log_output;
static bool s_log_capture_installed;
static httpd_handle_t s_log_server;
static TaskHandle_t s_log_task;
static nz_log_stream_client_t s_log_clients[NZ_LOG_STREAM_CLIENT_CAPACITY];

static void nz_log_stream_send_complete(esp_err_t error, int socket, void *argument) {
    (void) error;
    (void) socket;
    free(argument);
}

static bool nz_log_stream_utf8_sequence(const unsigned char *text,
                                        size_t available,
                                        size_t *sequence_length) {
    unsigned char lead = text[0];
    unsigned int codepoint;
    unsigned int minimum;
    size_t length;

    if (lead < 0x80u) {
        *sequence_length = 1u;
        return true;
    }
    if ((lead & 0xe0u) == 0xc0u) {
        length = 2u;
        codepoint = lead & 0x1fu;
        minimum = 0x80u;
    } else if ((lead & 0xf0u) == 0xe0u) {
        length = 3u;
        codepoint = lead & 0x0fu;
        minimum = 0x800u;
    } else if ((lead & 0xf8u) == 0xf0u) {
        length = 4u;
        codepoint = lead & 0x07u;
        minimum = 0x10000u;
    } else {
        return false;
    }
    if (available < length) {
        return false;
    }
    for (size_t index = 1u; index < length; ++index) {
        if ((text[index] & 0xc0u) != 0x80u) {
            return false;
        }
        codepoint = (codepoint << 6u) | (unsigned int) (text[index] & 0x3fu);
    }
    if (codepoint < minimum || codepoint > 0x10ffffu ||
        (codepoint >= 0xd800u && codepoint <= 0xdfffu)) {
        return false;
    }
    *sequence_length = length;
    return true;
}

static void nz_log_stream_sanitize_line(char *line) {
    size_t length = strlen(line);
    size_t read_index = 0;
    size_t write_index = 0;

    while (read_index < length) {
        unsigned char character = (unsigned char) line[read_index];
        size_t sequence_length = 0;

        if (character < 0x80u) {
            if (character >= 0x20u || character == '\t') {
                line[write_index] = (char) character;
            } else {
                line[write_index] = ' ';
            }
            write_index += 1u;
            read_index += 1u;
        } else if (nz_log_stream_utf8_sequence((const unsigned char *) line + read_index,
                                               length - read_index,
                                               &sequence_length)) {
            memcpy(line + write_index, line + read_index, sequence_length);
            write_index += sequence_length;
            read_index += sequence_length;
        } else {
            line[write_index] = '?';
            write_index += 1u;
            read_index += 1u;
        }
    }
    line[write_index] = '\0';
}

static int nz_log_stream_capture(const char *format, va_list arguments) {
    char line[NZ_LOG_LINE_MAX_LENGTH + 1u];
    va_list copied_arguments;
    int written;
    size_t length;

    va_copy(copied_arguments, arguments);
    written = vsnprintf(line, sizeof(line), format, copied_arguments);
    va_end(copied_arguments);
    if (written < 0) {
        line[0] = '\0';
    }

    length = strlen(line);
    while (length > 0u && (line[length - 1u] == '\n' || line[length - 1u] == '\r')) {
        line[length - 1u] = '\0';
        --length;
    }
    if (length > 0u) {
        nz_log_stream_sanitize_line(line);
        length = strlen(line);
    }
    if (length > 0u) {
        portENTER_CRITICAL(&s_log_ring_lock);
        nz_log_ring_push(&s_log_ring, line);
        portEXIT_CRITICAL(&s_log_ring_lock);
    }

    if (s_previous_log_output != NULL) {
        return s_previous_log_output(format, arguments);
    }
    return written < 0 ? 0 : written;
}

static void nz_log_stream_send_pending(nz_log_stream_client_t *client) {
    char batch[NZ_LOG_STREAM_BATCH_SIZE];
    size_t batch_length = 0;
    size_t line_count;
    uint32_t last_sequence = 0;
    bool has_line = false;
    uint8_t *payload;
    httpd_ws_frame_t frame;
    esp_err_t result;

    portENTER_CRITICAL(&s_log_ring_lock);
    line_count = nz_log_ring_count(&s_log_ring);
    for (size_t index = 0; index < line_count; ++index) {
        const nz_log_line_t *line = nz_log_ring_at(&s_log_ring, index);
        size_t line_length;

        if (line == NULL) {
            break;
        }
        if (line->sequence < client->next_sequence) {
            continue;
        }
        line_length = strlen(line->text);
        if (batch_length + line_length + 1u > sizeof(batch)) {
            break;
        }
        memcpy(batch + batch_length, line->text, line_length);
        batch[batch_length + line_length] = '\n';
        batch_length += line_length + 1u;
        last_sequence = line->sequence;
        has_line = true;
    }
    portEXIT_CRITICAL(&s_log_ring_lock);

    if (!has_line) {
        return;
    }
    payload = (uint8_t *) malloc(batch_length);
    if (payload == NULL) {
        return;
    }
    memcpy(payload, batch, batch_length);
    memset(&frame, 0, sizeof(frame));
    frame.final = true;
    frame.type = HTTPD_WS_TYPE_TEXT;
    frame.payload = payload;
    frame.len = batch_length;
    result = httpd_ws_send_data_async(s_log_server,
                                      client->socket,
                                      &frame,
                                      nz_log_stream_send_complete,
                                      payload);
    if (result != ESP_OK) {
        free(payload);
        return;
    }
    client->next_sequence = last_sequence + 1u;
    if (client->next_sequence == 0u) {
        client->next_sequence = 1u;
    }
}

static void nz_log_stream_broadcast(void) {
    int sockets[NZ_LOG_STREAM_SOCKET_CAPACITY];
    size_t socket_count = NZ_LOG_STREAM_SOCKET_CAPACITY;
    bool seen[NZ_LOG_STREAM_CLIENT_CAPACITY] = {false};

    if (s_log_server == NULL ||
        httpd_get_client_list(s_log_server, &socket_count, sockets) != ESP_OK) {
        return;
    }
    if (socket_count > NZ_LOG_STREAM_SOCKET_CAPACITY) {
        socket_count = NZ_LOG_STREAM_SOCKET_CAPACITY;
    }

    for (size_t socket_index = 0; socket_index < socket_count; ++socket_index) {
        int socket = sockets[socket_index];
        size_t client_index;

        if (httpd_ws_get_fd_info(s_log_server, socket) != HTTPD_WS_CLIENT_WEBSOCKET) {
            continue;
        }
        (void) httpd_sess_update_lru_counter(s_log_server, socket);
        for (client_index = 0; client_index < NZ_LOG_STREAM_CLIENT_CAPACITY; ++client_index) {
            if (s_log_clients[client_index].in_use &&
                s_log_clients[client_index].socket == socket) {
                break;
            }
        }
        if (client_index == NZ_LOG_STREAM_CLIENT_CAPACITY) {
            for (client_index = 0; client_index < NZ_LOG_STREAM_CLIENT_CAPACITY; ++client_index) {
                if (!s_log_clients[client_index].in_use) {
                    break;
                }
            }
            if (client_index == NZ_LOG_STREAM_CLIENT_CAPACITY) {
                continue;
            }
            s_log_clients[client_index].socket = socket;
            s_log_clients[client_index].next_sequence = 1u;
            s_log_clients[client_index].in_use = true;
        }
        seen[client_index] = true;
    }

    for (size_t client_index = 0; client_index < NZ_LOG_STREAM_CLIENT_CAPACITY; ++client_index) {
        if (s_log_clients[client_index].in_use && !seen[client_index]) {
            s_log_clients[client_index].in_use = false;
        }
    }
    for (size_t client_index = 0; client_index < NZ_LOG_STREAM_CLIENT_CAPACITY; ++client_index) {
        if (seen[client_index]) {
            nz_log_stream_send_pending(&s_log_clients[client_index]);
        }
    }
}

static void nz_log_stream_task(void *argument) {
    (void) argument;

    for (;;) {
        nz_log_stream_broadcast();
        vTaskDelay(pdMS_TO_TICKS(NZ_LOG_STREAM_INTERVAL_MILLISECONDS));
    }
}

void nz_esp32s3_log_stream_init(void) {
    if (s_log_capture_installed) {
        return;
    }

    nz_log_ring_init(&s_log_ring);
    memset(s_log_clients, 0, sizeof(s_log_clients));
    s_previous_log_output = esp_log_set_vprintf(nz_log_stream_capture);
    s_log_capture_installed = true;
    ESP_LOGI(TAG, "实时日志捕获已启用");
}

void nz_esp32s3_log_stream_attach(httpd_handle_t server) {
    if (server == NULL || s_log_task != NULL) {
        return;
    }

    s_log_server = server;
    if (xTaskCreate(nz_log_stream_task,
                    "nz_log_stream",
                    NZ_LOG_STREAM_TASK_STACK_SIZE,
                    NULL,
                    NZ_LOG_STREAM_TASK_PRIORITY,
                    &s_log_task) != pdPASS) {
        s_log_task = NULL;
        s_log_server = NULL;
        ESP_LOGE(TAG, "实时日志推送任务创建失败");
        return;
    }
    ESP_LOGI(TAG, "实时日志推送已启动");
}
