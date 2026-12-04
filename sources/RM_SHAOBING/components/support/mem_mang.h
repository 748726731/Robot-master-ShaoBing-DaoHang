#ifndef MEM_MANG_H
#define MEM_MANG_H

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "macro_mutex.h"

#define HEAP_ASSERT(x)

#define mem_printf(...)

#define TOTAL_HEAP_SIZE (1024 * 60)

#define BYTE_ALIGNMENT (8)
#define BYTE_ALIGNMENT_MASK (BYTE_ALIGNMENT - 1)
#define POINTER_SIZE_TYPE unsigned int

#define ADJUSTED_HEAP_SIZE (TOTAL_HEAP_SIZE - BYTE_ALIGNMENT)

void *heap_malloc(uint32_t wanted_size);
void heap_free(void *pv);
uint32_t heap_get_free(void);
uint32_t heap_get_ever_free(void);
void heap_print_block(void);

#endif
