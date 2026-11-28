
#include "vmm.h"

<<<<<<< HEAD
uint64_t read_cr3(void)
{
    uint64_t value;
    asm volatile("mov %%cr3, %0" : "=r"(value));
    return value;
=======
uint64_t *pml4_table;
uint64_t  pml4_phys;

#define PRESENT (1ULL << 0)
#define WRITE   (1ULL << 1)

void init_vmm()
{   
    uint64_t page = alloc_page();
    

    if(page == 0)
    {   
        panic("Failed to allocate page for PML4 table");
        return;
    }

    pml4_phys = alloc_page();
    
    if(pml4_phys == 0)
    {   
        panic("Failed to allocate page for PML4 physical address");
        return;
    }
    
    pml4_table = (uint64_t *)page;


    clear_page(page);



>>>>>>> origin/main
}

uint64_t read_cr0(void)
{
    uint64_t value;
    asm volatile("mov %%cr0, %0" : "=r"(value));
    return value;
}

uint64_t read_cr4(void)
{
    uint64_t value;
    asm volatile("mov %%cr4, %0" : "=r"(value));
    return value;
}

page_table_t *pml4;

static bool is_canonical(uint64_t address)
{
    uint64_t upper = address >> 48;
    uint64_t sign = (address >> 47) & 1;

    return sign ? upper == 0xFFFF : upper == 0;
}

static void clear_page_table(page_table_t *table)
{
    for (int i = 0; i < 512; i++)
        (*table)[i] = 0;
}

static void invalidate_page(uint64_t virtual_addr)
{
    asm volatile("invlpg (%0)" :: "r"(virtual_addr) : "memory");
}

static int split_huge_page_2mb(page_table_t *pd, uint64_t index)
{
    uint64_t old_entry = (*pd)[index];

    if (!(old_entry & VMM_PRESENT) || !(old_entry & VMM_PS))
        return -1;

    uint64_t base = old_entry & 0x000FFFFFFFE00000;

    uint64_t flags = old_entry & (
        VMM_PRESENT |
        VMM_WRITABLE |
        VMM_USER |
        (1ULL << 3) |
        (1ULL << 4) |
        (1ULL << 5) |
        (1ULL << 6) |
        (1ULL << 8) |
        (1ULL << 9) |
        (1ULL << 10) |
        (1ULL << 11) |
        VMM_NX
    );

    if (old_entry & (1ULL << 12))
        flags |= (1ULL << 7);

    uint64_t new_table = pmm_alloc();

    if (!new_table)
        return -2;

    page_table_t *new_pt =
        (page_table_t *)(new_table + hhdm_offset);

    clear_page_table(new_pt);

    for (uint64_t i = 0; i < 512; i++)
    {
        (*new_pt)[i] =
            (base + (i * PAGE_SIZE)) | flags;
    }

    uint64_t parent_flags =
        VMM_PRESENT |
        (old_entry & (VMM_WRITABLE | VMM_USER | VMM_NX));

    (*pd)[index] = new_table | parent_flags;

    return 0;
}

static int get_page_table(uint64_t virtual_addr, page_table_t **result)
{
    if (!pml4)
        return -2;

    uint64_t pml4_index = (virtual_addr >> 39) & 0x1FF;
    uint64_t pdpt_index = (virtual_addr >> 30) & 0x1FF;
    uint64_t pd_index = (virtual_addr >> 21) & 0x1FF;

    if (!((*pml4)[pml4_index] & VMM_PRESENT))
    {
        uint64_t new_table = pmm_alloc();

        if (!new_table)
            return -3;

        page_table_t *table =
            (page_table_t *)(new_table + hhdm_offset);

        clear_page_table(table);

        (*pml4)[pml4_index] =
            new_table | VMM_PRESENT | VMM_WRITABLE;
    }

    page_table_t *pdpt = (page_table_t *)(
        ((*pml4)[pml4_index] & 0x000FFFFFFFFFF000)
        + hhdm_offset
    );

    if (!((*pdpt)[pdpt_index] & VMM_PRESENT))
    {
        uint64_t new_table = pmm_alloc();

        if (!new_table)
            return -4;

        page_table_t *table =
            (page_table_t *)(new_table + hhdm_offset);

        clear_page_table(table);

        (*pdpt)[pdpt_index] =
            new_table | VMM_PRESENT | VMM_WRITABLE;
    }

    if ((*pdpt)[pdpt_index] & VMM_PS)
        return -5;

    page_table_t *pd = (page_table_t *)(
        ((*pdpt)[pdpt_index] & 0x000FFFFFFFFFF000)
        + hhdm_offset
    );

    if (!((*pd)[pd_index] & VMM_PRESENT))
    {
        uint64_t new_table = pmm_alloc();

        if (!new_table)
            return -6;

        page_table_t *table =
            (page_table_t *)(new_table + hhdm_offset);

        clear_page_table(table);

        (*pd)[pd_index] =
            new_table | VMM_PRESENT | VMM_WRITABLE;
    }

    if ((*pd)[pd_index] & VMM_PS)
    {
        int status = split_huge_page_2mb(pd, pd_index);

        if (status != 0)
            return -9;
    }

    uint64_t pt_phys =
        (*pd)[pd_index] & 0x000FFFFFFFFFF000;

    *result = (page_table_t *)(pt_phys + hhdm_offset);

    return 0;
}

int init_vmm(void)
{
    uint64_t cr3 = read_cr3() & 0x000FFFFFFFFFF000;

    pml4 = (page_table_t *)(cr3 + hhdm_offset);

    return 0;
}

bool vmm_is_mapped(uint64_t virtual_addr)
{
    if (!pml4 || !is_canonical(virtual_addr))
        return false;

    uint64_t pml4_index = (virtual_addr >> 39) & 0x1FF;
    uint64_t pdpt_index = (virtual_addr >> 30) & 0x1FF;
    uint64_t pd_index = (virtual_addr >> 21) & 0x1FF;
    uint64_t pt_index = (virtual_addr >> 12) & 0x1FF;

    if (!((*pml4)[pml4_index] & VMM_PRESENT))
        return false;

    page_table_t *pdpt = (page_table_t *)(
        ((*pml4)[pml4_index] & 0x000FFFFFFFFFF000)
        + hhdm_offset
    );

    if (!((*pdpt)[pdpt_index] & VMM_PRESENT))
        return false;

    if ((*pdpt)[pdpt_index] & VMM_PS)
        return true;

    page_table_t *pd = (page_table_t *)(
        ((*pdpt)[pdpt_index] & 0x000FFFFFFFFFF000)
        + hhdm_offset
    );

    if (!((*pd)[pd_index] & VMM_PRESENT))
        return false;

    if ((*pd)[pd_index] & VMM_PS)
        return true;

    page_table_t *pt = (page_table_t *)(
        ((*pd)[pd_index] & 0x000FFFFFFFFFF000)
        + hhdm_offset
    );

    return ((*pt)[pt_index] & VMM_PRESENT) != 0;
}

int vmm_map_page(uint64_t virtual_addr,
                 uint64_t physical_addr,
                 uint64_t flags)
{
    if ((virtual_addr & 0xFFF) ||
        (physical_addr & 0xFFF) ||
        !is_canonical(virtual_addr))
        return -1;

    page_table_t *pt;

    int status = get_page_table(virtual_addr, &pt);

    if (status != 0)
        return status;

    uint64_t pt_index = (virtual_addr >> 12) & 0x1FF;

    if ((*pt)[pt_index] & VMM_PRESENT)
        return -8;

    (*pt)[pt_index] =
        physical_addr | flags | VMM_PRESENT;

    invalidate_page(virtual_addr);

    return 0;
}

int vmm_unmap_page(uint64_t virtual_addr)
{
    if ((virtual_addr & 0xFFF) ||
        !is_canonical(virtual_addr))
        return -1;

    if (!pml4)
        return -2;

    uint64_t pml4_index = (virtual_addr >> 39) & 0x1FF;
    uint64_t pdpt_index = (virtual_addr >> 30) & 0x1FF;
    uint64_t pd_index = (virtual_addr >> 21) & 0x1FF;
    uint64_t pt_index = (virtual_addr >> 12) & 0x1FF;

    if (!((*pml4)[pml4_index] & VMM_PRESENT))
        return -3;

    page_table_t *pdpt = (page_table_t *)(
        ((*pml4)[pml4_index] & 0x000FFFFFFFFFF000)
        + hhdm_offset
    );

    if (!((*pdpt)[pdpt_index] & VMM_PRESENT))
        return -4;

    if ((*pdpt)[pdpt_index] & VMM_PS)
        return -5;

    page_table_t *pd = (page_table_t *)(
        ((*pdpt)[pdpt_index] & 0x000FFFFFFFFFF000)
        + hhdm_offset
    );

    if (!((*pd)[pd_index] & VMM_PRESENT))
        return -6;

    if ((*pd)[pd_index] & VMM_PS)
        return -7;

    page_table_t *pt = (page_table_t *)(
        ((*pd)[pd_index] & 0x000FFFFFFFFFF000)
        + hhdm_offset
    );

    if (!((*pt)[pt_index] & VMM_PRESENT))
        return -8;

    (*pt)[pt_index] = 0;

    invalidate_page(virtual_addr);

    return 0;
}

int vmm_remap_page(uint64_t virtual_addr,
                   uint64_t physical_addr,
                   uint64_t flags)
{
    if ((virtual_addr & 0xFFF) ||
        (physical_addr & 0xFFF) ||
        !is_canonical(virtual_addr))
        return -1;

    page_table_t *pt;

    int status = get_page_table(virtual_addr, &pt);

    if (status != 0)
        return status;

    uint64_t pt_index = (virtual_addr >> 12) & 0x1FF;

    if (!((*pt)[pt_index] & VMM_PRESENT))
        return -8;

    (*pt)[pt_index] =
        physical_addr | flags | VMM_PRESENT;

    invalidate_page(virtual_addr);

    return 0;
}

uint64_t vmm_find_free_region(uint64_t start,
                              uint64_t size)
{
    if (!size ||
        (start & 0xFFF) ||
        (size & 0xFFF) ||
        !is_canonical(start))
        return 0;

    if (size - 1 > UINT64_MAX - start)
        return 0;

    uint64_t last = start + size - 1;

    if (!is_canonical(last))
        return 0;

    if (((start >> 47) & 1) != ((last >> 47) & 1))
        return 0;

    for (uint64_t addr = start;
         addr <= UINT64_MAX - (size - 1);
         addr += PAGE_SIZE)
    {
        uint64_t end = addr + size - 1;

        if (!is_canonical(addr) ||
            !is_canonical(end) ||
            (((addr >> 47) & 1) != ((end >> 47) & 1)))
            return 0;

        bool free = true;

        for (uint64_t offset = 0;
             offset < size;
             offset += PAGE_SIZE)
        {
            if (vmm_is_mapped(addr + offset))
            {
                free = false;
                break;
            }
        }

        if (free)
            return addr;

        if (addr > UINT64_MAX - PAGE_SIZE)
            break;
    }

    return 0;
}
