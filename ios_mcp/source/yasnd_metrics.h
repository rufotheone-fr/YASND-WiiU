#ifndef YASND_METRICS_H
#define YASND_METRICS_H

#include <stdint.h>

#define YASND_SPEED_MIN_MS 1000ULL
#define YASND_ETA_MIN_MS   5000ULL

#define YASND_METRICS_MAX_BYTES \
    (UINT64_MAX / 100000ULL)

typedef struct {
    uint64_t elapsed_seconds;
    uint64_t speed_mib_hundredths;
    uint64_t eta_seconds;

    uint8_t speed_valid;
    uint8_t eta_valid;
} yasnd_metrics_t;

int yasnd_metrics_calculate(
    uint64_t total_bytes,
    uint64_t written_bytes,
    uint64_t elapsed_ms,
    yasnd_metrics_t *out
);

#endif
