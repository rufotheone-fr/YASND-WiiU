#ifdef YASND_SELFTEST

#include "yasnd_clocktest.h"
#include "gfx.h"
#include "menu.h"
#include "utils.h"
#include "imports.h"

#include <stdint.h>
#include <unistd.h>

#define YASND_LT_TIMER 0x0D800010U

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

static uint32_t measure_ticks(uint32_t seconds)
{
    uint32_t start = kernRead32(YASND_LT_TIMER);

    usleep(seconds * 1000000U);

    uint32_t end = kernRead32(YASND_LT_TIMER);

    return end - start;
}

void option_ClockSelfTest(void)
{
    release_buttons();

    gfx_clear(COLOR_BACKGROUND);
    drawTopBar("YASND-WiiU - Clock Self-Test");

    gfx_set_font_color(COLOR_PRIMARY);

    gfx_print(24, 44, 0, "Register: 0D800010");

    gfx_print(24, 84, 0, "Test 1: 1 second");
    uint32_t ticks1 = measure_ticks(1);

    gfx_printf(
        24, 104, 0,
        "Measured ticks: %u",
        (unsigned int)ticks1
    );

    gfx_print(24, 144, 0, "Test 2: 5 seconds");
    uint32_t ticks5 = measure_ticks(5);

    gfx_printf(
        24, 164, 0,
        "Measured ticks: %u",
        (unsigned int)ticks5
    );

    gfx_print(24, 204, 0, "Test 3: 10 seconds");
    uint32_t ticks10 = measure_ticks(10);

    gfx_printf(
        24, 224, 0,
        "Measured ticks: %u",
        (unsigned int)ticks10
    );

    gfx_printf(
        24, 274, 0,
        "Frequency 1s:  %u Hz",
        (unsigned int)ticks1
    );

    gfx_printf(
        24, 294, 0,
        "Frequency 5s:  %u Hz",
        (unsigned int)(ticks5 / 5U)
    );

    gfx_printf(
        24, 314, 0,
        "Frequency 10s: %u Hz",
        (unsigned int)(ticks10 / 10U)
    );

    gfx_set_font_color(COLOR_SECONDARY);

    gfx_print(
        24, 374, 0,
        "Clock measurement completed."
    );

    gfx_set_font_color(COLOR_PRIMARY);

    gfx_print(
        24, 414, 0,
        "Press POWER or EJECT to return."
    );

    waitButtonInput();
    release_buttons();
}

#endif /* YASND_SELFTEST */
