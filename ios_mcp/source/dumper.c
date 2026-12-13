#include "yasnd_format.h"
#include "yasnd_dump_progress.h"
#include "imports.h"
#include "gfx.h"
#include "mdinfo.h"
#include "fsa.h"
#include "menu.h"
#include "utils.h"

#include <string.h>
#include <unistd.h>

#define SLC_SIZE 0x20000000
#define STR_BUFF_SZ 0x120


int mlc_clone(int fsaHandle, int y_offset){
    int result = -1;

    MDReadInfo();
    MDBlkDrv *blkDrv = MDGetBlkDrv(0);
    uint64_t mlc_num_blocks = blkDrv->params.numBlocks;
    uint32_t mlc_block_size = blkDrv->params.blockSize;
    uint64_t mlc_size = mlc_num_blocks * mlc_block_size;

    MDBlkDrv *sdBlkDrv = MDGetBlkDrv(1);
    if(mlc_block_size != sdBlkDrv->params.blockSize){
        gfx_set_font_color(COLOR_ERROR);
        gfx_printf(16, y_offset, 0, "SD card has wrong block size %lu", sdBlkDrv->params.blockSize);
        return -1;
    }
    gfx_printf(16, y_offset, 0, "MLC LBAs: 0x%llX", mlc_num_blocks);
    y_offset+=20;
    if(mlc_num_blocks > sdBlkDrv->params.numBlocks){
        gfx_set_font_color(COLOR_ERROR);
        gfx_printf(16, y_offset, 0, "SD card to small %llu blocks but %llu block required", sdBlkDrv->params.numBlocks, mlc_num_blocks);
        return -1;
    }
    if(((mlc_num_blocks < (0x3a30000-0x10000)) && (sdBlkDrv->params.numBlocks>=0x3a30000)) || //MLC < 32GB but SD >=32GB
        ((mlc_num_blocks < (0x7478000-0x10000)) && (sdBlkDrv->params.numBlocks>=0x7478000))){ //MLC < 64GB but SD >=64GB
        gfx_set_font_color(COLOR_ERROR);
        gfx_print(16, y_offset, 0, "SD card to big");
        return -1;
    }

    size_t buffer_size_lba = 128;
    size_t buffer_size = mlc_block_size * buffer_size_lba;

    
    void* io_buffer = IOS_HeapAllocAligned(CROSS_PROCESS_HEAP_ID, buffer_size, 0x40);
    if (!io_buffer) {
        gfx_set_font_color(COLOR_ERROR);
        gfx_print(16, y_offset, 0, "Out of memory!");
        return -1;
    }

    int fsa_raw_handle = 0xFFFFFFFF;
    int fsa_raw_open_result = 0xFFFFFFFF;

    while (fsa_raw_open_result < 0)
    {
      // Open target device
      fsa_raw_open_result = FSA_RawOpen(fsaHandle, "/dev/mlc01", &fsa_raw_handle);
      usleep(1000);
    }

    gfx_print(20, y_offset, GfxPrintFlag_ClearBG, "Open SDcard");
    int fsa_raw_dest = 0;
    
    do{
      // Open target device
      fsa_raw_open_result = FSA_RawOpen(fsaHandle, "/dev/sdcard01", &fsa_raw_dest);
      usleep(1000);
    } while (fsa_raw_open_result < 0);

    y_offset += 20;

    int print_counter = 0;
    int mlc_result = 0;
    uint32_t read_errors2 = 0;
    uint32_t bad_blocks = 0;
    uint64_t lba = 0;
    uint8_t color = 0;
    do
    {
        uint64_t remaining_lbas = mlc_num_blocks - lba;
        if ( remaining_lbas < buffer_size_lba){
            buffer_size_lba = remaining_lbas;
            buffer_size = buffer_size_lba * mlc_block_size; 
        }
        //! print only every 4th time
        if(print_counter-- == 0)
        {
            SMC_SetNotificationLED(color?NOTIF_LED_BLUE:NOTIF_LED_ORANGE);
            color=!color;
            print_counter = 40;
            gfx_printf(20, y_offset, GfxPrintFlag_ClearBG, "mlc         = %011llu / %011llu, mlc res %08X, errors %lu, bad sectors %lu", lba * mlc_block_size, mlc_size, mlc_result, read_errors2, bad_blocks);
        }

        mlc_result = FSA_RawRead(fsaHandle, io_buffer, mlc_block_size, buffer_size_lba, lba, fsa_raw_handle);

        //! retry 5 times as there are read failures in several places
        if(mlc_result)
        {
            read_errors2++;
            gfx_printf(20, y_offset + 20, 0, "mlc_result: %d", mlc_result);
            memset(io_buffer, 0xbaad, buffer_size);
            //read one sector at a time
            for(uint64_t s = 0; s < buffer_size_lba; s++){
                int retry;
                for(retry=0; mlc_result && (retry < 5); retry++){
                    usleep(1000);
                    mlc_result = FSA_RawRead(fsaHandle, io_buffer, mlc_block_size, 1, lba + s, fsa_raw_handle);
                }
                if(mlc_result){
                    bad_blocks++;
                }
            }
            print_counter = 0; // print errors directly
        }


        memset(io_buffer, 0xbaad, buffer_size);
        
        int try = 0;
        do{
            mlc_result = FSA_RawRead(fsaHandle, io_buffer, mlc_block_size, buffer_size_lba, lba, fsa_raw_handle);
            try++;
            if(mlc_result)
                usleep(1000);
        } while(mlc_result && (try < 5));

        //! retry 5 times as there are read failures in several places
        if(mlc_result)
        {
            bad_blocks++;
            read_errors2++;
            gfx_printf(20, y_offset + 20, 0, "mlc_result: %d", mlc_result);
            for(uint64_t s = 0; s < buffer_size_lba; s++){
                usleep(1000);
                mlc_result = FSA_RawRead(fsaHandle, io_buffer, mlc_block_size, 1, lba + s, fsa_raw_handle);
            }
            print_counter = 0; // print errors directly
        }

        int write_result = FSA_RawWrite(fsaHandle, io_buffer, mlc_block_size, buffer_size_lba, lba, fsa_raw_dest);
        if (write_result) {
            gfx_printf(20, y_offset + 20, GfxPrintFlag_ClearBG, "mlc: Failed to write %d bytes to file (result: -%08X)!", buffer_size, -write_result);
            goto error;
        }         
        lba += buffer_size_lba;
    }
    while(lba < mlc_num_blocks); //! TODO: make define MLC32_SECTOR_COUNT:

    result = 0;

error:
    IOS_HeapFree(CROSS_PROCESS_HEAP_ID, io_buffer);
    if (fsa_raw_dest) {
        FSA_RawClose(fsaHandle, fsa_raw_dest);
    }
    FSA_RawClose(fsaHandle, fsa_raw_handle);
    // last print to show "done"
    gfx_printf(20, y_offset, GfxPrintFlag_ClearBG, "mlc         = %011llu / %011llu, res %08X, errors %lu, bad sectors %lu", lba * mlc_block_size, mlc_size, mlc_result, read_errors2, bad_blocks);

    SMC_SetNotificationLED(NOTIF_LED_RED | NOTIF_LED_BLUE);
    return result;
}

