/*
 *   Copyright (C) 2022 GaryOderNichts
 *
 *   This program is free software: you can redistribute it and/or modify
 *   it under the terms of the GNU General Public License as published by
 *   the Free Software Foundation, either version 2 of the License, or
 *   (at your option) any later version.
 *
 *   This program is distributed in the hope that it will be useful,
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *   GNU General Public License for more details.
 *
 *   You should have received a copy of the GNU General Public License
 *   along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include "menu.h"

#include "imports.h"
#include "gfx.h"
#include "utils.h"
#include "fsa.h"
#include "mcp_misc.h"
#include "mdinfo.h"
#include "dumper.h"
#include "yasnd_progress_ui.h"
#ifdef YASND_SELFTEST
#include "yasnd_selftest.h"
#include "yasnd_clocktest.h"
#include "yasnd_progresstest.h"
#endif

#include <string.h>
#include <unistd.h>
#include <stdarg.h>

#include "SystemInformation.h"


static void option_dumpMlcOnly(void);
static void option_DumpSyslogs(void);
static void option_DumpOtpAndSeeprom(void);
static void option_Shutdown(void);

extern int ppcHeartBeatThreadId;

int fsaHandle = -1;
static int sdMounted = 0;

static const Menu mainMenuOptions[] = {
    {"Dump MLC only",       {.callback = option_dumpMlcOnly}},
    {"Dump Syslogs",        {.callback = option_DumpSyslogs}},
    {"Dump OTP + SEEPROM",  {.callback = option_DumpOtpAndSeeprom}},
    {"System Information",  {.callback = option_SystemInformation}},
#ifdef YASND_SELFTEST
    {"Format Self-Test",    {.callback = option_FormatSelfTest}},
    {"Clock Self-Test",     {.callback = option_ClockSelfTest}},
    {"Progress Self-Test",  {.callback = option_ProgressSelfTest}},
#endif
    {"Shutdown",            {.callback = option_Shutdown}},
};

/**
 * Draw the top bar.
 * @param title Title
 */
void drawTopBar(const char* title)
{
    // draw top bar
    gfx_set_font_color(COLOR_PRIMARY);
    gfx_print((SCREEN_WIDTH / 2) + (gfx_get_text_width(title) / 2), 8, 1, title);
    gfx_draw_rect_filled(8, 16 + 8, SCREEN_WIDTH - 8 * 2, 2, COLOR_SECONDARY);
}

static void drawBars(const char* title)
{
    drawTopBar(title);

    // draw bottom bar
    gfx_draw_rect_filled(8, SCREEN_HEIGHT - (16 + 8 + 2), SCREEN_WIDTH - 8 * 2, 2, COLOR_SECONDARY);
    gfx_print(16, SCREEN_HEIGHT - CHAR_SIZE_DRC_Y - 4, 0, "EJECT: Navigate");
    gfx_print(SCREEN_WIDTH - 16, SCREEN_HEIGHT - CHAR_SIZE_DRC_Y - 4, GfxPrintFlag_AlignRight, "POWER: Choose");
}

/**
 * Draw a single menu item. Called by drawMenu().
 * @param menuItem Menu item
 * @param selected If non-zero, item is selected
 * @param flags
 * @param x
 * @param y
 */
static void drawMenuItem(const Menu* menuItem, int selected, uint32_t flags, uint32_t x, uint32_t y)
{
    const char *text;
    char buf[64];
    if (!(flags & MenuFlag_ShowTID)) {
        text = menuItem->name;
    } else {
        if (menuItem->tid != 0) {
            snprintf(buf, sizeof(buf), "%s - %08lx-%08lx",
                menuItem->name, (uint32_t)(menuItem->tid >> 32), (uint32_t)(menuItem->tid & 0xFFFFFFFF));
            text = buf;
        } else {
            text = menuItem->name;
        }
    }

    gfx_draw_rect_filled(x - 1, y - 1,
        gfx_get_text_width(text) + 2, CHAR_SIZE_DRC_Y + 2,
        selected ? COLOR_PRIMARY : COLOR_BACKGROUND);

    gfx_set_font_color(selected ? COLOR_BACKGROUND : COLOR_PRIMARY);
    gfx_print(x, y, 0, text);
}

/**
 * Draw a menu and wait for the user to select an option.
 * @param title Menu title
 * @param menu Array of menu entries
 * @param count Number of menu entries
 * @param selected Initial selected item index
 * @param flags
 * @param x
 * @param y
 * @return Selected menu entry index
 */
