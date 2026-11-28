#include "gdt.h"

gdt_entry_t gdt[GDT_ENTRIES];

static void gdt_set_entry(
    uint8_t index,
    uint32_t base,
    uint32_t limit,
    uint8_t access,
    uint8_t flags
) {
    gdt[index].limit_low = limit & 0xFFFF;
    gdt[index].base_low = base & 0xFFFF;
    gdt[index].base_middle = (base >> 16) & 0xFF;

    gdt[index].access = access;

    gdt[index].granularity =
        ((limit >> 16) & 0x0F) | (flags & 0xF0);

    gdt[index].base_high = (base >> 24) & 0xFF;
}

void gdt_init(void) {
    gdt_set_entry(0, 0, 0, 0, 0);

    gdt_set_entry(1, 0, 0, GDT_KERNEL_CODE, 0x20);
    gdt_set_entry(2, 0, 0, GDT_KERNEL_DATA, 0x00);
    gdt_set_entry(3, 0, 0, GDT_USER_DATA, 0x00);
    gdt_set_entry(4, 0, 0, GDT_USER_CODE, 0x20);

    gdt_ptr_t ptr = {
        .limit = sizeof(gdt) - 1,
        .base = (uint64_t)&gdt
    };

    gdt_load(&ptr);
}

//added because i needed a commit