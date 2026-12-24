#ifndef NZ_LOG_RING_H
#define NZ_LOG_RING_H

#include <stddef.h>
#include <stdint.h>

#define NZ_LOG_RING_CAPACITY 128u
#define NZ_LOG_LINE_MAX_LENGTH 255u

typedef struct {
    uint32_t sequence;
    char text[NZ_LOG_LINE_MAX_LENGTH + 1u];
} nz_log_line_t;

typedef struct {
    nz_log_line_t lines[NZ_LOG_RING_CAPACITY];
    size_t start_index;
    size_t line_count;
    uint32_t next_sequence;
} nz_log_ring_t;

void nz_log_ring_init(nz_log_ring_t *ring);
void nz_log_ring_push(nz_log_ring_t *ring, const char *text);
size_t nz_log_ring_count(const nz_log_ring_t *ring);
const nz_log_line_t *nz_log_ring_at(const nz_log_ring_t *ring, size_t index);

#endif