static void ssleep(uint32_t s){
    usleep(s * 1000 * 1000);
}

static void check_result(int res, int y_offset){
    if (res) {
        gfx_set_font_color(COLOR_ERROR);
        gfx_printf(160, y_offset, 0, "Error %x", res);
        waitButtonInput();
        gfx_set_font_color(COLOR_PRIMARY);
    }
}
 

int unmount_slc(int fsaHandle, int y_offset){
    int res = FSA_FlushVolume(fsaHandle, "/vol/system");

    if (res != 0) {
        gfx_set_font_color(COLOR_ERROR);
        gfx_printf(
            20, y_offset, GfxPrintFlag_ClearBG,
            "SLC flush failed: %08X", res
        );
        return res;
    }

    res = -1;
    for(uint8_t i=0; res && (i< 10); i++){
        gfx_print(20, y_offset, GfxPrintFlag_ClearBG, "Waiting for System to settle...");
        ssleep(5);
        gfx_printf(20, y_offset, GfxPrintFlag_ClearBG, "Unmounting SLC...");
        res = FSA_Unmount(fsaHandle, "/vol/system", 0);
    }
    check_result(res, y_offset);
    return res; 
}

int unmount_mlc(int fsaHandle, int y_offset){
    int res = -1;
    for(uint8_t i=0; res && (i< 10); i++){
        gfx_print(20, y_offset, GfxPrintFlag_ClearBG, "Waiting for System to settle...");
        ssleep(5);
        gfx_printf(20, y_offset, GfxPrintFlag_ClearBG, "Unmounting MLC...");
        res = FSA_Unmount(fsaHandle, "/vol/storage_mlc01", 2);
    }
    check_result(res, y_offset);
    return res;
}


//mlc_end in bytes
static int mlc_log_write(
    int fsaHandle, int logfile, char *buffer
) {
    size_t length = strnlen(buffer, STR_BUFF_SZ);

    if (length == STR_BUFF_SZ)
        return -1;

    int written = FSA_WriteFile(
        fsaHandle, buffer, 1, length, logfile, 0
    );

    return written == (int)length ? 0 : -1;
}

