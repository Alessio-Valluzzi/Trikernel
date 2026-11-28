
#include "pmm.h"

<<<<<<< HEAD
struct page_region page_regions[MAX_REGIONS];

static int pmm_region_count = 0;
=======
extern uint64_t hhdm_offset;

static uint64_t bitmap_start_page = 0;
static uint8_t *bitmap_p = 0;
>>>>>>> origin/main
static uint8_t *bitmap = 0;
static uint64_t bitmap_size = 0;
static uint64_t bitmap_phys = 0;
static uint64_t bitmap_pages = 0;
static uint64_t total_pages = 0;

<<<<<<< HEAD
int init_pmm(struct region *regions, int region_count)
{
    if (regions == 0 ||
        region_count <= 0 ||
        region_count > MAX_REGIONS) {
        return -2;
    }

    pmm_region_count = 0;
    bitmap = 0;
    bitmap_size = 0;
    bitmap_phys = 0;
    bitmap_pages = 0;

    total_pages = 0;

    for (int i = 0; i < region_count; i++) {
        struct region *r = &regions[i];

        if (r->end <= r->start) {
            return -2;
        }

        uint64_t start_page =
            (r->start + PAGE_SIZE - 1) / PAGE_SIZE;

        uint64_t end_page = r->end / PAGE_SIZE;

        page_regions[i].region = r;
        page_regions[i].first_page = total_pages;

        if (end_page <= start_page) {
            page_regions[i].page_count = 0;
            continue;
        }

        uint64_t count = end_page - start_page;

        page_regions[i].page_count = count;
        total_pages += count;
    }

    pmm_region_count = region_count;

    if (total_pages == 0) {
        return -2;
    }

    bitmap_size = (total_pages + 7) / 8;

    bitmap_pages =
        (bitmap_size + PAGE_SIZE - 1) / PAGE_SIZE;

    for (int i = 0; i < region_count; i++) {
        uint64_t start =
            (regions[i].start + PAGE_SIZE - 1)
            & ~(PAGE_SIZE - 1);

        uint64_t end = regions[i].end;

        if (end > start &&
            end - start >= bitmap_pages * PAGE_SIZE) {
            bitmap_phys = start;
            break;
        }
    }

    if (bitmap_phys == 0) {
        return -2;
    }

    bitmap = (uint8_t *)(bitmap_phys + hhdm_offset);
    volatile uint8_t *bitmap_clear = bitmap;

    for (uint64_t i = 0; i < bitmap_size; i++) {
        bitmap_clear[i] = 0;
    }
    
    for (uint64_t i = 0; i < bitmap_pages; i++) {
        bitmap_set_page(bitmap_phys + i * PAGE_SIZE);
    }
    return 0;
}

void bitmap_set_page(uint64_t physical_address)
{
    if (bitmap == 0 ||
        physical_address % PAGE_SIZE != 0) {
        return;
    }

    uint64_t physical_page =
        physical_address / PAGE_SIZE;

    for (int i = 0; i < pmm_region_count; i++) {
        struct page_region *pr = &page_regions[i];

        if (pr->region == 0 || pr->page_count == 0) {
            continue;
        }

        uint64_t region_start =
            (pr->region->start + PAGE_SIZE - 1) / PAGE_SIZE;

        uint64_t region_end =
            pr->region->end / PAGE_SIZE;

        if (physical_page >= region_start &&
            physical_page < region_end) {

            uint64_t index =
                pr->first_page +
                (physical_page - region_start);

            if (index >= bitmap_size * 8) {
                return;
            }

            bitmap[index / 8] |=
                (uint8_t)(1U << (index % 8));

            return;
        }
    }
}

void bitmap_clear_page(uint64_t physical_address)
{
    if (bitmap == 0 ||
        physical_address % PAGE_SIZE != 0) {
        return;
    }

    uint64_t physical_page =
        physical_address / PAGE_SIZE;

    for (int i = 0; i < pmm_region_count; i++) {
        struct page_region *pr = &page_regions[i];

        if (pr->region == 0 || pr->page_count == 0) {
            continue;
        }

        uint64_t region_start =
            (pr->region->start + PAGE_SIZE - 1) / PAGE_SIZE;

        uint64_t region_end =
            pr->region->end / PAGE_SIZE;

        if (physical_page >= region_start &&
            physical_page < region_end) {

            uint64_t index =
                pr->first_page +
                (physical_page - region_start);

            if (index >= bitmap_size * 8) {
                return;
            }

            bitmap[index / 8] &=
                (uint8_t)(~(1U << (index % 8)));

            return;
        }
    }
}

