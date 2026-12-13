#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <inttypes.h>
#include "yasnd_format.h"

int main(void)
{
    uint64_t value;
    unsigned int width;

    while (scanf("%" SCNu64 " %u", &value, &width) == 2) {
        char dec[23];
        char pad[23];
        char hex[19];

        memset(dec, 0x5A, sizeof(dec));
        memset(pad, 0x5A, sizeof(pad));
        memset(hex, 0x5A, sizeof(hex));

        yasnd_u64_dec(value, dec + 1);
        yasnd_u64_dec_pad(value, width, pad + 1);
        yasnd_u64_hex(value, width, hex + 1);

        if (dec[0] != 0x5A || dec[22] != 0x5A ||
            pad[0] != 0x5A || pad[22] != 0x5A ||
            hex[0] != 0x5A || hex[18] != 0x5A) {
            fprintf(stderr, "Buffer overflow\n");
            return 1;
        }

        if (!memchr(dec + 1, 0, 21) ||
            !memchr(pad + 1, 0, 21) ||
            !memchr(hex + 1, 0, 17)) {
            fprintf(stderr, "Missing terminator\n");
            return 1;
        }

        printf("%s %s %s\n", dec + 1, pad + 1, hex + 1);
    }

    return 0;
}
