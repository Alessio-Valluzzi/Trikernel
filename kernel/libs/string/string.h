#define STRING_H
#ifdef STRING_H

#include "types.h"

void string_concat(char *dest, const char *src);

char *int_to_string(int value);

char *uint8_to_string(uint8_t num);

char *uint64_to_string(uint64_t num);

char *uint16_to_string(uint16_t num);

void strcat(char *dest, const char *src);

char *uint64_to_hex(uint64_t value);

#endif