#ifdef YASND_SELFTEST

#include "yasnd_selftest.h"
#include "yasnd_format.h"
#include "imports.h"
#include "gfx.h"
#include "menu.h"
#include "utils.h"

#include <string.h>
#include <unistd.h>

static void check_result(
    const char *label,
    const char *actual,
    unsigned int capacity,
    const char *expected,
    unsigned int *y,
    unsigned int *passed,
    unsigned int *total)
{
    int ok = 0;

    for (unsigned int i = 0; i < capacity; i++) {
        if (actual[i] != expected[i])
            break;

        if (expected[i] == 0) {
            ok = 1;
            break;
        }
    }

    (*total)++;

    if (ok)
        (*passed)++;

    gfx_set_font_color(ok ? COLOR_SUCCESS : COLOR_ERROR);

    gfx_printf(
        20, *y, 0,
        "%s: %s",
        label, ok ? "PASS" : "FAIL"
    );

    *y += 20;
}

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

void option_FormatSelfTest(void)
{
    char a[YASND_U64_DEC_SIZE];
    char b[YASND_U64_DEC_SIZE];
    char hex[YASND_U64_HEX_SIZE];
    char buffer[256];

    unsigned int y = 40;
    unsigned int passed = 0;
    unsigned int total = 0;

    volatile uint64_t sectors = 60948480ULL;
    volatile uint64_t size = 31205621760ULL;
    volatile uint64_t written = 2147483648ULL;
    volatile uint64_t maximum = UINT64_MAX;

    release_buttons();

    gfx_clear(COLOR_BACKGROUND);
    drawTopBar("YASND - Format Self-Test");

    memset(buffer, 0, sizeof(buffer));

    yasnd_u64_dec(sectors, a);
    check_result("Sector count", a, sizeof(a), "60948480",
                 &y, &passed, &total);

    yasnd_u64_dec(size, b);
    check_result("MLC bytes", b, sizeof(b), "31205621760",
                 &y, &passed, &total);

    snprintf(
        buffer, sizeof(buffer),
        "MLC sectors: %s\nSector size: %lu\nExpected bytes: %s\n",
        a, 512UL, b
    );

    check_result(
        "Geometry log", buffer, sizeof(buffer),
        "MLC sectors: 60948480\n"
        "Sector size: 512\n"
        "Expected bytes: 31205621760\n",
        &y, &passed, &total
    );

    yasnd_u64_dec(size / 1048576ULL, a);
    check_result("MLC MiB", a, sizeof(a), "29760",
                 &y, &passed, &total);

    yasnd_u64_dec_pad(written, 11, a);
    check_result("Padded decimal", a, sizeof(a), "02147483648",
                 &y, &passed, &total);

    snprintf(
        buffer, sizeof(buffer),
        "%s / %s", a, b
    );

    check_result(
        "Progress text", buffer, sizeof(buffer),
        "02147483648 / 31205621760",
        &y, &passed, &total
    );

    yasnd_u64_hex(sectors, 8, hex);
    check_result("Sector hex", hex, sizeof(hex), "03A20000",
                 &y, &passed, &total);

    snprintf(
        buffer, sizeof(buffer),
        "%s;%u;%u\n", hex, 3U, 5U
    );

    check_result(
        "Retry log", buffer, sizeof(buffer),
        "03A20000;3;5\n",
        &y, &passed, &total
    );

    snprintf(
        buffer, sizeof(buffer),
        "Sector %s; attempts=%d; result=%d\n",
        hex, 5, -123
    );

    check_result(
        "Read error log", buffer, sizeof(buffer),
        "Sector 03A20000; attempts=5; result=-123\n",
        &y, &passed, &total
    );

    yasnd_u64_dec(size, a);

    snprintf(
        buffer, sizeof(buffer),
        "\nBytes written: %s / %s\n"
        "Fallback blocks: %lu\n"
        "Unreadable sectors: %lu\n"
        "Data result: %s\n",
        a, b, 7UL, 0UL, "COMPLETE"
    );

    check_result(
        "Complete summary", buffer, sizeof(buffer),
        "\nBytes written: 31205621760 / 31205621760\n"
        "Fallback blocks: 7\n"
        "Unreadable sectors: 0\n"
        "Data result: COMPLETE\n",
        &y, &passed, &total
    );

    yasnd_u64_dec(written, a);

    snprintf(
        buffer, sizeof(buffer),
        "\nBytes written: %s / %s\n"
        "Fallback blocks: %lu\n"
        "Unreadable sectors: %lu\n"
        "Data result: %s\n",
        a, b, 8UL, 1UL, "INCOMPLETE"
    );

    check_result(
        "Incomplete summary", buffer, sizeof(buffer),
        "\nBytes written: 2147483648 / 31205621760\n"
        "Fallback blocks: 8\n"
        "Unreadable sectors: 1\n"
        "Data result: INCOMPLETE\n",
        &y, &passed, &total
    );

    yasnd_u64_dec(maximum, a);
    check_result(
        "UINT64_MAX decimal", a, sizeof(a),
        "18446744073709551615",
        &y, &passed, &total
    );

    yasnd_u64_hex(maximum, 16, hex);
    check_result(
        "UINT64_MAX hex", hex, sizeof(hex),
        "FFFFFFFFFFFFFFFF",
        &y, &passed, &total
    );

    gfx_set_font_color(COLOR_PRIMARY);

    yasnd_u64_dec_pad(written, 11, a);

    gfx_printf(
        20, 315, 0,
        "Progress: %s / %s", a, b
    );

    gfx_printf(
        20, 335, 0,
        "Errors: %lu - Bad sectors: %lu",
        7UL, 0UL
    );

    gfx_printf(
        20, 355, 0,
        "Result: %s - Hex: %s",
        "COMPLETE", hex
    );

    gfx_set_font_color(
        passed == total ? COLOR_SUCCESS : COLOR_ERROR
    );

    gfx_printf(
        20, 395, 0,
        "%u/%u - %s",
        passed, total,
        passed == total
            ? "ALL TESTS PASSED"
            : "TEST FAILURE"
    );

    waitButtonInput();
    release_buttons();
}

#endif /* YASND_SELFTEST */
