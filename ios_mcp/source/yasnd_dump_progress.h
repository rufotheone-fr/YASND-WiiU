#ifndef YASND_DUMP_PROGRESS_H
#define YASND_DUMP_PROGRESS_H

#include <stdint.h>
#include "yasnd_clock.h"
#include "yasnd_progress_ui.h"

typedef struct {
    yasnd_clock_t clock;
    uint64_t total_bytes;
    uint64_t last_refresh_ms;
    uint64_t last_written_bytes;
    uint32_t last_fallback_blocks;
    uint32_t last_unreadable_sectors;
    yasnd_ui_state_t state;
} yasnd_dump_progress_t;

int yasnd_dump_progress_begin(
    yasnd_dump_progress_t *ctx,
    uint64_t total_bytes
);

int yasnd_dump_progress_tick(
    yasnd_dump_progress_t *ctx,
    uint64_t written_bytes,
    uint32_t fallback_blocks,
    uint32_t unreadable_sectors,
    int force
);

int yasnd_dump_progress_state(
    yasnd_dump_progress_t *ctx,
    uint64_t written_bytes,
    uint32_t fallback_blocks,
    uint32_t unreadable_sectors,
    yasnd_ui_state_t state
);

#endif
