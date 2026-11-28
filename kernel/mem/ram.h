#ifndef RAM_H
#define RAM_H
#include "limine.h"
#include "types.h"
#include "pmm.h"
#include "mem.h"
#include "vmm.h"
#include "heap.h"

int init_ram(struct limine_memmap_response *memmap);

#endif