#define YASND_BUTTON_MASK \
    (SYSTEM_EVENT_FLAG_POWER_BUTTON | \
     SYSTEM_EVENT_FLAG_EJECT_BUTTON)

static uint8_t read_valid_buttons(void)
{
    while (1) {
        uint8_t flag = 0;
        int res = SMC_ReadSystemEventFlag(&flag);

        usleep(10000);

        if (res == 0)
            return flag & YASND_BUTTON_MASK;
    }
}

static void wait_buttons_released(void)
{
    while (read_valid_buttons() != 0) {
    }
}

static void wait_new_button_press(void)
{
    wait_buttons_released();

    while (1) {
        uint8_t flag = read_valid_buttons();

        if (flag == SYSTEM_EVENT_FLAG_POWER_BUTTON ||
            flag == SYSTEM_EVENT_FLAG_EJECT_BUTTON)
            return;

        if (flag != 0)
            wait_buttons_released();
    }
}

int drawMenu(const char* title, const Menu* menu, size_t count,
        int selected, uint32_t flags, uint32_t x, uint32_t y)
{
    int redraw = 1;
    int prev_selected = -1;
    if (selected < 0 || selected >= count)
        selected = 0;

    // draw the full menu
    if (!(flags & MenuFlag_NoClearScreen)) {
        gfx_clear(COLOR_BACKGROUND);
    }
    int index = y;
    for (int i = 0; i < count; i++) {
        drawMenuItem(&menu[i], selected == i, flags, x, index);
        index += CHAR_SIZE_DRC_Y + 4;
    }

    if (flags & MenuFlag_ShowGitHubLink) {
        static const int ypos = SCREEN_HEIGHT - (CHAR_SIZE_DRC_Y * 3);
        gfx_set_font_color(COLOR_PRIMARY);
        static const char link_prefix[] = "Check out the GitHub repository at:";
        gfx_print(16, ypos, 0, link_prefix);
        static const int xpos = 16 + CHAR_SIZE_DRC_X * sizeof(link_prefix);
        gfx_set_font_color(COLOR_LINK);
        gfx_print(xpos, ypos, GfxPrintFlag_Underline, "https://github.com/GaryOderNichts/recovery_menu");
    }

    wait_buttons_released();

    uint8_t cur_flag = 0;
    while (1) {
        uint8_t flag = read_valid_buttons();

        if (flag != 0 &&
            flag != SYSTEM_EVENT_FLAG_POWER_BUTTON &&
            flag != SYSTEM_EVENT_FLAG_EJECT_BUTTON) {
            wait_buttons_released();
            cur_flag = 0;
            continue;
        }

        if (cur_flag == 0 && flag != 0) {
            if (flag & SYSTEM_EVENT_FLAG_EJECT_BUTTON) {
                prev_selected = selected;
                selected++;
                if (selected == count)
                    selected = 0;
                redraw = 1;
            } else if (flag & SYSTEM_EVENT_FLAG_POWER_BUTTON) {
                return selected;
            }
        }

        cur_flag = flag;

        if (redraw) {
            if (prev_selected != selected) {
                // Redraw the previously selected menu item.
                if (prev_selected >= 0) {
                    index = y + ((CHAR_SIZE_DRC_Y + 4) * prev_selected);
                    drawMenuItem(&menu[prev_selected], 0, flags, x, index);
                }

                // Redraw the selected item.
                index = y + ((CHAR_SIZE_DRC_Y + 4) * selected);
                drawMenuItem(&menu[selected], 1, flags, x, index);
            }

            gfx_set_font_color(COLOR_PRIMARY);
            drawBars(title);
            redraw = 0;
        }
    }
}

/**
 * Wait for the user to press a button.
 */
void waitButtonInput(void)
{
    gfx_set_font_color(COLOR_PRIMARY);
    gfx_draw_rect_filled(8, SCREEN_HEIGHT - (16 + 8 + 2), SCREEN_WIDTH - 8 * 2, 2, COLOR_SECONDARY);

    gfx_draw_rect_filled(16 - 1, SCREEN_HEIGHT - CHAR_SIZE_DRC_Y - 4,
        SCREEN_WIDTH - 16, CHAR_SIZE_DRC_Y + 2,
        COLOR_BACKGROUND);
    gfx_print(16, SCREEN_HEIGHT - CHAR_SIZE_DRC_Y - 4, 0, "Press EJECT or POWER to proceed...");

    wait_new_button_press();
}

