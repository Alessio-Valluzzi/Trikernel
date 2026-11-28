
#include "heap.h"
#include "vmm.h"


#define HEAP_ALIGNMENT 16ULL
#define HEAP_BLOCK_MAGIC 0x48454150424C4F43ULL

typedef struct heap_block
{
    uint64_t size;
    struct heap_block *prev;
    struct heap_block *next;
    uint64_t magic;
    uint64_t free;
    uint64_t reserved;
} heap_block_t;

uint64_t heap_start;
uint64_t heap_end;
uint64_t heap_current;

static uint64_t heap_committed;
static heap_block_t *heap_first;
static heap_block_t *heap_last;

static uint64_t align_size(uint64_t size)
{
    if (size > (~0ULL - (HEAP_ALIGNMENT - 1)))
        return 0;

    return (size + HEAP_ALIGNMENT - 1) & ~(HEAP_ALIGNMENT - 1);
}

static void *block_data(heap_block_t *block)
{
    return (void *)(block + 1);
}

static heap_block_t *data_block(void *ptr)
{
    return ((heap_block_t *)ptr) - 1;
}

static void split_block(heap_block_t *block, uint64_t size)
{
    if (block->size < size + sizeof(heap_block_t) + HEAP_ALIGNMENT)
        return;

    heap_block_t *new_block =
        (heap_block_t *)((uint64_t)block_data(block) + size);

    new_block->size =
        block->size - size - sizeof(heap_block_t);

    new_block->prev = block;
    new_block->next = block->next;
    new_block->magic = HEAP_BLOCK_MAGIC;
    new_block->free = 1;
    new_block->reserved = 0;

    if (new_block->next)
        new_block->next->prev = new_block;
    else
        heap_last = new_block;

    block->next = new_block;
    block->size = size;
}

static void merge_next(heap_block_t *block)
{
    heap_block_t *next = block->next;

    if (!next || !next->free)
        return;

    if ((uint64_t)block_data(block) + block->size != (uint64_t)next)
        return;

    block->size += sizeof(heap_block_t) + next->size;
    block->next = next->next;

    if (block->next)
        block->next->prev = block;
    else
        heap_last = block;

    next->magic = 0;
}

static heap_block_t *find_block(uint64_t size)
{
    heap_block_t *block = heap_first;

    while (block)
    {
        if (block->free && block->size >= size)
            return block;

        block = block->next;
    }

    return 0;
}

static int grow_heap(void)
{
    if (heap_committed + PAGE_SIZE > HEAP_SIZE)
        return -1;

    uint64_t virtual_addr = heap_start + heap_committed;
    uint64_t physical_addr = pmm_alloc();

    if (!physical_addr)
        return -1;

    int result = vmm_map_page(
        virtual_addr,
        physical_addr,
        VMM_WRITABLE
    );

    if (result != 0)
    {
        pmm_free(physical_addr);
        return -1;
    }

    heap_block_t *block = (heap_block_t *)virtual_addr;

    block->size = PAGE_SIZE - sizeof(heap_block_t);
    block->prev = heap_last;
    block->next = 0;
    block->magic = HEAP_BLOCK_MAGIC;
    block->free = 1;
    block->reserved = 0;

    if (!heap_first)
    {
        heap_first = block;
        heap_last = block;
    }
    else
    {
        heap_last->next = block;

        if (heap_last->free &&
            (uint64_t)block_data(heap_last) + heap_last->size ==
            (uint64_t)block)
        {
            merge_next(heap_last);
        }
        else
        {
            heap_last = block;
        }
    }

    heap_committed += PAGE_SIZE;
    heap_current = heap_start + heap_committed;

    return 0;
}

