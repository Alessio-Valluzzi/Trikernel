
#include "string.h"

int strcmp(const char *a, const char *b)
{
    while (*a && (*a == *b)) {
        a++;
        b++;
    }

    return (unsigned char)*a - (unsigned char)*b;
}

char *int_to_string(int value)
{
    static char buffer[12];
    unsigned int num;
    int i = 0;
    int negative = value < 0;

    if (negative) {
        num = 0U - (unsigned int)value;
    } else {
        num = (unsigned int)value;
    }

    do {
        buffer[i++] = (char)('0' + num % 10);
        num /= 10;
    } while (num > 0);

    if (negative) {
        buffer[i++] = '-';
    }

    buffer[i] = '\0';

    for (int j = 0; j < i / 2; j++) {
        char temp = buffer[j];
        buffer[j] = buffer[i - j - 1];
        buffer[i - j - 1] = temp;
    }

    return buffer;
}

char *uint8_to_string(uint8_t num)
{
    static char buffer[4];
    int i = 0;

    do {
        buffer[i++] = (char)('0' + num % 10);
        num /= 10;
    } while (num > 0);

    buffer[i] = '\0';

    for (int j = 0; j < i / 2; j++) {
        char temp = buffer[j];
        buffer[j] = buffer[i - j - 1];
        buffer[i - j - 1] = temp;
    }

    return buffer;
}

char *uint16_to_string(uint16_t num)
{
    static char buffer[6];
    int i = 0;

    do {
        buffer[i++] = (char)('0' + num % 10);
        num /= 10;
    } while (num > 0);

    buffer[i] = '\0';

    for (int j = 0; j < i / 2; j++) {
        char temp = buffer[j];
        buffer[j] = buffer[i - j - 1];
        buffer[i - j - 1] = temp;
    }

    return buffer;
}

char *uint64_to_string(uint64_t num)
{
    static char buffer[21];
    int i = 0;

    do {
        buffer[i++] = (char)('0' + num % 10);
        num /= 10;
    } while (num > 0);

    buffer[i] = '\0';

    for (int j = 0; j < i / 2; j++) {
        char temp = buffer[j];
        buffer[j] = buffer[i - j - 1];
        buffer[i - j - 1] = temp;
    }

    return buffer;
}

void string_concat(char *dest, const char *src)
{
    while (*dest) {
        dest++;
    }

    while (*src) {
        *dest++ = *src++;
    }

    *dest = '\0';
}

char *uint64_to_hex(uint64_t value)
{   
    static char buffer[18];
    const char hex[] = "0123456789ABCDEF";
    char temp[16];
    int i = 0;
    int j = 0;

    do {
        temp[i++] = hex[value & 0xF];
        value >>= 4;
    } while (value > 0);

    buffer[j++] = '0';
    buffer[j++] = 'x';

    while (i > 0) {
        buffer[j++] = temp[--i];
    }

    buffer[j] = '\0';
    return buffer;
}
