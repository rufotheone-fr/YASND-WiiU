#include "yasnd_dump_progress.h"
#ifdef YASND_HOST_TEST
uint32_t kernRead32(uint32_t address);
#else
#include "utils.h"
#endif

#define YASND_LT_TIMER 0x0D800010U
#define YASND_REFRESH_MS 1000ULL

int yasnd_dump_progress_begin(
    yasnd_dump_progress_t *ctx,
    uint64_t total_bytes
)
{
    if (!ctx || !total_bytes ||
        total_bytes > YASND_PROGRESS_MAX_BYTES ||
        total_bytes > YASND_METRICS_MAX_BYTES)
        return -1;

    ctx->total_bytes = total_bytes;
    ctx->last_refresh_ms = 0;
    ctx->last_written_bytes = 0;
    ctx->last_fallback_blocks = 0;
    ctx->last_unreadable_sectors = 0;
    ctx->state = YASND_UI_RUNNING;

    yasnd_clock_init(
        &ctx->clock,
        kernRead32(YASND_LT_TIMER)
    );

    yasnd_progress_ui_init();

    return yasnd_dump_progress_tick(
        ctx, 0, 0, 0, 1
    );
}

int yasnd_dump_progress_tick(
    yasnd_dump_progress_t *ctx,
    uint64_t written_bytes,
    uint32_t fallback_blocks,
    uint32_t unreadable_sectors,
    int force
)
{
    if (!ctx || !ctx->total_bytes ||
        ctx->total_bytes > YASND_PROGRESS_MAX_BYTES ||
        ctx->total_bytes > YASND_METRICS_MAX_BYTES ||
        written_bytes > ctx->total_bytes ||
        written_bytes < ctx->last_written_bytes ||
        fallback_blocks < ctx->last_fallback_blocks ||
        unreadable_sectors < ctx->last_unreadable_sectors)
        return -1;

    yasnd_clock_update(
        &ctx->clock,
        kernRead32(YASND_LT_TIMER)
    );

    uint64_t elapsed_ms =
        yasnd_clock_elapsed_ms(&ctx->clock);

    if (!force &&
        elapsed_ms - ctx->last_refresh_ms
            < YASND_REFRESH_MS) {
        ctx->last_written_bytes = written_bytes;
        ctx->last_fallback_blocks = fallback_blocks;
        ctx->last_unreadable_sectors = unreadable_sectors;
        return 0;
    }

    yasnd_progress_t progress;
    yasnd_metrics_t metrics;

    if (yasnd_progress_calculate(
            ctx->total_bytes,
            written_bytes,
            &progress
        ) != 0)
        return -1;

    if (yasnd_metrics_calculate(
            ctx->total_bytes,
            written_bytes,
            elapsed_ms,
            &metrics
        ) != 0)
        return -1;

    if (ctx->state == YASND_UI_FAILED)
        metrics.eta_valid = 0;

    yasnd_progress_ui_update(
        &progress,
        fallback_blocks,
        unreadable_sectors
    );

    yasnd_progress_ui_update_metrics(&metrics);

    ctx->last_refresh_ms = elapsed_ms;
    ctx->last_written_bytes = written_bytes;
    ctx->last_fallback_blocks = fallback_blocks;
    ctx->last_unreadable_sectors = unreadable_sectors;

    return 0;
}

static int valid_transition(
    yasnd_ui_state_t current,
    yasnd_ui_state_t next)
{
    switch (current) {
        case YASND_UI_RUNNING:
            return next == YASND_UI_RUNNING ||
                   next == YASND_UI_FINALIZING ||
                   next == YASND_UI_FAILED;

        case YASND_UI_FINALIZING:
            return next == YASND_UI_FINALIZING ||
                   next == YASND_UI_SUCCESS ||
                   next == YASND_UI_FAILED;

        case YASND_UI_SUCCESS:
            return next == YASND_UI_SUCCESS ||
                   next == YASND_UI_FAILED;

        case YASND_UI_FAILED:
            return next == YASND_UI_FAILED;

        default:
            return 0;
    }
}

int yasnd_dump_progress_state(
    yasnd_dump_progress_t *ctx,
    uint64_t written_bytes,
    uint32_t fallback_blocks,
    uint32_t unreadable_sectors,
    yasnd_ui_state_t state
)
{
    if (!ctx || !ctx->total_bytes)
        return -1;

    switch (state) {
        case YASND_UI_RUNNING:
        case YASND_UI_FINALIZING:
        case YASND_UI_SUCCESS:
        case YASND_UI_FAILED:
            break;
        default:
            return -1;
    }

    if ((state == YASND_UI_FINALIZING ||
         state == YASND_UI_SUCCESS) &&
        (written_bytes != ctx->total_bytes ||
         unreadable_sectors != 0))
        return -1;

    if (!valid_transition(ctx->state, state))
        return -1;

    if (yasnd_dump_progress_tick(
            ctx,
            written_bytes,
            fallback_blocks,
            unreadable_sectors,
            1
        ) != 0)
        return -1;

    ctx->state = state;
    yasnd_progress_ui_set_state(state);

    return 0;
}