static int mlc_finish_part(
    int fsaHandle, int *file, uint32_t expected_size
) {
    FSStat stat;
    int result = 0;

    if (*file < 0)
        return -1;

    if (FSA_FlushFile(fsaHandle, *file) != 0)
        result = -1;

    if (FSA_StatFile(fsaHandle, *file, &stat) != 0) {
        result = -1;
    } else if (stat.size != expected_size) {
        result = -1;
    }

    if (FSA_CloseFile(fsaHandle, *file) != 0)
        result = -1;

    *file = -1;

    return result;
}

static void mlc_remember_error(
    char *buffer, const char *message
)
{
    if (!buffer[0])
        snprintf(buffer, 101, "%s", message);
}

static int mlc_dump(
    int fsaHandle, int y_offset, int *progress_started
){
    yasnd_dump_progress_t progress_ctx;
    int progress_active = 0;
    char first_error[101] = {0};
    int result = -1;
    int logfile = -1;
    int file = -1;
    int fsa_raw_handle = -1;
    int fsa_raw_open_result = -1;
    int print_counter = 0;
    int current_file_index = 0;
    uint32_t part_bytes = 0;
    int mlc_result = 0;
    uint32_t read_errors2 = 0;
    uint32_t bad_blocks = 0;
    uint64_t lba = 0;
    uint8_t color = 0;
    char *str_buffer = NULL;
    char value_a[YASND_U64_DEC_SIZE];
    char value_b[YASND_U64_DEC_SIZE];
    char sector_hex[YASND_U64_HEX_SIZE];

    MDReadInfo();
    MDBlkDrv *blkDrv = MDGetBlkDrv(0);

    if (!blkDrv ||
        blkDrv->params.device_type != SAL_DEVICE_TYPE_MLC) {
        gfx_set_font_color(COLOR_ERROR);
        gfx_print(20, y_offset, 0,
                  "MLC device not found!");
        return -1;
    }
    uint64_t mlc_num_blocks = blkDrv->params.numBlocks;
    uint32_t mlc_block_size = blkDrv->params.blockSize;
    if (mlc_num_blocks == 0 ||
        mlc_block_size != 512 ||
        mlc_num_blocks > UINT64_MAX / mlc_block_size ||
        mlc_num_blocks > YASND_PROGRESS_MAX_BYTES / mlc_block_size ||
        mlc_num_blocks > YASND_METRICS_MAX_BYTES / mlc_block_size) {
        gfx_set_font_color(COLOR_ERROR);
        gfx_print(20, y_offset, 0,
                  "Invalid or unsupported MLC geometry!");
        return -1;
    }

    uint64_t mlc_size = mlc_num_blocks * mlc_block_size;

    size_t buffer_size_lba = 128;
    size_t buffer_size = mlc_block_size * buffer_size_lba;

    
    void* io_buffer = IOS_HeapAllocAligned(CROSS_PROCESS_HEAP_ID, buffer_size, 0x40);
    if (!io_buffer) {
        gfx_set_font_color(COLOR_ERROR);
        gfx_print(16, y_offset, 0, "Out of memory!");
        return -1;
    }
    
    str_buffer = IOS_HeapAllocAligned(CROSS_PROCESS_HEAP_ID, STR_BUFF_SZ, 0x40);
    if (!str_buffer) {
        gfx_set_font_color(COLOR_ERROR);
        mlc_remember_error(first_error, "Out of memory!");
        goto error;
    }

    int res = FSA_OpenFile(fsaHandle, "/vol/storage_recovsd/mlc.log", "w", &logfile);
    if (res < 0) {
        logfile = -1;
        mlc_remember_error(first_error, "Failed to open mlc.log!");
        goto error;
    }

    yasnd_u64_dec(mlc_num_blocks, value_a);
    yasnd_u64_dec(mlc_size, value_b);

    snprintf(
        str_buffer, STR_BUFF_SZ,
        "MLC sectors: %s\nSector size: %lu\nExpected bytes: %s\n",
        value_a, mlc_block_size, value_b
    );

    if (mlc_log_write(fsaHandle, logfile, str_buffer) != 0) {
        mlc_remember_error(
            first_error, "MLC geometry log write failed!"
        );
        goto error;
    }

    const uint16_t mid = blkDrv->params.mid_prv >> 16;
    snprintf(str_buffer, STR_BUFF_SZ, "mid: %X\n", mid);
    if (mlc_log_write(fsaHandle, logfile, str_buffer) != 0) {
        mlc_remember_error(first_error, "MLC log write failed!");
        goto error;
    }

    uint32_t cid[4];
    res = MDGetCID(blkDrv->deviceId, cid);
    if (res == 0) {
        snprintf(str_buffer, STR_BUFF_SZ, "CID: %08lx%08lx%08lx%08lx\n", cid[0], cid[1], cid[2], cid[3]);
        if (mlc_log_write(fsaHandle, logfile, str_buffer) != 0) {
            mlc_remember_error(first_error, "MLC log write failed!");
            goto error;
        }
    }

    for (int attempt = 0; attempt < 10; attempt++) {
        fsa_raw_open_result = FSA_RawOpen(
            fsaHandle, "/dev/mlc01", &fsa_raw_handle
        );

        if (fsa_raw_open_result == 0)
            break;

        fsa_raw_handle = -1;
        ssleep(1);
    }

    if (fsa_raw_open_result != 0) {
        snprintf(
            first_error, sizeof(first_error),
            "Failed to open MLC: %d",
            fsa_raw_open_result
        );
        goto error;
    }

    if (progress_started) {
        if (yasnd_dump_progress_begin(
                &progress_ctx, mlc_size
            ) != 0) {
            mlc_remember_error(
                first_error, "Progress initialization failed!"
            );
            goto error;
        }

        progress_active = 1;
        *progress_started = 1;
    }

    do
    {
        uint64_t remaining_lbas = mlc_num_blocks - lba;
        if ( remaining_lbas < buffer_size_lba){
            buffer_size_lba = remaining_lbas;
            buffer_size = buffer_size_lba * mlc_block_size; 
        }
        if (file < 0) {
            part_bytes = 0;
            snprintf(str_buffer, STR_BUFF_SZ, "/vol/storage_recovsd/mlc.bin.part%02d", ++current_file_index);
            int res = FSA_OpenFile(fsaHandle, str_buffer, "w", &file);
            if (res < 0) {
                file = -1;
                snprintf(
                    first_error, sizeof(first_error),
                    "Failed to open backup part %d: %d",
                    current_file_index, res
                );
                goto error;
            }
        }
        /* Preserve the original LED activity. */
        if (print_counter-- == 0) {
            SMC_SetNotificationLED(
                color ? NOTIF_LED_BLUE : NOTIF_LED_ORANGE
            );
            color = !color;
            print_counter = 40;

            if (!progress_started) {
                yasnd_u64_dec_pad(
                    lba * mlc_block_size, 11, value_a
                );
                yasnd_u64_dec_pad(
                    mlc_size, 11, value_b
                );

                gfx_set_font_color(COLOR_PRIMARY);
                gfx_printf(
                    20, y_offset, GfxPrintFlag_ClearBG,
                    "MLC: %s / %s bytes",
                    value_a, value_b
                );
            }
        }

        memset(io_buffer, 0xbaad, buffer_size);
        
        int try = 0;
        do{
            mlc_result = FSA_RawRead(fsaHandle, io_buffer, mlc_block_size, buffer_size_lba, lba, fsa_raw_handle);
            try++;

            if (progress_active && yasnd_dump_progress_tick(
                    &progress_ctx,
                    lba * mlc_block_size,
                    read_errors2, bad_blocks,
                    0
                ) != 0) {
                mlc_remember_error(first_error, "Progress calculation failed!");
                goto error;
            }
            if(mlc_result)
                usleep(1000);
        }while(mlc_result && (try < 5));

        if(try>1){
            yasnd_u64_hex(lba, 8, sector_hex);
            snprintf(str_buffer, STR_BUFF_SZ, "%s;%u;%u\n",
                     sector_hex, (unsigned int)try,
                     (unsigned int)mlc_result);
            if (mlc_log_write(fsaHandle, logfile, str_buffer) != 0) {
                mlc_remember_error(first_error, "MLC log write failed!");
                goto error;
            }
        }

        //! retry 5 times as there are read failures in several places
        if(mlc_result)
        {
            read_errors2++;

            if (progress_active) {
                yasnd_progress_ui_set_message(
                    "Recovering block sector by sector...",
                    COLOR_PRIMARY
                );
            }

            if (progress_active && yasnd_dump_progress_tick(
                    &progress_ctx,
                    lba * mlc_block_size,
                    read_errors2, bad_blocks,
                    1
                ) != 0) {
                mlc_remember_error(first_error, "Progress calculation failed!");
                goto error;
            }
            // Retry each sector at its correct buffer offset.
            for (uint64_t s = 0; s < buffer_size_lba; s++) {
                int sector_try = 0;

                do {
                    usleep(1000);

                    mlc_result = FSA_RawRead(
                        fsaHandle,
                        (uint8_t *)io_buffer + s * mlc_block_size,
                        mlc_block_size,
                        1,
                        lba + s,
                        fsa_raw_handle
                    );

                    sector_try++;

                    if (progress_active && yasnd_dump_progress_tick(
                            &progress_ctx,
                            lba * mlc_block_size,
                            read_errors2, bad_blocks,
                            0
                        ) != 0) {
                        mlc_remember_error(first_error, "Progress calculation failed!");
                        goto error;
                    }
                } while (mlc_result && sector_try < 5);

                if (mlc_result) {
                    bad_blocks++;
                    yasnd_u64_hex(lba + s, 8, sector_hex);

                    snprintf(
                        first_error, sizeof(first_error),
                        "Unreadable sector: %s",
                        sector_hex
                    );
                }

                if (sector_try > 1 || mlc_result) {
                    yasnd_u64_hex(lba + s, 8, sector_hex);
                    snprintf(
                        str_buffer, STR_BUFF_SZ,
                        "Sector %s; attempts=%d; result=%d\n",
                        sector_hex, sector_try, mlc_result
                    );

                    if (mlc_log_write(fsaHandle, logfile, str_buffer) != 0) {
                        mlc_remember_error(first_error, "MLC log write failed!");
                        goto error;
                    }
                }

                if (mlc_result)
                    goto error;
            }

            yasnd_u64_hex(lba, 8, sector_hex);

            snprintf(
                str_buffer, STR_BUFF_SZ,
                "Block %s recovered sector by sector\n",
                sector_hex
            );

            if (mlc_log_write(fsaHandle, logfile, str_buffer) != 0) {
                mlc_remember_error(first_error, "MLC log write failed!");
                goto error;
            }

            if (progress_active)
                yasnd_progress_ui_set_message(
                    NULL, COLOR_PRIMARY
                );

            print_counter = 0;
        }
        int write_result = FSA_WriteFile(fsaHandle, io_buffer, 1, buffer_size, file, 0);
        if (write_result != buffer_size) {
            snprintf(
                first_error, sizeof(first_error),
                "SD write failed: expected %u, result %d",
                (unsigned int)buffer_size, write_result
            );
            goto error;
        }         
        part_bytes += buffer_size;
        lba += buffer_size_lba;

        if (progress_active && lba == mlc_num_blocks) {
            if (yasnd_dump_progress_state(
                    &progress_ctx,
                    lba * mlc_block_size,
                    read_errors2, bad_blocks,
                    YASND_UI_FINALIZING
                ) != 0) {
                mlc_remember_error(first_error, "Finalization state failed!");
                goto error;
            }
        } else {
            if (progress_active && yasnd_dump_progress_tick(
                    &progress_ctx,
                    lba * mlc_block_size,
                    read_errors2, bad_blocks,
                    0
                ) != 0) {
                mlc_remember_error(first_error, "Progress calculation failed!");
                goto error;
            }
        }
        //split every 2GB because of FAT32
        if ((lba * mlc_block_size % 0x80000000) == 0) {
            if (mlc_finish_part(
                    fsaHandle, &file, part_bytes
                ) != 0) {
                snprintf(
                    first_error, sizeof(first_error),
                    "Part %d verification failed!",
                    current_file_index
                );
                goto error;
            }

            snprintf(
                str_buffer, STR_BUFF_SZ,
                "Part %02d verified: %lu bytes\n",
                current_file_index, part_bytes
            );

            if (mlc_log_write(
                    fsaHandle, logfile, str_buffer
                ) != 0) {
                mlc_remember_error(first_error, "Part log write failed!");
                goto error;
            }
        }
    }
    while(lba < mlc_num_blocks); //! TODO: make define MLC32_SECTOR_COUNT:

    // Verify the final partial file.
    if (file >= 0) {
        if (mlc_finish_part(
                fsaHandle, &file, part_bytes
            ) != 0) {
            mlc_remember_error(
                first_error, "Final part verification failed!"
            );
            goto error;
        }

        snprintf(
            str_buffer, STR_BUFF_SZ,
            "Part %02d verified: %lu bytes\n",
            current_file_index, part_bytes
        );

        if (mlc_log_write(
                fsaHandle, logfile, str_buffer
            ) != 0) {
            mlc_remember_error(first_error, "Part log write failed!");
            goto error;
        }
    }

    result = 0;

error:
    if (file >= 0) {
        if (FSA_CloseFile(fsaHandle, file) != 0) {
            mlc_remember_error(first_error, "Backup part close failed!");
            result = -1;
        }
        file = -1;
    }

    if (fsa_raw_handle >= 0) {
        if (FSA_RawClose(fsaHandle, fsa_raw_handle) != 0) {
            mlc_remember_error(first_error, "MLC close failed!");
            result = -1;
        }
        fsa_raw_handle = -1;
    }

    if (lba != mlc_num_blocks || bad_blocks != 0) {
        mlc_remember_error(first_error, "MLC data incomplete!");
        result = -1;
    }

    if (logfile >= 0 && str_buffer) {
        yasnd_u64_dec(lba * mlc_block_size, value_a);
        yasnd_u64_dec(mlc_size, value_b);

        snprintf(
            str_buffer, STR_BUFF_SZ,
            "\nBytes written: %s / %s\n"
            "Fallback blocks: %lu\n"
            "Unreadable sectors: %lu\n"
            "Data result: %s\n",
            value_a,
            value_b,
            read_errors2,
            bad_blocks,
            result == 0 ? "COMPLETE" : "INCOMPLETE"
        );

        if (mlc_log_write(
                fsaHandle, logfile, str_buffer
            ) != 0) {
            mlc_remember_error(first_error, "Final log write failed!");
            result = -1;
        }

        if (FSA_FlushFile(fsaHandle, logfile) != 0) {
            mlc_remember_error(first_error, "Log synchronization failed!");
            result = -1;
        }

        if (FSA_CloseFile(fsaHandle, logfile) != 0) {
            mlc_remember_error(first_error, "Log close failed!");
            result = -1;
        }
    }

    if (FSA_FlushVolume(
            fsaHandle, "/vol/storage_recovsd"
        ) != 0) {
        mlc_remember_error(first_error, "SD synchronization failed!");
        result = -1;
    }

    if (str_buffer)
        IOS_HeapFree(CROSS_PROCESS_HEAP_ID, str_buffer);

    IOS_HeapFree(CROSS_PROCESS_HEAP_ID, io_buffer);

    if (progress_active) {
        if (yasnd_dump_progress_state(
                &progress_ctx,
                lba * mlc_block_size,
                read_errors2, bad_blocks,
                result == 0
                    ? YASND_UI_SUCCESS
                    : YASND_UI_FAILED
            ) != 0) {
            mlc_remember_error(first_error, "Final progress state failed!");
            result = -1;
            yasnd_progress_ui_set_state(YASND_UI_FAILED);
        }

        yasnd_progress_ui_clear_messages();

        if (result == 0) {
            yasnd_progress_ui_set_message(
                "All part sizes checked. Files synchronized.",
                COLOR_PRIMARY
            );
        } else {
            yasnd_progress_ui_set_message(
                first_error[0]
                    ? first_error
                    : "Unknown backup error!",
                COLOR_ERROR
            );
        }
    } else if (result == 0) {
        gfx_set_font_color(COLOR_SUCCESS);
        gfx_print(
            20, y_offset, GfxPrintFlag_ClearBG,
            "MLC DUMP COMPLETE"
        );
    } else {
        gfx_set_font_color(COLOR_ERROR);

        gfx_print(
            20, y_offset, 0,
            first_error[0]
                ? first_error
                : "MLC backup initialization failed!"
        );

        gfx_print(
            20, y_offset + 20, 0,
            "MLC DUMP FAILED - DO NOT RESTORE"
        );
    }

    gfx_set_font_color(COLOR_PRIMARY);

    SMC_SetNotificationLED(
        result == 0 ? NOTIF_LED_BLUE : NOTIF_LED_RED
    );

    return result;
}