/*
 * Wait for a new POWER/EJECT press without drawing.
 */
static void dump_wait_shutdown_button(void)
{
    wait_new_button_press();
}

static void dump_shutdown_error(
    int progress_started,
    const char *operation,
    int result
)
{
    char message[101];

    snprintf(
        message, sizeof(message),
        "%s failed: %08X - POWER/EJECT to retry",
        operation, (unsigned int)result
    );

    if (progress_started) {
        yasnd_progress_ui_set_state(YASND_UI_FAILED);

        /*
         * A shutdown error prevents final backup validation.
         * Never leave a success message on a failed screen.
         */
        yasnd_progress_ui_set_message(
            "Shutdown error. Backup not fully validated.",
            COLOR_ERROR
        );
        yasnd_progress_ui_set_instruction(
            message, COLOR_ERROR
        );
    } else {
        gfx_set_font_color(COLOR_ERROR);
        gfx_print(
            20, 270, GfxPrintFlag_ClearBG, message
        );
        gfx_set_font_color(COLOR_PRIMARY);
    }

    SMC_SetNotificationLED(NOTIF_LED_RED);
}

static int shutdown_release_resources(int progress_started)
{
    if (sdMounted) {
        if (fsaHandle < 0) {
            dump_shutdown_error(
                progress_started, "Invalid FSA handle", -1
            );
            return -1;
        }

        int res = FSA_FlushVolume(
            fsaHandle, "/vol/storage_recovsd"
        );

        if (res != 0) {
            dump_shutdown_error(
                progress_started, "SD flush", res
            );
            return -1;
        }

        res = FSA_Unmount(
            fsaHandle, "/vol/storage_recovsd", 2
        );

        if (res != 0) {
            dump_shutdown_error(
                progress_started, "SD unmount", res
            );
            return -1;
        }

        sdMounted = 0;
    }

    if (fsaHandle >= 0) {
        int res = IOS_Close(fsaHandle);
        fsaHandle = -1;

        if (res != 0) {
            dump_shutdown_error(
                progress_started, "FSA close", res
            );
            return -1;
        }
    }

    return 0;
}

static void shutdown_console(void)
{
    IOS_Shutdown(0);

    while (1)
        usleep(100000);
}

static void dump_shutdown_only(int progress_started)
{
    if (progress_started) {
        yasnd_progress_ui_set_instruction(
            "Press POWER or EJECT to shut down.",
            COLOR_PRIMARY
        );
    } else {
        gfx_set_font_color(COLOR_PRIMARY);
        gfx_print(
            20, 240, GfxPrintFlag_ClearBG,
            "Press POWER or EJECT to shut down."
        );
    }

    while (1) {
        dump_wait_shutdown_button();

        if (shutdown_release_resources(progress_started) != 0)
            continue;

        if (progress_started) {
            yasnd_progress_ui_set_instruction(
                "Shutting down. Please wait...",
                COLOR_PRIMARY
            );
        }

        shutdown_console();
    }
}

static int require_mounted_sd(void)
{
    if (fsaHandle >= 0 && sdMounted)
        return 1;

    gfx_clear(COLOR_BACKGROUND);
    drawTopBar("SD card unavailable");
    gfx_set_font_color(COLOR_ERROR);
    gfx_print(16, 40, 0, "SD card is not mounted!");
    gfx_print(16, 64, 0, "Backup operation blocked.");
    gfx_print(16, 88, 0, "Shut down and check the SD card.");

    waitButtonInput();
    return 0;
}

