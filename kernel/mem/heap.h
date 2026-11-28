
#ifndef HEAP_H
#define HEAP_H

#include "types.h"

#define HEAP_SIZE (16ULL * 1024 * 1024)

extern uint64_t heap_start;
extern uint64_t heap_end;
extern uint64_t heap_current;

int heap_init(void);

void *kmalloc(uint64_t size);
void kfree(void *ptr);
void *krealloc(void *ptr, uint64_t new_size);
void *kcalloc(uint64_t count, uint64_t size);
void heap_test(void);

#endif
