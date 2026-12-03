
#ifndef PMM_H
#define PMM_H

#include "types.h"
#include "mem.h"
#include "screen/screen.h"
#include "screen/log.h"
#include "libs/string/string.h"
#include "limine.h"

extern volatile struct limine_executable_address_request
    executable_address_request;

extern uint64_t hhdm_offset;

int init_pmm(struct region *regions, int region_count);

void bitmap_set_page(uint64_t physical_address);

uint64_t pmm_alloc(void);

int pmm_free(uint64_t physical_address);

#endif
