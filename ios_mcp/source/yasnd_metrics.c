#include "yasnd_metrics.h"

#define MIB (1ULL << 20)

int yasnd_metrics_calculate(
    uint64_t total_bytes,
    uint64_t written_bytes,
    uint64_t elapsed_ms,
    yasnd_metrics_t *out
)
{
    if (!out ||
        total_bytes == 0 ||
        total_bytes > YASND_METRICS_MAX_BYTES ||
        written_bytes > total_bytes) {
        return -1;
    }

    out->elapsed_seconds = elapsed_ms / 1000ULL;
    out->speed_mib_hundredths = 0;
    out->eta_seconds = 0;
    out->speed_valid = 0;
    out->eta_valid = 0;

    /*
     * Average speed in hundredths of MiB/s.
     * Sequential integer divisions avoid
     * overflowing the denominator.
     */

    if (elapsed_ms >= YASND_SPEED_MIN_MS &&
        written_bytes > 0) {

        out->speed_mib_hundredths =
            ((written_bytes * 100000ULL)
                / elapsed_ms) / MIB;

        out->speed_valid = 1;
    }

    /*
     * No data remaining does not imply
     * successful finalization.
     */

    if (written_bytes == total_bytes) {
        out->eta_valid = 1;
        return 0;
    }

    if (elapsed_ms < YASND_ETA_MIN_MS ||
        written_bytes == 0) {
        return 0;
    }

    uint64_t remaining =
        total_bytes - written_bytes;

    /*
     * Guard the multiplication used by ETA.
     * Leave ETA unavailable on overflow.
     */

    if (elapsed_ms > UINT64_MAX / remaining) {
        return 0;
    }

    uint64_t numerator =
        remaining * elapsed_ms;

    uint64_t denominator =
        written_bytes * 1000ULL;

    /*
     * Round upwards without adding
     * denominator to numerator.
     */

    out->eta_seconds =
        numerator / denominator;

    if (numerator % denominator) {
        out->eta_seconds++;
    }

    out->eta_valid = 1;

    return 0;
}
