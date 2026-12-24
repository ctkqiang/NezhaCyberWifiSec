#include "nz_log_ring.h"

#include <string.h>

void nz_log_ring_init(nz_log_ring_t *ring) {
    if (ring == NULL) {
        return;
    }

    memset(ring, 0, sizeof(*ring));
    ring->next_sequence = 1u;
}

void nz_log_ring_push(nz_log_ring_t *ring, const char *text) {
    nz_log_line_t *line;
    size_t text_length;

    if (ring == NULL) {
        return;
    }
    if (text == NULL) {
        text = "";
    }
    if (ring->line_count == NZ_LOG_RING_CAPACITY) {
        ring->start_index = (ring->start_index + 1u) % NZ_LOG_RING_CAPACITY;
        ring->line_count -= 1u;
    }

    line = &ring->lines[(ring->start_index + ring->line_count) % NZ_LOG_RING_CAPACITY];
    line->sequence = ring->next_sequence;
    text_length = strlen(text);
    if (text_length > NZ_LOG_LINE_MAX_LENGTH) {
        text_length = NZ_LOG_LINE_MAX_LENGTH;
    }
    memcpy(line->text, text, text_length);
    line->text[text_length] = '\0';

    ring->line_count += 1u;
    ring->next_sequence += 1u;
    if (ring->next_sequence == 0u) {
        ring->next_sequence = 1u;
    }
}

size_t nz_log_ring_count(const nz_log_ring_t *ring) {
    if (ring == NULL) {
        return 0;
    }
    return ring->line_count;
}

const nz_log_line_t *nz_log_ring_at(const nz_log_ring_t *ring, size_t index) {
    if (ring == NULL || index >= ring->line_count) {
        return NULL;
    }
    return &ring->lines[(ring->start_index + index) % NZ_LOG_RING_CAPACITY];
}
