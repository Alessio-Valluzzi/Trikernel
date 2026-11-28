#ifndef MEM_H
#define MEM_H
#include "types.h"
#define MAX_REGIONS 128
struct region {
    uint64_t start;
    uint64_t end;
    uint64_t size;
};

#define PAGE_SIZE 0x1000
struct page_region {
    uint64_t page_count;
    struct region *region;
    uint64_t first_page;

};

struct heap {
    uint64_t size;
    uint64_t *pages;
};

#endif