int slc_dump(int fsaHandle, int y_offset, char *filename){
    int result = -1;
    uint64_t slc_size = SLC_SIZE;
    size_t buffer_size = 2048;

    void* io_buffer = IOS_HeapAllocAligned(CROSS_PROCESS_HEAP_ID, buffer_size, 0x40);
    if (!io_buffer) {
        gfx_set_font_color(COLOR_ERROR);
        gfx_print(16, y_offset, GfxPrintFlag_ClearBG, "Out of memory!");
        return -1;
    }

    char* str_buffer = IOS_HeapAllocAligned(CROSS_PROCESS_HEAP_ID, STR_BUFF_SZ, 0x40);
    if (!str_buffer) {
        gfx_set_font_color(COLOR_ERROR);
        gfx_print(16, y_offset, 0, "Out of memory!");
        goto error;
    }

    int logfile = 0;
    int res = FSA_OpenFile(fsaHandle, "/vol/storage_recovsd/slc.log", "w", &logfile);
    if (res < 0) {
        gfx_printf(20, y_offset, 0, "Failed to open slc.log for writing");
        goto error;
    }

    int fsa_raw_handle = 0xFFFFFFFF;
    int fsa_raw_open_result = 0xFFFFFFFF;

    while (fsa_raw_open_result < 0)
    {
      // Open target device
      fsa_raw_open_result = FSA_RawOpen(fsaHandle, "/dev/slc01", &fsa_raw_handle);
      usleep(1000);
    }

    int file = 0;
    res = FSA_OpenFile(fsaHandle, filename, "w", &file);
    if (res < 0) {
        gfx_set_font_color(COLOR_ERROR);
        gfx_printf(26, y_offset, GfxPrintFlag_ClearBG, "Failed to create slc.bin: %x", res);
        goto error;
    }

    int read_error = 0;
    int print_counter = 0;
    int slc_result = 0;
    uint64_t offset = 0;
    int local_retry = 0;
    uint8_t color = 0;
    do
    {
        SMC_SetNotificationLED(color?NOTIF_LED_BLUE:NOTIF_LED_ORANGE);
        //! print only every 4th time
        if(print_counter == 0)
        {
            print_counter = 40;
            gfx_printf(20, y_offset, GfxPrintFlag_ClearBG, "slc         = %09llu / %09llu, res %08X, error %d", offset, slc_size, slc_result, read_error);
        }
        else
        {
            --print_counter;
        }


        memset(io_buffer, 0xbaad, buffer_size);
        slc_result = FSA_RawRead(fsaHandle, io_buffer, 1, buffer_size, offset, fsa_raw_handle);

        //! retry 5 times as there are read failures in several places
        if(slc_result && (local_retry < 5))
        {
            gfx_printf(20, y_offset + 20, GfxPrintFlag_ClearBG, "slc_result: %d", slc_result);
            usleep(100);
            local_retry++;
            print_counter = 0; // print errors directly
            //snprintf(str_buffer, STR_BUFF_SZ, "%09llu;%u\n", offset, slc_result);
            snprintf(str_buffer, STR_BUFF_SZ, "Readerror: %05lX;%08X\n", (uint32_t)(offset / buffer_size), slc_result);
            FSA_WriteFile(fsaHandle, str_buffer, 1, strnlen(str_buffer, STR_BUFF_SZ), logfile, 0);
        }
        else
        {
            if(slc_result)
                read_error++;
            int write_result = FSA_WriteFile(fsaHandle, io_buffer, 1, buffer_size, file, 0);
            if (write_result != buffer_size) {
                gfx_printf(20, y_offset + 10, GfxPrintFlag_ClearBG, "slc: Failed to write %d bytes to file %s (result: %d)!", buffer_size, filename, write_result);
                goto error;
            }         
            offset += buffer_size;
            local_retry = 0;
        }
    }
    while(offset < slc_size);
    result = 0;

error:
    IOS_HeapFree(CROSS_PROCESS_HEAP_ID, io_buffer);
    if (file) {
         FSA_CloseFile(fsaHandle, file);
    }
    FSA_RawClose(fsaHandle, fsa_raw_handle);
    if(logfile)
        FSA_CloseFile(fsaHandle, logfile);
    // last print to show "done"
    gfx_printf(20, y_offset, GfxPrintFlag_ClearBG, "slc         = %09llu / %09llu, res %08X, error %d", offset, slc_size, slc_result, read_error);

    SMC_SetNotificationLED(NOTIF_LED_RED | NOTIF_LED_BLUE);
    return result;
}

