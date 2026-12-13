#include "yasnd_progress.h"

static uint64_t part_count(uint64_t bytes)
{
    return bytes / YASND_PART_SIZE
        + (bytes % YASND_PART_SIZE != 0);
}

int yasnd_progress_calculate(
    uint64_t total_bytes,
    uint64_t written_bytes,
    yasnd_progress_t *out
)
{
    if (!out ||
        total_bytes == 0 ||
        total_bytes > YASND_PROGRESS_MAX_BYTES ||
        written_bytes > total_bytes)
        return -1;

    out->total_bytes = total_bytes;
    out->written_bytes = written_bytes;

    out->remaining_bytes =
        total_bytes - written_bytes;

    out->percent_tenths =
        (uint32_t)(
            written_bytes * 1000ULL / total_bytes
        );

    out->total_parts = part_count(total_bytes);

    out->started_parts = part_count(written_bytes);

    out->written_mib =
        written_bytes / YASND_MIB;

    out->total_mib =
        total_bytes / YASND_MIB;

    out->written_gib_hundredths =
        written_bytes * 100ULL / YASND_GIB;

    out->total_gib_hundredths =
        total_bytes * 100ULL / YASND_GIB;

    out->remaining_gib_hundredths =
        out->remaining_bytes * 100ULL / YASND_GIB;

    return 0;
}

uint32_t yasnd_progress_bar_width(
    uint32_t percent_tenths,
    uint32_t width
)
{
    if (percent_tenths > 1000)
        percent_tenths = 1000;

    return (uint32_t)(
        (uint64_t)percent_tenths * width / 1000ULL
    );
}
