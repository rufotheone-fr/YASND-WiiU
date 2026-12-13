#include "yasnd_progress_ui.h"
#include "yasnd_format.h"
#include "gfx.h"
#include "menu.h"

#define UI_COLOR_TRACK   0x202020ff
#define UI_COLOR_WARNING 0xffcc55ff

#define UI_BAR_X 24U
#define UI_BAR_Y 106U
#define UI_BAR_W 806U
#define UI_BAR_H 30U
#define UI_BAR_BORDER 4U

static void centered(
    uint32_t y,
    const char *text
)
{
    uint32_t width = gfx_get_text_width(text);

    uint32_t x = width < SCREEN_WIDTH
        ? (SCREEN_WIDTH - width) / 2
        : 0;

    gfx_print(x, y, 0, text);
}

static void clear_row(uint32_t y)
{
    gfx_draw_rect_filled(
        16, y, SCREEN_WIDTH - 32,
        CHAR_SIZE_DRC_Y,
        COLOR_BACKGROUND
    );
}

void yasnd_progress_ui_init(void)
{
    gfx_clear(COLOR_BACKGROUND);

    drawTopBar("YASND-WiiU v0.02-alpha");

    gfx_set_font_color(COLOR_SECONDARY);

    gfx_print(
        24, 44, 0,
        "MLC BACKUP IN PROGRESS"
    );

    gfx_draw_rect(
        UI_BAR_X,
        UI_BAR_Y,
        UI_BAR_W,
        UI_BAR_H,
        2,
        COLOR_SECONDARY
    );

    gfx_set_font_color(COLOR_PRIMARY);

    gfx_print(24, 191, 0, "Parts started:");
    gfx_print(24, 219, 0, "Bytes written:");

    gfx_print(
        24, 261, 0,
        "Elapsed time:        --:--:--"
    );

    gfx_print(
        24, 289, 0,
        "Average speed:       -- MiB/s"
    );

    gfx_print(
        24, 317, 0,
        "Estimated remaining: --:--:--"
    );

    gfx_print(24, 359, 0, "Fallback blocks:");
    gfx_print(440, 359, 0, "Unreadable sectors:");

    gfx_draw_rect_filled(
        8, 430, SCREEN_WIDTH - 16,
        2, COLOR_SECONDARY
    );

    yasnd_progress_ui_set_state(YASND_UI_RUNNING);
}

void yasnd_progress_ui_update(
    const yasnd_progress_t *p,
    uint32_t fallback_blocks,
    uint32_t unreadable_sectors
)
{
    char a[YASND_U64_DEC_SIZE];
    char b[YASND_U64_DEC_SIZE];

    if (!p)
        return;

    gfx_set_font_color(COLOR_PRIMARY);

    /* Percentage */

    clear_row(75);

    gfx_printf(
        SCREEN_WIDTH / 2 + 32,
        75,
        GfxPrintFlag_AlignRight,
        "%u.%u %%",
        (unsigned int)(p->percent_tenths / 10),
        (unsigned int)(p->percent_tenths % 10)
    );

    /* Progress bar */

    uint32_t inner_width =
        UI_BAR_W - 2 * UI_BAR_BORDER;

    uint32_t inner_height =
        UI_BAR_H - 2 * UI_BAR_BORDER;

    uint32_t filled = yasnd_progress_bar_width(
        p->percent_tenths,
        inner_width
    );

    /*
     * Keep rectangle widths even for the
     * existing 1.5x TV framebuffer scaling.
     */
    filled &= ~1U;

    if (filled > 0) {
        gfx_draw_rect_filled(
            UI_BAR_X + UI_BAR_BORDER,
            UI_BAR_Y + UI_BAR_BORDER,
            filled,
            inner_height,
            COLOR_SECONDARY
        );
    }

    if (filled < inner_width) {
        gfx_draw_rect_filled(
            UI_BAR_X + UI_BAR_BORDER + filled,
            UI_BAR_Y + UI_BAR_BORDER,
            inner_width - filled,
            inner_height,
            UI_COLOR_TRACK
        );
    }

    /* Written and total GiB */

    clear_row(149);

    yasnd_u64_dec(
        p->written_gib_hundredths / 100, a
    );

    yasnd_u64_dec(
        p->total_gib_hundredths / 100, b
    );

    gfx_printf(
        320, 149, 0,
        "%s.%02u / %s.%02u GiB",
        a,
        (unsigned int)(
            p->written_gib_hundredths % 100
        ),
        b,
        (unsigned int)(
            p->total_gib_hundredths % 100
        )
    );

    /* Started parts */

    gfx_draw_rect_filled(
        192, 191, 638, 16, COLOR_BACKGROUND
    );

    yasnd_u64_dec(p->started_parts, a);
    yasnd_u64_dec(p->total_parts, b);

    gfx_printf(192, 191, 0, "%s / %s", a, b);

    /* Written bytes */

    gfx_draw_rect_filled(
        192, 219, 638, 16, COLOR_BACKGROUND
    );

    yasnd_u64_dec(p->written_bytes, a);

    gfx_print(192, 219, 0, a);

    /* Recovered blocks and unreadable sectors */

    gfx_draw_rect_filled(
        192, 359, 224, 16, COLOR_BACKGROUND
    );

    gfx_set_font_color(
        fallback_blocks == 0
            ? COLOR_SUCCESS
            : UI_COLOR_WARNING
    );

    gfx_printf(
        192, 359, 0,
        "%u", (unsigned int)fallback_blocks
    );

    gfx_draw_rect_filled(
        616, 359, 214, 16, COLOR_BACKGROUND
    );

    gfx_set_font_color(
        unreadable_sectors == 0
            ? COLOR_SUCCESS
            : COLOR_ERROR
    );

    gfx_printf(
        616, 359, 0,
        "%u", (unsigned int)unreadable_sectors
    );

    gfx_set_font_color(COLOR_PRIMARY);
}