static void option_dumpMlcOnly(void){
    if (!require_mounted_sd())
        return;

    static const Menu confirmOptions[] = {
        {"Cancel - Return to main menu", {.tid = 0}},
        {"Start MLC dump",              {.tid = 0}},
    };

    gfx_clear(COLOR_BACKGROUND);
    drawTopBar("Confirm MLC dump");

    gfx_set_font_color(COLOR_PRIMARY);

    gfx_print(
        20, 40, 0,
        "Backup internal MLC to SD card."
    );

    gfx_print(
        20, 65, 0,
        "Do not remove SD or disconnect power!"
    );

    int selected = drawMenu(
        "Confirm MLC dump",
        confirmOptions,
        sizeof(confirmOptions) / sizeof(confirmOptions[0]),
        0,
        MenuFlag_NoClearScreen,
        20,
        110
    );

    if (selected != 1)
        return;

    gfx_clear(COLOR_BACKGROUND);
    drawTopBar("YASND - MLC only");

    int progress_started = 0;

    int res = dump_mlc_only(
        fsaHandle, &progress_started
    );

    if (!progress_started) {
        gfx_set_font_color(
            res == 0 ? COLOR_SUCCESS : COLOR_ERROR
        );

        gfx_print(
            20, 180, GfxPrintFlag_ClearBG,
            res == 0
                ? "MLC DUMP FINISHED - VERIFY FILES"
                : "MLC DUMP FAILED - DO NOT RESTORE"
        );

        gfx_print(
            20, 200, GfxPrintFlag_ClearBG,
            "Power off before removing SD card."
        );
    }

    SMC_SetNotificationLED(
        res == 0 ? NOTIF_LED_BLUE : NOTIF_LED_RED
    );

    dump_shutdown_only(progress_started);
}

void print_error(int index, const char *msg)
{
    gfx_set_font_color(COLOR_ERROR);
    gfx_print(16, index, GfxPrintFlag_ClearBG, msg);
    SMC_SetNotificationLED(NOTIF_LED_RED);
    waitButtonInput();
    SMC_SetNotificationLED(NOTIF_LED_PURPLE);
}

void printf_error(int index, const char *format, ...)
{
    va_list args;
    va_start(args, format);

    char buffer[0x100];

    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);

    print_error(index, buffer);
}

static int otp_name_equal(const char *a, const char *b);

static int syslog_check_destination(int fd, const char *name)
{
    int dir = -1;
    int result = -1;
    int res;
    FSDirectoryEntry entry;

    if (FSA_OpenDir(
            fd, "/vol/storage_recovsd/logs", &dir) != 0)
        return -1;

    while ((res = FSA_ReadDir(fd, dir, &entry)) >= 0) {
        if (strnlen(entry.name, sizeof(entry.name)) >=
            sizeof(entry.name))
            goto cleanup;

        if (otp_name_equal(entry.name, name)) {
            result = 1;
            goto cleanup;
        }
    }

    if (res == END_OF_DIR)
        result = 0;

cleanup:
    if (FSA_CloseDir(fd, dir) != 0)
        result = -1;

    return result;
}

static int syslog_valid_name(const char *name, uint32_t capacity)
{
    uint32_t length = strnlen(name, capacity);

    if (length == 0 || length >= capacity)
        return 0;

    if (name[0] == '.' &&
        (length == 1 || (length == 2 && name[1] == '.')))
        return 0;

    if (name[length - 1] == '.' ||
        name[length - 1] == ' ')
        return 0;

    for (uint32_t i = 0; i < length; i++) {
        unsigned char c = name[i];

        if (c < 32 || c >= 127 ||
            c == '/' || c == '\\' || c == ':' ||
            c == '*' || c == '?' || c == '"' ||
            c == '<' || c == '>' || c == '|')
            return 0;
    }

    return 1;
}

