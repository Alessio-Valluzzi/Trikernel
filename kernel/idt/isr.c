#include "types.h"

extern void panic(const char* text);

void isr_handler(uint64_t vector, uint64_t error_code) {
    (void)error_code;

    switch (vector) {
        case 0:
            panic("Divide Error");
            break;

        case 6:
            panic("Invalid Opcode");
            break;

        case 8:
            panic("Double Fault");
            break;

        case 13:
            panic("General Protection Fault");
            break;

        case 14:
            panic("Page Fault");
            break;

        default:
            panic("Unknown Exception");
            break;
    }

    for (;;) {
        __asm__ volatile ("cli; hlt");
    }
}