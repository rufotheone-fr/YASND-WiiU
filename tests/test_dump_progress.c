#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#include "yasnd_dump_progress.h"

#define TOTAL 31205621760ULL
#define MIB 1048576ULL

static uint32_t fake_ticks;
static unsigned int checks;
static unsigned int init_calls;
static unsigned int progress_calls;
static unsigned int metrics_calls;
static unsigned int state_calls;

static yasnd_progress_t last_progress;
static yasnd_metrics_t last_metrics;
static yasnd_ui_state_t last_state;
static uint32_t last_fallback;
static uint32_t last_unreadable;

#define CHECK(expr) do { \
    if (!(expr)) { \
        fprintf(stderr, "FAIL line %d: %s\n", \
                __LINE__, #expr); \
        return 1; \
    } \
    checks++; \
} while (0)

/* Simulated hardware timer. */
uint32_t kernRead32(uint32_t address)
{
    assert(address == 0x0D800010U);
    return fake_ticks;
}

static uint64_t fake_tick_remainder;

static void advance_ms(uint64_t ms)
{
    uint64_t numerator =
        ms * YASND_TIMER_HZ + fake_tick_remainder;

    fake_ticks += (uint32_t)(numerator / 1000ULL);

    fake_tick_remainder = numerator % 1000ULL;
}

/* Simulated graphical interface. */
void yasnd_progress_ui_init(void)
{
    init_calls++;
    last_state = YASND_UI_RUNNING;
}

void yasnd_progress_ui_update(
    const yasnd_progress_t *progress,
    uint32_t fallback,
    uint32_t unreadable
)
{
    progress_calls++;
    last_progress = *progress;
    last_fallback = fallback;
    last_unreadable = unreadable;
}

void yasnd_progress_ui_update_metrics(
    const yasnd_metrics_t *metrics
)
{
    metrics_calls++;
    last_metrics = *metrics;
}

void yasnd_progress_ui_set_state(
    yasnd_ui_state_t state
)
{
    state_calls++;
    last_state = state;

    if (state == YASND_UI_FAILED)
        last_metrics.eta_valid = 0;
}

