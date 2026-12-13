#include "yasnd_format.h"

void yasnd_u64_dec_pad(uint64_t value,
                       unsigned int width,
                       char out[YASND_U64_DEC_SIZE])
{
    char reversed[20];
    unsigned int length = 0;
    unsigned int i;

    if (width > 20)
        width = 20;

    do {
        reversed[length++] =
            (char)(48 + value % 10);
        value /= 10;
    } while (value != 0);

    while (length < width)
        reversed[length++] = 48;

    for (i = 0; i < length; i++)
        out[i] = reversed[length - 1 - i];

    out[length] = 0;
}

void yasnd_u64_dec(uint64_t value,
                   char out[YASND_U64_DEC_SIZE])
{
    yasnd_u64_dec_pad(value, 0, out);
}

void yasnd_u64_hex(uint64_t value,
                   unsigned int width,
                   char out[YASND_U64_HEX_SIZE])
{
    static const char digits[] = "0123456789ABCDEF";
    char reversed[16];
    unsigned int length = 0;
    unsigned int i;

    if (width > 16)
        width = 16;

    do {
        reversed[length++] = digits[value & 15];
        value >>= 4;
    } while (value != 0);

    while (length < width)
        reversed[length++] = 48;

    for (i = 0; i < length; i++)
        out[i] = reversed[length - 1 - i];

    out[length] = 0;
}

void yasnd_duration(
    uint64_t seconds,
    char out[YASND_DURATION_SIZE]
)
{
    uint64_t hours = seconds / 3600ULL;

    unsigned int minutes =
        (unsigned int)((seconds / 60ULL) % 60ULL);

    unsigned int secs =
        (unsigned int)(seconds % 60ULL);

    char hours_text[YASND_U64_DEC_SIZE];

    yasnd_u64_dec_pad(hours, 2, hours_text);

    unsigned int i = 0;

    while (hours_text[i]) {
        out[i] = hours_text[i];
        i++;
    }

    out[i++] = ':';
    out[i++] = (char)('0' + minutes / 10U);
    out[i++] = (char)('0' + minutes % 10U);

    out[i++] = ':';
    out[i++] = (char)('0' + secs / 10U);
    out[i++] = (char)('0' + secs % 10U);

    out[i] = 0;
}