static void option_DumpSyslogs(void)
{
    if (!require_mounted_sd())
        return;

    gfx_clear(COLOR_BACKGROUND);
    drawTopBar("Dumping Syslogs...");

    int index = 34;
    int dir_handle = -1;
    int created = 0;
    uint32_t copied = 0;
    const char *error = NULL;

    char src_path[500];
    char dst_path[500];
    FSDirectoryEntry dir_entry;

    gfx_print(16, index, 0, "Opening system logs...");

    if (FSA_OpenDir(
            fsaHandle, "/vol/system/logs", &dir_handle
        ) != 0) {
        error = "Cannot open system logs!";
        goto cleanup;
    }

    int res = FSA_MakeDir(
        fsaHandle, "/vol/storage_recovsd/logs", 0x600
    );

    if (res != 0) {
        error = res == -0x30016
              ? "Logs directory already exists!"
              : "Cannot create logs directory!";
        goto cleanup;
    }

    created = 1;
    index += 24;

    while ((res = FSA_ReadDir(
                fsaHandle, dir_handle, &dir_entry
            )) >= 0) {

        if (dir_entry.stat.flags &
            (DIR_ENTRY_IS_DIRECTORY | DIR_ENTRY_IS_LINK))
            continue;

        if (!syslog_valid_name(
                dir_entry.name, sizeof(dir_entry.name))) {
            error = "Invalid log filename!";
            goto cleanup;
        }

        int src_length = snprintf(
            src_path, sizeof(src_path),
            "/vol/system/logs/%s", dir_entry.name
        );

        int dst_length = snprintf(
            dst_path, sizeof(dst_path),
            "/vol/storage_recovsd/logs/%s", dir_entry.name
        );

        if (src_length <= 0 ||
            (unsigned int)src_length >= sizeof(src_path) ||
            dst_length <= 0 ||
            (unsigned int)dst_length >= sizeof(dst_path)) {
            error = "Log file path too long!";
            goto cleanup;
        }

        int check = syslog_check_destination(
            fsaHandle, dir_entry.name
        );

        if (check != 0) {
            error = check == 1
                  ? "Log filename collision!"
                  : "Cannot verify destination directory!";
            goto cleanup;
        }

        char display_name[61];
        strncpy(display_name, dir_entry.name, 60);
        display_name[60] = '\0';

        gfx_printf(
            16, index, GfxPrintFlag_ClearBG,
            "Copying %s...", display_name
        );

        if (copy_file(fsaHandle, src_path, dst_path) != 0) {
            error = "Log file copy failed!";
            goto cleanup;
        }

        copied++;
    }

    if (res != END_OF_DIR)
        error = "System logs directory read failed!";

cleanup:
    if (dir_handle >= 0 &&
        FSA_CloseDir(fsaHandle, dir_handle) != 0 &&
        !error)
        error = "Directory closure failed!";

    if (created &&
        FSA_FlushVolume(fsaHandle, "/vol/storage_recovsd") != 0 &&
        !error)
        error = "SD volume synchronization failed!";

    index += 24;

    if (error) {
        gfx_set_font_color(COLOR_ERROR);
        gfx_print(16, index, 0, error);

        if (created) {
            gfx_print(16, index + 24, 0,
                      "Backup incomplete or unverified!");
        }

        gfx_print(16, index + 48, 0,
                  "Move existing logs before retrying.");
    } else {
        gfx_set_font_color(COLOR_SUCCESS);
        gfx_print(16, index, 0, "Syslogs backup completed!");
        gfx_printf(16, index + 24, 0,
                   "Files copied: %u", (unsigned int)copied);
        gfx_print(16, index + 48, 0,
                  "Files synchronized.");
    }

    waitButtonInput();
}

static int otp_name_equal(const char *a, const char *b)
{
    while (*a && *b) {
        unsigned char ca = *a++;
        unsigned char cb = *b++;

        if (ca >= 'A' && ca <= 'Z')
            ca += 'a' - 'A';

        if (cb >= 'A' && cb <= 'Z')
            cb += 'a' - 'A';

        if (ca != cb)
            return 0;
    }

    return *a == *b;
}

static int otp_check_existing_files(int fd)
{
    int dir = -1;
    FSDirectoryEntry entry;
    int result = -1;

    if (FSA_OpenDir(fd, "/vol/storage_recovsd", &dir) != 0)
        return -1;

    int res;

    while ((res = FSA_ReadDir(fd, dir, &entry)) >= 0) {
        entry.name[sizeof(entry.name) - 1] = '\0';

        if (otp_name_equal(entry.name, "otp.bin") ||
            otp_name_equal(entry.name, "seeprom.bin")) {
            result = 1;
            goto cleanup;
        }
    }

    if (res == END_OF_DIR)
        result = 0;

cleanup:
    if (FSA_CloseDir(fd, dir) != 0)
        result = -1;

    return result;
}

static int otp_write_verified(
    int fd, const char *path, void *data, uint32_t size
) {
    int file = -1;
    FSStat stat;
    int result = 0;

    if (!data || size == 0 || size > 0x400)
        return -1;

    if (FSA_OpenFile(fd, path, "w", &file) != 0)
        return -1;

    if (FSA_WriteFile(fd, data, 1, size, file, 0) != (int)size)
        result = -1;

    if (FSA_FlushFile(fd, file) != 0)
        result = -1;

    if (FSA_StatFile(fd, file, &stat) != 0 ||
        stat.size != size)
        result = -1;

    if (FSA_CloseFile(fd, file) != 0)
        result = -1;

    if (result != 0)
        return -1;

    void *verify = IOS_HeapAllocAligned(
        CROSS_PROCESS_HEAP_ID, size, 0x40
    );

    if (!verify)
        return -1;

    file = -1;

    if (FSA_OpenFile(fd, path, "r", &file) != 0) {
        result = -1;
    } else {
        if (FSA_ReadFile(fd, verify, 1, size, file, 0) != (int)size ||
            memcmp(data, verify, size) != 0)
            result = -1;

        if (FSA_CloseFile(fd, file) != 0)
            result = -1;
    }

    memset(verify, 0, size);
    IOS_HeapFree(CROSS_PROCESS_HEAP_ID, verify);

    return result;
}