static unsigned char dump_ascii_lower(unsigned char c)
{
    if (c >= 'A' && c <= 'Z')
        return c + ('a' - 'A');

    return c;
}

static int dump_name_equal(const char *a, const char *b)
{
    while (*a && *b) {
        if (dump_ascii_lower((unsigned char)*a) !=
            dump_ascii_lower((unsigned char)*b))
            return 0;

        a++;
        b++;
    }

    return *a == *b;
}

static int dump_name_starts_with(
    const char *name, const char *prefix
) {
    while (*prefix) {
        if (!*name)
            return 0;

        if (dump_ascii_lower((unsigned char)*name) !=
            dump_ascii_lower((unsigned char)*prefix))
            return 0;

        name++;
        prefix++;
    }

    return 1;
}

static int dump_check_existing_files(
    int fsaHandle, int y_offset
) {
    int dir = -1;
    FSDirectoryEntry entry;
    int result = -1;

    int res = FSA_OpenDir(
        fsaHandle, "/vol/storage_recovsd", &dir
    );

    if (res != 0) {
        gfx_set_font_color(COLOR_ERROR);
        gfx_print(20, y_offset, 0,
                  "Cannot read SD directory!");
        return -1;
    }

    while ((res = FSA_ReadDir(
                fsaHandle, dir, &entry
            )) >= 0) {

        entry.name[sizeof(entry.name) - 1] = '\0';

        if (dump_name_equal(entry.name, "mlc.log") ||
            dump_name_equal(entry.name, "mlc.bin") ||
            dump_name_starts_with(entry.name, "mlc.bin.part") ||
            dump_name_equal(entry.name, "slc.bin") ||
            dump_name_equal(entry.name, "slc1.bin") ||
            dump_name_equal(entry.name, "slc2.bin") ||
            dump_name_equal(entry.name, "slc.log")) {

            gfx_set_font_color(COLOR_ERROR);

            gfx_print(
                20, y_offset, GfxPrintFlag_ClearBG,
                "Existing backup detected!"
            );

            gfx_printf(
                20, y_offset + 20, GfxPrintFlag_ClearBG,
                "File: %s", entry.name
            );

            goto cleanup;
        }
    }

    if (res != END_OF_DIR) {
        gfx_set_font_color(COLOR_ERROR);
        gfx_printf(
            20, y_offset, GfxPrintFlag_ClearBG,
            "SD directory read failed: %08X", res
        );
        goto cleanup;
    }

    result = 0;

cleanup:
    if (FSA_CloseDir(fsaHandle, dir) != 0)
        result = -1;

    return result;
}

