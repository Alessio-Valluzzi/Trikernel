
#ifndef VMM_H
#define VMM_H

#include "types.h"
#include "mem.h"
#include "pmm.h"
#include "screen/screen.h"
#include "screen/log.h"
#include "libs/string/string.h"

#define UINT64_MAX 0xFFFFFFFFFFFFFFFFULL
#define VMM_PRESENT  (1ULL << 0)
#define VMM_WRITABLE (1ULL << 1)
#define VMM_USER     (1ULL << 2)
#define VMM_PS       (1ULL << 7)
#define VMM_NX       (1ULL << 63)

extern uint64_t hhdm_offset;

typedef uint64_t page_table_t[512];

uint64_t read_cr3(void);
uint64_t read_cr0(void);
uint64_t read_cr4(void);

int init_vmm(void);

bool vmm_is_mapped(uint64_t virtual_addr);

int vmm_map_page(uint64_t virtual_addr,
                 uint64_t physical_addr,
                 uint64_t flags);

int vmm_remap_page(uint64_t virtual_addr,
                   uint64_t physical_addr,
                   uint64_t flags);

int vmm_unmap_page(uint64_t virtual_addr);

uint64_t vmm_find_free_region(uint64_t start,
                              uint64_t size);

#endif