uint64_t pmm_alloc(void)
{
    if (bitmap == 0) {
        return 0;
    }

    uint64_t locked_bytes = 0;

    for (uint64_t i = 0; i < bitmap_size; i++) {
        if (bitmap[i] == 0xFF) {
            locked_bytes++;
        }
    }

    if (locked_bytes == bitmap_size) {
        return 0;
    }

    uint64_t byte_index = 0;
    uint8_t bit_index = 0;
    uint64_t page = 0;
    int found = 0;

    for (uint64_t i = 0; i < bitmap_size; i++) {
        if (bitmap[i] != 0xFF) {
            byte_index = i;

            for (bit_index = 0; bit_index < 8; bit_index++) {
                if ((bitmap[byte_index] & (1U << bit_index)) == 0) {
                    page = byte_index * 8 + bit_index;

                    if (page < total_pages) {
                        found = 1;
                        break;
                    }
                }
            }
        }

        if (found) {
            break;
        }
    }

    if (!found) {
        return 0;
    }

    for (int i = 0; i < pmm_region_count; i++) {
        struct page_region *pr = &page_regions[i];

        if (pr->region == 0 || pr->page_count == 0) {
            continue;
        }

        if (page >= pr->first_page &&
            page < pr->first_page + pr->page_count) {

            uint64_t region_start =
                (pr->region->start + PAGE_SIZE - 1) / PAGE_SIZE;

            uint64_t physical_page =
                region_start + (page - pr->first_page);

            bitmap[byte_index] |=
                (uint8_t)(1U << bit_index);

            return physical_page * PAGE_SIZE;
        }
    }

    return 0;
}