static int dump_check_free_space(
    int fsaHandle, int y_offset, int full_dump
) {
    const uint64_t margin = 64ULL * 1024 * 1024;
    const uint64_t slc_extra = full_dump
        ? 2ULL * 0x20000000
        : 0;

    MDReadInfo();
    MDBlkDrv *blkDrv = MDGetBlkDrv(0);

    if (!blkDrv ||
        blkDrv->params.device_type != SAL_DEVICE_TYPE_MLC ||
        blkDrv->params.numBlocks == 0 ||
        blkDrv->params.blockSize != 512) {

        gfx_set_font_color(COLOR_ERROR);
        gfx_print(
            20, y_offset, GfxPrintFlag_ClearBG,
            "Invalid MLC geometry!"
        );
        return -1;
    }

    uint64_t sectors = blkDrv->params.numBlocks;

    if (sectors >
        (UINT64_MAX - slc_extra - margin) / 512ULL)
        return -1;

    uint64_t mlc_size = sectors * 512ULL;
    uint64_t required = mlc_size + slc_extra + margin;

    uint32_t space_words[2] = {0, 0};

    int res = FSA_GetDeviceInfo(
        fsaHandle,
        "/vol/storage_recovsd",
        0,
        space_words
    );

    if (res != 0) {
        gfx_set_font_color(COLOR_ERROR);
        gfx_printf(
            20, y_offset, GfxPrintFlag_ClearBG,
            "SD free space query failed: %08X", res
        );
        return -1;
    }

    uint64_t free_space =
        ((uint64_t)space_words[0] << 32) |
        space_words[1];

    char mlc_text[YASND_U64_DEC_SIZE];
    char free_text[YASND_U64_DEC_SIZE];
    char required_text[YASND_U64_DEC_SIZE];

    yasnd_u64_dec(mlc_size / 1048576ULL, mlc_text);
    yasnd_u64_dec(free_space / 1048576ULL, free_text);
    yasnd_u64_dec(required / 1048576ULL, required_text);

    gfx_set_font_color(COLOR_PRIMARY);

    gfx_printf(
        20, y_offset, GfxPrintFlag_ClearBG,
        "MLC size: %s MiB",
        mlc_text
    );

    gfx_printf(
        20, y_offset + 20, GfxPrintFlag_ClearBG,
        "SD free: %s MiB",
        free_text
    );

    gfx_printf(
        20, y_offset + 40, GfxPrintFlag_ClearBG,
        "Required: %s MiB",
        required_text
    );

    if (free_space < required) {
        gfx_set_font_color(COLOR_ERROR);
        gfx_print(
            20, y_offset + 60,
            GfxPrintFlag_ClearBG,
            "NOT ENOUGH FREE SPACE!"
        );
        return -1;
    }

    gfx_set_font_color(COLOR_SUCCESS);

    gfx_print(
        20, y_offset + 60,
        GfxPrintFlag_ClearBG,
        "SD SPACE CHECK PASSED"
    );

    ssleep(3);

    gfx_set_font_color(COLOR_PRIMARY);

    return 0;
}