int main(void)
{
    yasnd_dump_progress_t ctx;
    unsigned int before;

    puts("=== INITIALIZATION ===");

    CHECK(yasnd_dump_progress_begin(NULL, TOTAL) == -1);
    CHECK(yasnd_dump_progress_begin(&ctx, 0) == -1);
    CHECK(yasnd_dump_progress_begin(&ctx, UINT64_MAX) == -1);
    CHECK(init_calls == 0);

    CHECK(yasnd_dump_progress_begin(&ctx, TOTAL) == 0);
    CHECK(init_calls == 1);
    CHECK(progress_calls == 1);
    CHECK(metrics_calls == 1);
    CHECK(last_progress.written_bytes == 0);
    CHECK(last_progress.total_bytes == TOTAL);
    CHECK(last_progress.percent_tenths == 0);
    CHECK(last_progress.total_parts == 15);
    CHECK(last_progress.started_parts == 0);
    CHECK(last_metrics.elapsed_seconds == 0);
    CHECK(!last_metrics.speed_valid);
    CHECK(!last_metrics.eta_valid);
    CHECK(last_state == YASND_UI_RUNNING);

    puts("PASS: initialization");

    puts("=== REFRESH THROTTLING ===");

    before = progress_calls;

    advance_ms(999);

    CHECK(yasnd_dump_progress_tick(
        &ctx, MIB, 0, 0, 0) == 0);
    CHECK(progress_calls == before);

    advance_ms(1);

    CHECK(yasnd_dump_progress_tick(
        &ctx, 2 * MIB, 0, 0, 0) == 0);
    CHECK(progress_calls == before + 1);
    CHECK(last_metrics.elapsed_seconds == 1);
    CHECK(last_metrics.speed_valid);
    CHECK(last_metrics.speed_mib_hundredths == 200);
    CHECK(!last_metrics.eta_valid);

    before = progress_calls;

    for (unsigned int i = 0; i < 999; i++) {
        advance_ms(1);

        CHECK(yasnd_dump_progress_tick(
            &ctx, 2 * MIB, 0, 0, 0) == 0);
        CHECK(progress_calls == before);
    }

    advance_ms(1);

    CHECK(yasnd_dump_progress_tick(
        &ctx, 4 * MIB, 0, 0, 0) == 0);
    CHECK(progress_calls == before + 1);
    CHECK(last_metrics.elapsed_seconds == 2);

    puts("PASS: refresh throttling");

    puts("=== FORCED REFRESH ===");

    before = progress_calls;

    CHECK(yasnd_dump_progress_tick(
        &ctx, 4 * MIB, 7, 0, 1) == 0);
    CHECK(progress_calls == before + 1);
    CHECK(last_fallback == 7);
    CHECK(last_unreadable == 0);

    CHECK(yasnd_dump_progress_tick(
        &ctx, TOTAL + 1, 0, 0, 1) == -1);

    CHECK(yasnd_dump_progress_tick(
        NULL, 0, 0, 0, 1) == -1);

    puts("PASS: forced refresh");

    puts("=== SUCCESS GUARDS ===");

    before = state_calls;

    CHECK(yasnd_dump_progress_state(
        &ctx, TOTAL - 512, 0, 0,
        YASND_UI_SUCCESS) == -1);

    CHECK(yasnd_dump_progress_state(
        &ctx, TOTAL, 0, 1,
        YASND_UI_SUCCESS) == -1);

    CHECK(yasnd_dump_progress_state(
        &ctx, TOTAL - 512, 0, 0,
        YASND_UI_FINALIZING) == -1);

    CHECK(yasnd_dump_progress_state(
        &ctx, TOTAL, 0, 1,
        YASND_UI_FINALIZING) == -1);

    CHECK(yasnd_dump_progress_state(
        &ctx, TOTAL, 0, 0,
        (yasnd_ui_state_t)99) == -1);

    CHECK(state_calls == before);
    CHECK(ctx.state == YASND_UI_RUNNING);

    puts("PASS: success guards");

    puts("=== FINALIZATION AND SUCCESS ===");

    advance_ms(3000);

    CHECK(yasnd_dump_progress_state(
        &ctx, TOTAL, 7, 0,
        YASND_UI_FINALIZING) == 0);

    CHECK(last_state == YASND_UI_FINALIZING);
    CHECK(last_progress.percent_tenths == 1000);
    CHECK(last_progress.started_parts == 15);
    CHECK(last_metrics.eta_valid);
    CHECK(last_metrics.eta_seconds == 0);

    advance_ms(2000);

    CHECK(yasnd_dump_progress_state(
        &ctx, TOTAL, 7, 0,
        YASND_UI_SUCCESS) == 0);

    CHECK(last_state == YASND_UI_SUCCESS);
    CHECK(last_metrics.elapsed_seconds == 7);

    puts("PASS: finalization and success");

    puts("=== LATE SYNCHRONIZATION FAILURE ===");

    CHECK(yasnd_dump_progress_state(
        &ctx, TOTAL, 7, 0,
        YASND_UI_FAILED) == 0);

    CHECK(last_state == YASND_UI_FAILED);
    CHECK(last_progress.percent_tenths == 1000);
    CHECK(!last_metrics.eta_valid);

    CHECK(yasnd_dump_progress_tick(
        &ctx, TOTAL, 7, 0, 1) == 0);
    CHECK(!last_metrics.eta_valid);

    CHECK(yasnd_dump_progress_state(
        &ctx, TOTAL, 7, 0,
        YASND_UI_SUCCESS) == -1);

    CHECK(last_state == YASND_UI_FAILED);

    puts("PASS: late synchronization failure");

    puts("=== TIMER WRAPAROUND ===");

    fake_ticks = UINT32_MAX - YASND_TIMER_HZ / 2;
    fake_tick_remainder = 0;

    CHECK(yasnd_dump_progress_begin(&ctx, TOTAL) == 0);

    advance_ms(1000);

    CHECK(yasnd_dump_progress_tick(
        &ctx, MIB, 0, 0, 0) == 0);

    CHECK(last_metrics.elapsed_seconds == 1);
    CHECK(last_metrics.speed_mib_hundredths == 100);

    puts("PASS: timer wraparound");

    puts("=== LONG BACKUP SIMULATION ===");

    fake_ticks = 0;
    fake_tick_remainder = 0;

    CHECK(yasnd_dump_progress_begin(&ctx, TOTAL) == 0);

    for (uint64_t second = 1; second <= 4680; second++) {
        advance_ms(1000);

        uint64_t written = TOTAL * second / 4680;

        CHECK(yasnd_dump_progress_tick(
            &ctx, written, 0, 0, 0) == 0);

        CHECK(last_metrics.elapsed_seconds == second);
        CHECK(last_progress.written_bytes == written);
    }

    CHECK(last_progress.percent_tenths == 1000);
    CHECK(last_metrics.elapsed_seconds == 4680);
    CHECK(last_metrics.speed_mib_hundredths == 635);
    CHECK(last_metrics.eta_valid);
    CHECK(last_metrics.eta_seconds == 0);

    puts("PASS: 78-minute backup simulation");

    puts("=== UNREADABLE SECTOR ===");

    CHECK(yasnd_dump_progress_begin(&ctx, TOTAL) == 0);

    advance_ms(6000);

    CHECK(yasnd_dump_progress_state(
        &ctx, TOTAL / 2, 8, 1,
        YASND_UI_FAILED) == 0);

    CHECK(last_progress.percent_tenths == 500);
    CHECK(last_fallback == 8);
    CHECK(last_unreadable == 1);
    CHECK(!last_metrics.eta_valid);
    CHECK(last_state == YASND_UI_FAILED);

    CHECK(yasnd_dump_progress_state(
        &ctx, TOTAL / 2, 8, 1,
        YASND_UI_RUNNING) == -1);

    puts("PASS: unreadable sector");

    puts("=== STATE TRANSITION MATRIX ===");

    const yasnd_ui_state_t states[] = {
        YASND_UI_RUNNING,
        YASND_UI_FINALIZING,
        YASND_UI_SUCCESS,
        YASND_UI_FAILED
    };

    const int allowed[4][4] = {
        {1, 1, 0, 1},
        {0, 1, 1, 1},
        {0, 0, 1, 1},
        {0, 0, 0, 1}
    };

    for (unsigned int from = 0; from < 4; from++) {
        for (unsigned int to = 0; to < 4; to++) {
            CHECK(yasnd_dump_progress_begin(
                &ctx, TOTAL) == 0);

            if (from == 1 || from == 2) {
                CHECK(yasnd_dump_progress_state(
                    &ctx, TOTAL, 0, 0,
                    YASND_UI_FINALIZING) == 0);
            }

            if (from == 2 || from == 3) {
                CHECK(yasnd_dump_progress_state(
                    &ctx, TOTAL, 0, 0,
                    states[from]) == 0);
            }

            before = state_calls;

            CHECK(yasnd_dump_progress_state(
                &ctx, TOTAL, 0, 0, states[to])
                == (allowed[from][to] ? 0 : -1));

            CHECK(ctx.state ==
                states[allowed[from][to] ? to : from]);

            CHECK(state_calls ==
                before + allowed[from][to]);
        }
    }

    puts("PASS: all 16 state transitions");

    puts("=== CONTEXT AND COUNTER GUARDS ===");

    yasnd_dump_progress_t empty = {0};

    CHECK(yasnd_dump_progress_tick(
        &empty, 0, 0, 0, 0) == -1);

    CHECK(yasnd_dump_progress_state(
        &empty, 0, 0, 0, YASND_UI_FAILED) == -1);

    CHECK(yasnd_dump_progress_begin(&ctx, TOTAL) == 0);

    before = progress_calls;

    CHECK(yasnd_dump_progress_tick(
        &ctx, 2 * MIB, 3, 1, 0) == 0);

    CHECK(progress_calls == before);

    CHECK(yasnd_dump_progress_tick(
        &ctx, MIB, 3, 1, 0) == -1);

    CHECK(yasnd_dump_progress_tick(
        &ctx, 2 * MIB, 2, 1, 0) == -1);

    CHECK(yasnd_dump_progress_tick(
        &ctx, 2 * MIB, 3, 0, 0) == -1);

    CHECK(progress_calls == before);

    CHECK(ctx.last_written_bytes == 2 * MIB);
    CHECK(ctx.last_fallback_blocks == 3);
    CHECK(ctx.last_unreadable_sectors == 1);

    CHECK(yasnd_dump_progress_state(
        &ctx, TOTAL, 3, 0,
        YASND_UI_FINALIZING) == -1);

    CHECK(ctx.state == YASND_UI_RUNNING);

    CHECK(yasnd_dump_progress_state(
        &ctx, 2 * MIB, 3, 1,
        YASND_UI_FAILED) == 0);

    CHECK(yasnd_dump_progress_begin(&ctx, TOTAL) == 0);

    CHECK(ctx.last_written_bytes == 0);
    CHECK(ctx.last_fallback_blocks == 0);
    CHECK(ctx.last_unreadable_sectors == 0);

    puts("PASS: context and counter guards");

    CHECK(progress_calls == metrics_calls);

    printf("\nTOTAL CHECKS PASSED: %u\n", checks);

    return 0;
}
