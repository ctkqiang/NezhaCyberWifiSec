#include "test_support.h"

#include "nz_log_ring.h"

#include <limits.h>
#include <string.h>

static void test_log_ring_basics(void) {
    nz_log_ring_t ring;

    nz_log_ring_init(NULL);
    NZ_CHECK_EQ_INT(nz_log_ring_count(NULL), 0);
    NZ_CHECK(nz_log_ring_at(NULL, 0) == NULL);

    nz_log_ring_init(&ring);
    NZ_CHECK_EQ_INT(nz_log_ring_count(&ring), 0);
    NZ_CHECK(nz_log_ring_at(&ring, 0) == NULL);
    nz_log_ring_push(NULL, "ignored");

    nz_log_ring_push(&ring, "first");
    nz_log_ring_push(&ring, "second");
    nz_log_ring_push(&ring, "third");
    NZ_CHECK_EQ_INT(nz_log_ring_count(&ring), 3);
    NZ_CHECK(strcmp(nz_log_ring_at(&ring, 0)->text, "first") == 0);
    NZ_CHECK(strcmp(nz_log_ring_at(&ring, 1)->text, "second") == 0);
    NZ_CHECK(strcmp(nz_log_ring_at(&ring, 2)->text, "third") == 0);
    NZ_CHECK_EQ_INT(nz_log_ring_at(&ring, 0)->sequence, 1);
    NZ_CHECK_EQ_INT(nz_log_ring_at(&ring, 1)->sequence, 2);
    NZ_CHECK_EQ_INT(nz_log_ring_at(&ring, 2)->sequence, 3);
    NZ_CHECK(nz_log_ring_at(&ring, 3) == NULL);
    NZ_CHECK_EQ_INT(ring.next_sequence, 4);
}

static void test_log_ring_wrap_and_truncation(void) {
    nz_log_ring_t ring;
    char line[64];
    char long_line[NZ_LOG_LINE_MAX_LENGTH + 32u];

    nz_log_ring_init(&ring);
    for (size_t index = 0; index < NZ_LOG_RING_CAPACITY + 5u; ++index) {
        (void) snprintf(line, sizeof(line), "line %lu", (unsigned long) index);
        nz_log_ring_push(&ring, line);
    }
    NZ_CHECK_EQ_INT(nz_log_ring_count(&ring), NZ_LOG_RING_CAPACITY);
    NZ_CHECK(strcmp(nz_log_ring_at(&ring, 0)->text, "line 5") == 0);
    NZ_CHECK(strcmp(nz_log_ring_at(&ring, NZ_LOG_RING_CAPACITY - 1u)->text, "line 132") == 0);
    NZ_CHECK_EQ_INT(nz_log_ring_at(&ring, 0)->sequence, 6);
    NZ_CHECK_EQ_INT(nz_log_ring_at(&ring, NZ_LOG_RING_CAPACITY - 1u)->sequence, 133);

    memset(long_line, 'x', sizeof(long_line) - 1u);
    long_line[sizeof(long_line) - 1u] = '\0';
    nz_log_ring_push(&ring, long_line);
    NZ_CHECK_EQ_INT(strlen(nz_log_ring_at(&ring, NZ_LOG_RING_CAPACITY - 1u)->text),
                    NZ_LOG_LINE_MAX_LENGTH);
    NZ_CHECK_EQ_INT(nz_log_ring_at(&ring, NZ_LOG_RING_CAPACITY - 1u)->text[NZ_LOG_LINE_MAX_LENGTH],
                    0);

    ring.next_sequence = UINT32_MAX;
    nz_log_ring_push(&ring, "wrap");
    NZ_CHECK_EQ_INT(ring.next_sequence, 1);
    nz_log_ring_push(&ring, "after wrap");
    NZ_CHECK_EQ_INT(nz_log_ring_at(&ring, NZ_LOG_RING_CAPACITY - 1u)->sequence, 1);
}

void nz_test_log_ring(void) {
    test_log_ring_basics();
    test_log_ring_wrap_and_truncation();
}