void yasnd_progress_ui_update_metrics(
    const yasnd_metrics_t *metrics
)
{
    if (!metrics)
        return;

    char duration[YASND_DURATION_SIZE];
    char speed[YASND_U64_DEC_SIZE];

    gfx_set_font_color(COLOR_PRIMARY);

    /*
     * Clear and redraw complete rows to avoid
     * residual characters from previous values.
     */

    clear_row(261);

    yasnd_duration(
        metrics->elapsed_seconds,
        duration
    );

    gfx_printf(
        24, 261, 0,
        "Elapsed time:        %s",
        duration
    );

    clear_row(289);

    if (metrics->speed_valid) {

        yasnd_u64_dec(
            metrics->speed_mib_hundredths / 100ULL,
            speed
        );

        gfx_printf(
            24, 289, 0,
            "Average speed:       %s.%02u MiB/s",
            speed,
            (unsigned int)(
                metrics->speed_mib_hundredths % 100ULL
            )
        );

    } else {

        gfx_print(
            24, 289, 0,
            "Average speed:       -- MiB/s"
        );
    }

    clear_row(317);

    if (metrics->eta_valid) {

        yasnd_duration(
            metrics->eta_seconds,
            duration
        );

        gfx_printf(
            24, 317, 0,
            "Estimated remaining: %s",
            duration
        );

    } else {

        gfx_print(
            24, 317, 0,
            "Estimated remaining: --:--:--"
        );
    }

    gfx_set_font_color(COLOR_PRIMARY);
}

void yasnd_progress_ui_set_state(
    yasnd_ui_state_t state
)
{
    uint32_t color;
    const char *title;
    const char *message;

    switch (state) {

        case YASND_UI_RUNNING:
            color = COLOR_SECONDARY;
            title = "MLC BACKUP IN PROGRESS";
            message =
                "Do not remove SD card or disconnect power!";
            break;

        case YASND_UI_FINALIZING:
            color = UI_COLOR_WARNING;
            title = "FINALIZING BACKUP";
            message =
                "Synchronizing files. Please wait...";
            break;

        case YASND_UI_SUCCESS:
            color = COLOR_SUCCESS;
            title = "MLC BACKUP COMPLETED";
            message =
                "Verify backup files. Shutdown required.";
            break;

        case YASND_UI_FAILED:
            color = COLOR_ERROR;
            title = "MLC BACKUP FAILED";
            message =
                "Do not restore. Check mlc.log if available.";
            break;

        default:
            return;
    }

    clear_row(44);
    clear_row(443);

    gfx_set_font_color(color);

    gfx_print(24, 44, 0, title);

    gfx_draw_rect(
        UI_BAR_X,
        UI_BAR_Y,
        UI_BAR_W,
        UI_BAR_H,
        2,
        color
    );

    centered(443, message);

    if (state == YASND_UI_FAILED) {
        clear_row(317);

        gfx_set_font_color(COLOR_PRIMARY);

        gfx_print(
            24, 317, 0,
            "Estimated remaining: --:--:--"
        );
    }

    gfx_set_font_color(COLOR_PRIMARY);
}


/* Reserved message area below the statistics. */

#define UI_MESSAGE_Y     386U
#define UI_INSTRUCTION_Y 406U
#define UI_MESSAGE_X     24U

#define UI_MESSAGE_MAX_CHARS \
    ((SCREEN_WIDTH - 2U * UI_MESSAGE_X) / CHAR_SIZE_DRC_X)

static void draw_message_line(
    uint32_t y,
    const char *text,
    uint32_t color
)
{
    char buffer[UI_MESSAGE_MAX_CHARS + 1U];
    uint32_t i = 0;

    clear_row(y);

    if (text) {
        while (i < UI_MESSAGE_MAX_CHARS && text[i]) {
            buffer[i] = text[i];
            i++;
        }
    }

    buffer[i] = '\0';

    if (i > 0) {
        gfx_set_font_color(color);
        gfx_print(UI_MESSAGE_X, y, 0, buffer);
    }

    gfx_set_font_color(COLOR_PRIMARY);
}

void yasnd_progress_ui_set_message(
    const char *text,
    uint32_t color
)
{
    draw_message_line(UI_MESSAGE_Y, text, color);
}

void yasnd_progress_ui_set_instruction(
    const char *text,
    uint32_t color
)
{
    draw_message_line(UI_INSTRUCTION_Y, text, color);
}

void yasnd_progress_ui_clear_messages(void)
{
    clear_row(UI_MESSAGE_Y);
    clear_row(UI_INSTRUCTION_Y);
    gfx_set_font_color(COLOR_PRIMARY);
}