int heap_init(void)
{
    heap_start = 0;
    heap_end = 0;
    heap_current = 0;
    heap_committed = 0;
    heap_first = 0;
    heap_last = 0;

    heap_start = vmm_find_free_region(
        hhdm_offset + 0x100000,
        HEAP_SIZE
    );

    if (!heap_start)
        return -1;

    heap_end = heap_start + HEAP_SIZE;

    if (grow_heap() != 0)
    {
        heap_start = 0;
        heap_end = 0;
        return -2;
    }

    print("\n", 0xFFFFFFFF);
    print("Heap initialized at: ", 0xFFFFFFFF);
    print(uint64_to_string(heap_start), 0xFFFFFFFF);

    return 0;
}

void *kmalloc(uint64_t size)
{
    if (!heap_start || !size)
        return 0;

    size = align_size(size);

    if (!size)
        return 0;

    if (size > HEAP_SIZE - sizeof(heap_block_t))
        return 0;

    heap_block_t *block = find_block(size);

    while (!block)
    {
        if (grow_heap() != 0)
            return 0;

        block = find_block(size);
    }

    split_block(block, size);

    block->free = 0;

    return block_data(block);
}

void kfree(void *ptr)
{
    if (!ptr || !heap_start)
        return;

    uint64_t address = (uint64_t)ptr;

    if (address < heap_start + sizeof(heap_block_t) ||
        address >= heap_start + heap_committed)
        return;

    heap_block_t *block = data_block(ptr);

    if (block->magic != HEAP_BLOCK_MAGIC || block->free)
        return;

    block->free = 1;

    merge_next(block);

    if (block->prev && block->prev->free)
        merge_next(block->prev);
}

void *krealloc(void *ptr, uint64_t new_size)
{
    if (!ptr)
        return kmalloc(new_size);

    if (!new_size)
    {
        kfree(ptr);
        return 0;
    }

    uint64_t address = (uint64_t)ptr;

    if (!heap_start ||
        address < heap_start + sizeof(heap_block_t) ||
        address >= heap_start + heap_committed)
        return 0;

    heap_block_t *block = data_block(ptr);

    if (block->magic != HEAP_BLOCK_MAGIC || block->free)
        return 0;

    uint64_t size = align_size(new_size);

    if (!size || size > HEAP_SIZE - sizeof(heap_block_t))
        return 0;

    if (size <= block->size)
    {
        split_block(block, size);
        merge_next(block);
        return ptr;
    }

    while (block->next == 0 && heap_committed < HEAP_SIZE)
    {
        if (grow_heap() != 0)
            break;
    }

    while (block->next && block->next->free &&
           block->size < size)
    {
        merge_next(block);
    }

    if (block->size >= size)
    {
        split_block(block, size);
        return ptr;
    }

    void *new_ptr = kmalloc(new_size);

    if (!new_ptr)
        return 0;

    uint64_t copy_size = block->size;

    for (uint64_t i = 0; i < copy_size; i++)
        ((uint8_t *)new_ptr)[i] = ((uint8_t *)ptr)[i];

    kfree(ptr);

    return new_ptr;
}

void *kcalloc(uint64_t count, uint64_t size)
{
    if (!count || !size)
        return 0;

    if (size > (~0ULL / count))
        return 0;

    uint64_t total = count * size;

    void *ptr = kmalloc(total);

    if (!ptr)
        return 0;

    for (uint64_t i = 0; i < total; i++)
        ((uint8_t *)ptr)[i] = 0;

    return ptr;
}

void heap_test(void)
{
    uint64_t *a = kmalloc(1024);

    if (!a)
        return;

    a[0] = 123456;

    uint64_t *b = kcalloc(16, sizeof(uint64_t));

    if (!b)
    {
        kfree(a);
        return;
    }

    b[0] = 42;

    a = krealloc(a, 2048);

    if (!a)
    {
        kfree(b);
        return;
    }

    print("A: ", 0xFFFFFFFF);
    print(uint64_to_string(a[0]), 0xFFFFFFFF);

    print("\nB: ", 0xFFFFFFFF);
    print(uint64_to_string(b[0]), 0xFFFFFFFF);

    kfree(a);
    kfree(b);
}