int pmm_free(uint64_t physical_address)
{   
    if (bitmap == 0 || physical_address % PAGE_SIZE != 0) {
        return -1;
    }
    if (bitmap_phys == 0 ||
        (physical_address >= bitmap_phys &&
        physical_address < bitmap_phys + bitmap_pages * PAGE_SIZE)) {
        return -1;
=======
void init_pmm(struct ram_region *regions, uint64_t count)
{
    uint64_t max_address = 0;

    if (regions == 0 || count == 0)
    {
        panic("PMM: no RAM regions");
        return;
    }

    for (uint64_t i = 0; i < count; i++)
    {
        uint64_t end =
            regions[i].base +
            regions[i].length;

        if (end > max_address)
            max_address = end;
    }

    uint64_t total_pages =
        (max_address + PAGE_SIZE - 1) / PAGE_SIZE;

    bitmap_size =
        (total_pages + 7) / 8;

    uint64_t bitmap_pages =
        (bitmap_size + PAGE_SIZE - 1) / PAGE_SIZE;

    for (uint64_t i = BITMAP_START_REGION; i < count; i++)
    {
        uint64_t aligned_base =
            (regions[i].base + PAGE_SIZE - 1)
            & ~(PAGE_SIZE - 1);

        uint64_t region_end =
            regions[i].base +
            regions[i].length;

        if (region_end <= aligned_base)
            continue;

        uint64_t available_length =
            region_end -
            aligned_base;

        if (available_length >= bitmap_pages * PAGE_SIZE)
        {
            bitmap_start_page =
                aligned_base / PAGE_SIZE;

            bitmap_p =
                (uint8_t *)aligned_base;

            bitmap =
                (uint8_t *)(aligned_base + hhdm_offset);

            break;
        }
    }

    if (bitmap == 0)
    {
        panic("PMM: failed to find space for bitmap");
        return;
    }

    for (uint64_t i = 0; i < bitmap_size; i++)
        bitmap[i] = 0xFF;

    for (uint64_t i = 0; i < count; i++)
    {
        uint64_t start_page =
            (regions[i].base + PAGE_SIZE - 1) /
            PAGE_SIZE;

        uint64_t end_page =
            (regions[i].base + regions[i].length) /
            PAGE_SIZE;

        for (uint64_t page = start_page;
             page < end_page;
             page++)
        {
            bitmap[page / 8] &=
                ~(1U << (page % 8));
        }
    }

    for (uint64_t page = bitmap_start_page;
         page < bitmap_start_page + bitmap_pages;
         page++)
    {
        bitmap[page / 8] |=
            (1U << (page % 8));
    }
}

uint64_t alloc_page(void)
{
    if (bitmap == 0)
    {
        panic("PMM: bitmap is NULL");
        return 0;
    }

    if (bitmap_size == 0)
    {
        panic("PMM: bitmap_size is 0");
        return 0;
>>>>>>> origin/main
    }
    uint64_t index = 0;
    uint64_t byte_index = 0;
    uint8_t bit_index = 0;
    int found = 0;
    uint64_t physical_page = physical_address / PAGE_SIZE;
    for (int i = 0; i < pmm_region_count; i++) {
        struct page_region *pr = &page_regions[i];

<<<<<<< HEAD
        if (pr->region == 0 || pr->page_count == 0) {
            continue;
        }

        uint64_t region_start =
            (pr->region->start + PAGE_SIZE - 1) / PAGE_SIZE;
=======
    for (uint64_t i = 0; i < bitmap_size; i++)
    {
        if (bitmap[i] != 0xFF)
        {
            for (uint8_t bit = 0; bit < 8; bit++)
            {
                if ((bitmap[i] & (1U << bit)) == 0)
                {
                    bitmap[i] |= (1U << bit);

                    uint64_t page =
                        (i * 8) + bit;
>>>>>>> origin/main

        uint64_t region_end =
            pr->region->end / PAGE_SIZE;

        if (physical_page >= region_start &&
            physical_page < region_end) {


                index = pr->first_page +
                            (physical_page - region_start);
                byte_index = index / 8;
                bit_index = index % 8;
                found = 1;
            break;
        }
    }

<<<<<<< HEAD
    if (!found || index >= total_pages ||
        (bitmap[byte_index] & (1U << bit_index)) == 0) {
        return -1;
    }

    bitmap_clear_page(physical_address);
    return 0;
}
=======
    return 0;
}

void free_page(uint64_t address)
{
    if (bitmap == 0)
    {
        panic("PMM: bitmap is NULL");
        return;
    }

    uint64_t page =
        address / PAGE_SIZE;

    uint64_t byte =
        page / 8;

    if (byte >= bitmap_size)
    {
        panic("PMM: invalid page");
        return;
    }

    bitmap[byte] &=
        ~(1U << (page % 8));
}

uint64_t alloc_pages(uint64_t num_pages)
{
    if (bitmap == 0)
    {
        panic("PMM: bitmap is NULL");
        return 0;
    }

    if (bitmap_size == 0)
    {
        panic("PMM: bitmap_size is 0");
        return 0;
    }

    if (num_pages == 0)
        return 0;

    uint64_t start_page = 0;
    uint64_t found_pages = 0;

    for (uint64_t i = 0; i < bitmap_size; i++)
    {
        if (bitmap[i] == 0xFF)
        {
            found_pages = 0;
            continue;
        }

        for (uint8_t bit = 0; bit < 8; bit++)
        {
            if ((bitmap[i] & (1U << bit)) == 0)
            {
                if (found_pages == 0)
                    start_page = (i * 8) + bit;

                found_pages++;

                if (found_pages == num_pages)
                {
                    for (uint64_t page = start_page;
                         page < start_page + num_pages;
                         page++)
                    {
                        bitmap[page / 8] |=
                            (1U << (page % 8));
                    }

                    return start_page * PAGE_SIZE;
                }
            }
            else
            {
                found_pages = 0;
            }
        }
    }

    return 0;
}

void free_pages(uint64_t address, uint64_t num_pages)
{
    if (bitmap == 0)
    {
        panic("PMM: bitmap is NULL");
        return;
    }

    if (num_pages == 0)
        return;

    uint64_t start_page =
        address / PAGE_SIZE;

    uint64_t end_page =
        start_page + num_pages;

    for (uint64_t page = start_page;
         page < end_page;
         page++)
    {
        uint64_t byte =
            page / 8;

        if (byte >= bitmap_size)
        {
            panic("PMM: invalid page range");
            return;
        }

        bitmap[byte] &=
            ~(1U << (page % 8));
    }
}

void clear_page(uint64_t address)
{
    uint8_t *page =
        (uint8_t *)(address + hhdm_offset);

    for (uint64_t i = 0;
         i < PAGE_SIZE;
         i++)
    {
        page[i] = 0;
    }
}
>>>>>>> origin/main
