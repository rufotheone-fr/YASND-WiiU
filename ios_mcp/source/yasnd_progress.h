#ifndef YASND_PROGRESS_H
#define YASND_PROGRESS_H

#include <stdint.h>

#define YASND_PART_SIZE (1ULL << 31)
#define YASND_MIB       (1ULL << 20)
#define YASND_GIB       (1ULL << 30)

#define YASND_PROGRESS_MAX_BYTES (UINT64_MAX / 1000ULL)

typedef struct {
    uint64_t total_bytes;
    uint64_t written_bytes;
    uint64_t remaining_bytes;

    uint32_t percent_tenths;

    uint64_t total_parts;
    uint64_t started_parts;

    uint64_t written_mib;
    uint64_t total_mib;

    uint64_t written_gib_hundredths;
    uint64_t total_gib_hundredths;
    uint64_t remaining_gib_hundredths;
} yasnd_progress_t;

/*
 * Returns 0 on success, -1 on invalid input.
 * Output is unchanged on invalid input.
 *
 * Percentages and displayed volumes are truncated.
 * Started parts are not necessarily verified parts.
 */
int yasnd_progress_calculate(
    uint64_t total_bytes,
    uint64_t written_bytes,
    yasnd_progress_t *out
);

/*
 * Returns a filled width between zero and width.
 * Values above 1000 are clamped to 1000.
 */
uint32_t yasnd_progress_bar_width(
    uint32_t percent_tenths,
    uint32_t width
);

#endif
