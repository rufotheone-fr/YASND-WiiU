#ifndef YASND_PROGRESS_UI_H
#define YASND_PROGRESS_UI_H

#include <stdint.h>
#include "yasnd_progress.h"
#include "yasnd_metrics.h"

/* Initialize the backup progress screen. */
void yasnd_progress_ui_init(void);

/* Update the displayed backup statistics. */
void yasnd_progress_ui_update(
    const yasnd_progress_t *progress,
    uint32_t fallback_blocks,
    uint32_t unreadable_sectors
);


void yasnd_progress_ui_update_metrics(
    const yasnd_metrics_t *metrics
);


typedef enum {
    YASND_UI_RUNNING = 0,
    YASND_UI_FINALIZING,
    YASND_UI_SUCCESS,
    YASND_UI_FAILED
} yasnd_ui_state_t;

void yasnd_progress_ui_set_state(
    yasnd_ui_state_t state
);

/*
 * Reserved message area:
 * line 1: additional information or error details
 * line 2: user instructions
 *
 * NULL or empty text clears the corresponding line.
 */
void yasnd_progress_ui_set_message(
    const char *text,
    uint32_t color
);

void yasnd_progress_ui_set_instruction(
    const char *text,
    uint32_t color
);

void yasnd_progress_ui_clear_messages(void);

#endif
