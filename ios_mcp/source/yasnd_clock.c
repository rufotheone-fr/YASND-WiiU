#include "yasnd_clock.h"

void yasnd_clock_init(
    yasnd_clock_t *clock,
    uint32_t ticks
)
{
    clock->previous_ticks = ticks;
    clock->elapsed_ticks = 0;
}

void yasnd_clock_update(
    yasnd_clock_t *clock,
    uint32_t ticks
)
{
    uint32_t delta = ticks - clock->previous_ticks;

    clock->elapsed_ticks += (uint64_t)delta;
    clock->previous_ticks = ticks;
}

uint64_t yasnd_clock_elapsed_ticks(
    const yasnd_clock_t *clock
)
{
    return clock->elapsed_ticks;
}

uint64_t yasnd_clock_elapsed_ms(
    const yasnd_clock_t *clock
)
{
    uint64_t seconds =
        clock->elapsed_ticks / YASND_TIMER_HZ;

    uint64_t remainder =
        clock->elapsed_ticks % YASND_TIMER_HZ;

    return seconds * 1000ULL +
        (remainder * 1000ULL) / YASND_TIMER_HZ;
}