int dump_mlc_only(int fsaHandle, int *progress_started){
    if (progress_started)
        *progress_started = 0;

    int res = dump_check_existing_files(fsaHandle, 30);

    if (res != 0)
        return res;

    res = dump_check_free_space(fsaHandle, 30, 0);

    if (res != 0)
        return res;

    res = unmount_mlc(fsaHandle, 30);

    if (res != 0)
        return res;

    ssleep(10);

    res = unmount_slc(fsaHandle, 50);

    if (res != 0)
        return res;

    return mlc_dump(fsaHandle, 90, progress_started);
}

int dump_nand_complete(int fsaHandle){
    int res = dump_check_existing_files(fsaHandle, 30);

    if (res != 0)
        return res;

    res = dump_check_free_space(fsaHandle, 30, 1);

    if (res != 0)
        return res;

    res = unmount_mlc(fsaHandle, 30);

    if (res != 0)
        return res;

    ssleep(10);

    res = unmount_slc(fsaHandle, 50);

    if (res != 0)
        return res;

    res = slc_dump(
        fsaHandle, 75,
        "/vol/storage_recovsd/slc1.bin"
    );

    if (res != 0)
        return res;

    res = mlc_dump(fsaHandle, 125, NULL);

    if (res != 0)
        return res;

    res = slc_dump(
        fsaHandle, 175,
        "/vol/storage_recovsd/slc2.bin"
    );

    if (res != 0)
        return res;

    return FSA_FlushVolume(
        fsaHandle, "/vol/storage_recovsd"
    );
}