static void option_DumpOtpAndSeeprom(void)
{
    if (!require_mounted_sd())
        return;

    gfx_clear(COLOR_BACKGROUND);
    drawTopBar("Dumping OTP + SEEPROM...");

    int index = 34;
    int check = otp_check_existing_files(fsaHandle);

    if (check != 0) {
        gfx_set_font_color(COLOR_ERROR);

        if (check == 1) {
            gfx_print(16, index, 0, "Existing backup detected!");
            gfx_print(16, index + 20, 0,
                      "Move otp.bin and seeprom.bin first.");
        } else {
            gfx_print(16, index, 0,
                      "Cannot verify SD directory!");
        }

        waitButtonInput();
        return;
    }

    uint8_t *dataBuffer = IOS_HeapAllocAligned(
        CROSS_PROCESS_HEAP_ID, 0x600, 0x40
    );

    if (!dataBuffer) {
        gfx_set_font_color(COLOR_ERROR);
        gfx_print(16, index, 0, "Out of memory!");
        waitButtonInput();
        return;
    }

    memset(dataBuffer, 0, 0x600);

    gfx_print(16, index, 0, "Reading OTP and SEEPROM...");
    index += 24;

    if (read_otp_seeprom(dataBuffer, index) != 0) {
        memset(dataBuffer, 0, 0x600);
        IOS_HeapFree(CROSS_PROCESS_HEAP_ID, dataBuffer);
        return;
    }

    const char *error = NULL;

    gfx_print(16, index, 0, "Writing and verifying otp.bin...");
    index += 24;

    if (otp_write_verified(
            fsaHandle, "/vol/storage_recovsd/otp.bin",
            dataBuffer, 0x400) != 0) {
        error = "OTP backup failed!";
        goto cleanup;
    }

    gfx_print(16, index, 0, "Writing and verifying seeprom.bin...");
    index += 24;

    if (otp_write_verified(
            fsaHandle, "/vol/storage_recovsd/seeprom.bin",
            dataBuffer + 0x400, 0x200) != 0) {
        error = "SEEPROM backup failed!";
        goto cleanup;
    }

cleanup:
    if (FSA_FlushVolume(fsaHandle, "/vol/storage_recovsd") != 0 &&
        !error)
        error = "SD volume synchronization failed!";

    memset(dataBuffer, 0, 0x600);
    IOS_HeapFree(CROSS_PROCESS_HEAP_ID, dataBuffer);

    if (error) {
        gfx_set_font_color(COLOR_ERROR);
        gfx_print(16, index, 0, error);
        gfx_print(16, index + 24, 0,
                  "Backup incomplete or unverified!");
        gfx_print(16, index + 48, 0,
                  "Move output files before retrying.");
    } else {
        gfx_set_font_color(COLOR_SUCCESS);
        gfx_print(16, index, 0, "Backup completed successfully!");
        gfx_print(16, index + 24, 0,
                  "OTP: 1024 bytes - SEEPROM: 512 bytes");
        gfx_print(16, index + 48, 0,
                  "Files verified and synchronized.");
    }

    waitButtonInput();
}

/**
 * Read the console region information.
 * @param productArea_id Optional product area output.
 * @param gameRegion Optional game region output.
 * @return 0 on success; non-zero on error.
 */
int getRegionInfo(int* productArea_id, int* gameRegion)
{
    MCPSysProdSettings sysProdSettings;

    int mcpHandle = IOS_Open("/dev/mcp", 0);
    if (mcpHandle < 0)
        return mcpHandle;

    int res = MCP_GetSysProdSettings(mcpHandle, &sysProdSettings);
    IOS_Close(mcpHandle);
    if (res < 0)
        return res;

    // productArea is a single region.
    if (sysProdSettings.product_area == 0)
        return -1;

    if (productArea_id) {
        *productArea_id = __builtin_ctz(sysProdSettings.product_area);
    }
    if (gameRegion) {
        *gameRegion = sysProdSettings.game_region;
    }
    return 0;
}

