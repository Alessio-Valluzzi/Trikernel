#ifndef GDT_H
#define GDT_H

#include "types.h"

#define GDT_ACCESS_PRESENT  0x80
#define GDT_ACCESS_RING0    0x00
#define GDT_ACCESS_RING3    0x60
#define GDT_ACCESS_SEGMENT  0x10

#define GDT_ACCESS_CODE     0x08
#define GDT_ACCESS_DATA     0x00
#define GDT_ACCESS_RW       0x02

#define GDT_KERNEL_CODE \
    (GDT_ACCESS_PRESENT | GDT_ACCESS_RING0 | \
     GDT_ACCESS_SEGMENT | GDT_ACCESS_CODE | GDT_ACCESS_RW)

#define GDT_KERNEL_DATA \
    (GDT_ACCESS_PRESENT | GDT_ACCESS_RING0 | \
     GDT_ACCESS_SEGMENT | GDT_ACCESS_DATA | GDT_ACCESS_RW)

#define GDT_USER_CODE \
    (GDT_ACCESS_PRESENT | GDT_ACCESS_RING3 | \
     GDT_ACCESS_SEGMENT | GDT_ACCESS_CODE | GDT_ACCESS_RW)

#define GDT_USER_DATA \
    (GDT_ACCESS_PRESENT | GDT_ACCESS_RING3 | \
     GDT_ACCESS_SEGMENT | GDT_ACCESS_DATA | GDT_ACCESS_RW) 

typedef struct {
    uint16_t limit_low;
    uint16_t base_low;
    uint8_t  base_middle;
    uint8_t  access;
    uint8_t  granularity;
    uint8_t  base_high;
} __attribute__((packed)) gdt_entry_t;

#define GDT_ENTRIES 5

typedef struct {
    uint16_t limit;
    uint64_t base;
} __attribute__((packed)) gdt_ptr_t;

extern gdt_entry_t gdt[GDT_ENTRIES];

void gdt_init(void);
void gdt_load(gdt_ptr_t* ptr);

#endif