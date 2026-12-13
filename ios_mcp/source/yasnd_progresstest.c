#ifdef YASND_SELFTEST

#include "yasnd_progresstest.h"
#include "yasnd_progress_ui.h"
#include "yasnd_progress.h"
#include "yasnd_metrics.h"
#include "gfx.h"
#include "menu.h"
#include "utils.h"
#include "imports.h"

#include <stdint.h>
#include <unistd.h>

#define TEST_MLC_BYTES 31205621760ULL

typedef struct {
    const char *name;
    uint64_t written;
    uint64_t elapsed_ms;
    uint32_t fallback_blocks;
    uint32_t unreadable_sectors;
    yasnd_ui_state_t state;
} progress_test_case_t;

static const progress_test_case_t cases[] = {
    {
        "Startup",
        0,
        0,
        0, 0,
        YASND_UI_RUNNING
    },
    {
        "Early progress",
        33554432ULL,
        6000ULL,
        0, 0,
        YASND_UI_RUNNING
    },
    {
        "Normal progress",
        TEST_MLC_BYTES / 2,
        2340000ULL,
        0, 0,
        YASND_UI_RUNNING
    },
    {
        "Recovered blocks",
        TEST_MLC_BYTES * 3 / 4,
        3600000ULL,
        7, 0,
        YASND_UI_RUNNING
    },
    {
        "Finalizing",
        TEST_MLC_BYTES,
        4680000ULL,
        7, 0,
        YASND_UI_FINALIZING
    },
    {
        "Successful backup",
        TEST_MLC_BYTES,
        4682000ULL,
        7, 0,
        YASND_UI_SUCCESS
    },
    {
        "Read failure",
        20034011136ULL,
        2988000ULL,
        8, 1,
        YASND_UI_FAILED
    },
    {
        "Synchronization failure",
        TEST_MLC_BYTES,
        4682000ULL,
        7, 0,
        YASND_UI_FAILED
    }
};

static void release_buttons(void)
{
    uint8_t flag = 0;

    do {
        SMC_ReadSystemEventFlag(&flag);
        usleep(10000);
    } while (flag & (
        SYSTEM_EVENT_FLAG_POWER_BUTTON |
        SYSTEM_EVENT_FLAG_EJECT_BUTTON
    ));
}

static void next_screen(void)
{
    uint8_t flag = 0;

    release_buttons();

    do {
        SMC_ReadSystemEventFlag(&flag);
        usleep(10000);
    } while (!(flag & (
        SYSTEM_EVENT_FLAG_POWER_BUTTON |
        SYSTEM_EVENT_FLAG_EJECT_BUTTON
    )));

    release_buttons();
}

void option_ProgressSelfTest(void)
{
    const unsigned int count =
        sizeof(cases) / sizeof(cases[0]);

    yasnd_progress_t progress;
    yasnd_metrics_t metrics;

    release_buttons();

    yasnd_progress_ui_init();

    for (unsigned int i = 0; i < count; i++) {

        const progress_test_case_t *test =
            &cases[i];

        int progress_result =
            yasnd_progress_calculate(
                TEST_MLC_BYTES,
                test->written,
                &progress
            );

        int metrics_result =
            yasnd_metrics_calculate(
                TEST_MLC_BYTES,
                test->written,
                test->elapsed_ms,
                &metrics
            );

        if (progress_result != 0 ||
            metrics_result != 0) {

            gfx_clear(COLOR_BACKGROUND);
            drawTopBar("Progress Self-Test");

            gfx_set_font_color(COLOR_ERROR);

            gfx_print(
                24, 80, 0,
                "SELF-TEST CALCULATION FAILED"
            );

            waitButtonInput();
            release_buttons();
            return;
        }

        yasnd_progress_ui_update(
            &progress,
            test->fallback_blocks,
            test->unreadable_sectors
        );

        yasnd_progress_ui_update_metrics(
            &metrics
        );

        yasnd_progress_ui_set_state(
            test->state
        );

        /*
         * Reserved diagnostic area.
         * Even dimensions for TV scaling.
         */

        gfx_draw_rect_filled(
            16, 384, SCREEN_WIDTH - 32,
            40, COLOR_BACKGROUND
        );

        gfx_set_font_color(COLOR_PRIMARY);

        gfx_printf(
            24, 386, 0,
            "SIMULATION %u/%u - %s",
            i + 1,
            count,
            test->name
        );

        gfx_print(
            24, 406, 0,
            i + 1 < count
                ? "POWER / EJECT: Next scenario"
                : "POWER / EJECT: Return to menu"
        );

        next_screen();
    }

    gfx_set_font_color(COLOR_PRIMARY);
}

#endif
