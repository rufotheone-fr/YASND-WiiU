#ifndef YASND_FORMAT_H
#define YASND_FORMAT_H

#include <stdint.h>

#define YASND_U64_DEC_SIZE 21
#define YASND_U64_HEX_SIZE 17

void yasnd_u64_dec(uint64_t value,
                   char out[YASND_U64_DEC_SIZE]);

void yasnd_u64_dec_pad(uint64_t value,
                       unsigned int width,
                       char out[YASND_U64_DEC_SIZE]);

void yasnd_u64_hex(uint64_t value,
                   unsigned int width,
                   char out[YASND_U64_HEX_SIZE]);


#define YASND_DURATION_SIZE 27

void yasnd_duration(
    uint64_t seconds,
    char out[YASND_DURATION_SIZE]
);

#endif