/**
 * Read OTP and SEEPROM.
 *
 * If an error occurs, a message will be displayed and the
 * user will be prompted to press a button.
 *
 * @param buf Buffer (must be 0x600 bytes)
 * @param index Row index for error messages
 * @return 0 on success; non-zero on error.
 */
int read_otp_seeprom(void *buf, int index)
{
    if (!buf)
        return -1;

    uint8_t* const otp = (uint8_t*)buf;
    uint16_t* const seeprom = (uint16_t*)buf + 0x200;

    int res = IOS_ReadOTP(0, otp, 0x400);
    if (res < 0) {
        gfx_set_font_color(COLOR_ERROR);
        gfx_printf(16, index, 0, "Failed to read OTP: %x", res);
        waitButtonInput();
        return res;
    }

    res = EEPROM_Read(0, 0x100, seeprom);
    if (res < 0) {
        gfx_set_font_color(COLOR_ERROR);
        gfx_printf(16, index, 0, "Failed to read EEPROM: %x", res);
        waitButtonInput();
        return res;
    }

    return 0;
}

static void option_Shutdown(void)
{
    gfx_clear(COLOR_BACKGROUND);
    drawTopBar("Shutting down...");

    while (shutdown_release_resources(0) != 0)
        dump_wait_shutdown_button();

    gfx_set_font_color(COLOR_PRIMARY);
    gfx_print(20, 40, 0, "Shutting down. Please wait...");

    shutdown_console();
}

int menuThread(void* arg)
{
    printf("menuThread running\n");

    // set LED to purple-orange blinking
    SMC_SetNotificationLED(NOTIF_LED_RED | NOTIF_LED_RED_BLINKING | NOTIF_LED_BLUE | NOTIF_LED_BLUE_BLINKING | NOTIF_LED_ORANGE);

    // stop ppcHeartbeatThread and reset PPC
    IOS_CancelThread(ppcHeartBeatThreadId, 0);
    resetPPC();

    // cut power to the disc drive to not eject a disc every eject press
    SMC_SetODDPower(0);

#ifdef DC_INIT
    // (re-)init the graphics subsystem
    GFX_SubsystemInit(0);

    /* Note: CONFIGURATION_0 is 720p instead of 480p,
       but doesn't shut down the GPU properly? The
       GamePad just stays connected after calling iOS_Shutdown.
       To be safe, let's use CONFIGURATION_1 for now */
    DISPLAY_DCInit(DC_CONFIGURATION_1);

    /* Note about the display configuration struct:
       The returned framebuffer address seems to be AV out only?
       Writing to the hardcoded addresses in gfx.c works for HDMI though */
    DC_Config dc_config;
    DISPLAY_ReadDCConfig(&dc_config);
#endif

    // initialize the font
    if (gfx_init_font() != 0) {
        // failed to initialize font
        // can't do anything without a font, so sleep for 5 secs and shut down
        usleep(1000 * 1000 * 5);
        shutdown_console();
    }

    // open fsa and mount sdcard
    sdMounted = 0;
    fsaHandle = IOS_Open("/dev/fsa", 0);

    if (fsaHandle >= 0) {
        int res = FSA_Mount(
            fsaHandle, "/dev/sdcard01",
            "/vol/storage_recovsd", 2, NULL, 0
        );

        if (res == 0) {
            sdMounted = 1;
        } else {
            printf("Failed to mount SD: %x\n", res);
        }
    } else {
        printf("Failed to open FSA: %x\n", fsaHandle);
    }

    // set LED to purple
    SMC_SetNotificationLED(NOTIF_LED_RED | NOTIF_LED_BLUE);

    int selected = 0;
    while (1) {
        selected = drawMenu("YASND v0.02-alpha - based on Recovery Menu",
            mainMenuOptions, ARRAY_SIZE(mainMenuOptions), selected,
            MenuFlag_ShowGitHubLink, 16, 16+8+2+8);
        if (selected >= 0 && selected < ARRAY_SIZE(mainMenuOptions)) {
            mainMenuOptions[selected].callback();
        }
    }

    return 0;
}
