#include "yasnd_progress.h"

#include <stdio.h>
#include <stdint.h>
#include <inttypes.h>
#include <string.h>

int main(void)
{
    uint64_t total, written;
    uint32_t width, percent;

    if (yasnd_progress_calculate(100, 50, NULL) != -1)
        return 1;

    while (scanf(
        "%" SCNu64 " %" SCNu64
        " %" SCNu32 " %" SCNu32,
        &total, &written, &width, &percent
    ) == 4) {
        struct {
            uint64_t before;
            yasnd_progress_t value;
            uint64_t after;
        } guarded;

        unsigned char original[sizeof(guarded.value)];

        memset(&guarded, 0xA5, sizeof(guarded));

        memcpy(
            original,
            &guarded.value,
            sizeof(original)
        );

        int result = yasnd_progress_calculate(
            total, written, &guarded.value
        );

        if (guarded.before != UINT64_C(0xA5A5A5A5A5A5A5A5) ||
            guarded.after != UINT64_C(0xA5A5A5A5A5A5A5A5))
            return 2;

        uint32_t bar = yasnd_progress_bar_width(
            percent, width
        );

        if (result != 0) {
            if (result != -1)
                return 3;

            if (memcmp(
                original,
                &guarded.value,
                sizeof(original)
            ) != 0)
                return 4;

            printf("INVALID %" PRIu32 "\n", bar);
            continue;
        }

        yasnd_progress_t *p = &guarded.value;

        printf(
            "%" PRIu64 " %" PRIu64 " %" PRIu64 " "
            "%" PRIu32 " "
            "%" PRIu64 " %" PRIu64 " "
            "%" PRIu64 " %" PRIu64 " "
            "%" PRIu64 " %" PRIu64 " %" PRIu64 " "
            "%" PRIu32 "\n",
            p->total_bytes,
            p->written_bytes,
            p->remaining_bytes,
            p->percent_tenths,
            p->total_parts,
            p->started_parts,
            p->written_mib,
            p->total_mib,
            p->written_gib_hundredths,
            p->total_gib_hundredths,
            p->remaining_gib_hundredths,
            bar
        );
    }

    return 0;
}
