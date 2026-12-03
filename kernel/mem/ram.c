#include "ram.h"

static struct region regions[MAX_REGIONS];

int init_ram(struct limine_memmap_response *memmap)
{
    if (memmap == 0 || memmap->entries == 0) {
        return -2;
    }

    int entries = memmap->entry_count;
    int region_count = 0;

    for (int i = 0; i < entries; i++) {
        struct limine_memmap_entry *entry = memmap->entries[i];

        if (entry->type == LIMINE_MEMMAP_USABLE) {
                
            if (region_count >= MAX_REGIONS) {
                return -1;
            }

            regions[region_count].start = entry->base;
            regions[region_count].end = entry->base + entry->length;
            regions[region_count].size = entry->length;
            region_count++;
        }
    }

    if (region_count == 0) {
        return -2;
    }
    init_pmm(regions, region_count);
    init_vmm();
    heap_init();
    return 0;
}