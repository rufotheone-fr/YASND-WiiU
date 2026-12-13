#include <stdio.h>
#include <stdint.h>
#include <inttypes.h>
#include <string.h>

#include "yasnd_clock.h"
#include "yasnd_metrics.h"
#include "yasnd_format.h"

int main(void)
{
    char command;
    yasnd_clock_t clock;

    yasnd_clock_init(&clock, 0);

    while (scanf(" %c", &command) == 1) {

        if (command == 'I' || command == 'U') {
            uint32_t ticks;

            if (scanf("%" SCNu32, &ticks) != 1)
                return 1;

            if (command == 'I')
                yasnd_clock_init(&clock, ticks);
            else
                yasnd_clock_update(&clock, ticks);

            printf(
                "%" PRIu64 " %" PRIu64 "\n",
                yasnd_clock_elapsed_ticks(&clock),
                yasnd_clock_elapsed_ms(&clock)
            );
        }

        else if (command == 'M') {
            uint64_t total, written, elapsed;

            if (scanf(
                "%" SCNu64 " %" SCNu64 " %" SCNu64,
                &total, &written, &elapsed
            ) != 3)
                return 2;

            struct {
                uint64_t before;
                yasnd_metrics_t value;
                uint64_t after;
            } guarded;

            memset(&guarded, 0xA5, sizeof(guarded));

            unsigned char original[sizeof(guarded.value)];

            memcpy(
                original,
                &guarded.value,
                sizeof(original)
            );

            int result = yasnd_metrics_calculate(
                total, written, elapsed,
                &guarded.value
            );

            if (guarded.before !=
                    UINT64_C(0xA5A5A5A5A5A5A5A5) ||
                guarded.after !=
                    UINT64_C(0xA5A5A5A5A5A5A5A5))
                return 3;

            if (result != 0) {
                if (memcmp(
                    original,
                    &guarded.value,
                    sizeof(original)
                ) != 0)
                    return 4;

                puts("INVALID");
            } else {
                printf(
                    "%" PRIu64 " %" PRIu64
                    " %" PRIu64 " %u %u\n",
                    guarded.value.elapsed_seconds,
                    guarded.value.speed_mib_hundredths,
                    guarded.value.eta_seconds,
                    (unsigned int)guarded.value.speed_valid,
                    (unsigned int)guarded.value.eta_valid
                );
            }
        }

        else if (command == 'D') {
            uint64_t seconds;

            if (scanf("%" SCNu64, &seconds) != 1)
                return 5;

            unsigned char buffer[
                YASND_DURATION_SIZE + 2
            ];

            memset(buffer, 0xA5, sizeof(buffer));

            char *text = (char *)&buffer[1];

            yasnd_duration(seconds, text);

            if (buffer[0] != 0xA5 ||
                buffer[sizeof(buffer) - 1] != 0xA5)
                return 6;

            if (!memchr(
                text, 0, YASND_DURATION_SIZE
            ))
                return 7;

            puts(text);
        }

        else if (command == 'N') {
            if (yasnd_metrics_calculate(
                100, 50, 5000, NULL
            ) != -1)
                return 8;

            puts("NULL OK");
        }

        else {
            return 9;
        }
    }

    return 0;
}
