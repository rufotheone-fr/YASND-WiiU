#ifndef YASND_CLOCK_H
#define YASND_CLOCK_H

#include <stdint.h>

#define YASND_TIMER_HZ 1942400U

typedef struct {
    uint32_t previous_ticks;
    uint64_t elapsed_ticks;
} yasnd_clock_t;

void yasnd_clock_init(
    yasnd_clock_t *clock,
    uint32_t ticks
);

void yasnd_clock_update(
    yasnd_clock_t *clock,
    uint32_t ticks
);

uint64_t yasnd_clock_elapsed_ticks(
    const yasnd_clock_t *clock
);

uint64_t yasnd_clock_elapsed_ms(
    const yasnd_clock_t *clock
);

#endif
