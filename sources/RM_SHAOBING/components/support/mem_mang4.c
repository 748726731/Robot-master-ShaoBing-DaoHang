#include "mem_mang.h"

MUTEX_DECLARE(mem_mutex);

typedef struct _block_link
{
  struct _block_link *next_free;  
  uint32_t block_size;            
} block_link_t;

#define MINIMUM_BLOCK_SIZE ((uint32_t)(STRUCT_SIZE << 1))

#define BITS_PER_BYTE ((uint32_t)8)

static const uint32_t STRUCT_SIZE = (sizeof(block_link_t) +
                                     ((uint32_t)(BYTE_ALIGNMENT - 1))) &
                                    ~((uint32_t)BYTE_ALIGNMENT_MASK);

static uint8_t heap[TOTAL_HEAP_SIZE];

static uint8_t mutex_init;

static void insert_into_free_list(block_link_t *block_to_insert);

static void heap_init(void);

static block_link_t start, *end = NULL;

static uint32_t free_bytes_remain = 0U;
static uint32_t ever_free_bytes_remain = 0U;

static uint32_t block_allocated_bit = 0;

void *heap_malloc(uint32_t wanted_size)
{
  block_link_t *block, *prev_block, *new_block;
  void *reval = NULL;

  if (mutex_init == 0)
  {
    mutex_init = 1;
    MUTEX_INIT(mem_mutex);
  }

  MUTEX_LOCK(mem_mutex);
  {

    if (end == NULL)
    {
      heap_init();
    }

    if ((wanted_size & block_allocated_bit) == 0)
    {

      if (wanted_size > 0)
      {
        wanted_size += STRUCT_SIZE;

        if ((wanted_size & BYTE_ALIGNMENT_MASK) != 0x00)
        {

          wanted_size += (BYTE_ALIGNMENT - (wanted_size & BYTE_ALIGNMENT_MASK));
          HEAP_ASSERT((wanted_size & BYTE_ALIGNMENT_MASK) == 0);
        }
      }

      if ((wanted_size > 0) && (wanted_size <= free_bytes_remain))
      {

        prev_block = &start;
        block = start.next_free;
        while ((block->block_size < wanted_size) && (block->next_free != NULL))
        {
          prev_block = block;
          block = block->next_free;
        }

        if (block != end)
        {

          reval = (void *)(((uint8_t *)prev_block->next_free) + STRUCT_SIZE);

          prev_block->next_free = block->next_free;

          if ((block->block_size - wanted_size) > MINIMUM_BLOCK_SIZE)
          {

            new_block = (void *)(((uint8_t *)block) + wanted_size);
            HEAP_ASSERT((((uint32_t)new_block) & BYTE_ALIGNMENT_MASK) == 0);

            new_block->block_size = block->block_size - wanted_size;
            block->block_size = wanted_size;

            insert_into_free_list(new_block);
          }

          free_bytes_remain -= block->block_size;

          if (free_bytes_remain < ever_free_bytes_remain)
          {
            ever_free_bytes_remain = free_bytes_remain;
          }

          block->block_size |= block_allocated_bit;
          block->next_free = NULL;
        }
      }
    }
  }
  MUTEX_UNLOCK(mem_mutex);

  HEAP_ASSERT((((uint32_t)reval) & (uint32_t)BYTE_ALIGNMENT_MASK) == 0);
  return reval;
}

void heap_free(void *pv)
{
  uint8_t *puc = (uint8_t *)pv;
  block_link_t *block;

  MUTEX_LOCK(mem_mutex);

  if (pv != NULL)
  {

    puc -= STRUCT_SIZE;

    block = (void *)puc;

    HEAP_ASSERT((block->block_size & block_allocated_bit) != 0);
    HEAP_ASSERT(block->next_free == NULL);

    if ((block->block_size & block_allocated_bit) != 0)
    {
      if (block->next_free == NULL)
      {

        block->block_size &= ~block_allocated_bit;

        {

          free_bytes_remain += block->block_size;
          insert_into_free_list(((block_link_t *)block));
        }
      }
    }
  }
  MUTEX_UNLOCK(mem_mutex);
}

uint32_t heap_get_free(void)
{
  return free_bytes_remain;
}

uint32_t heap_get_ever_free(void)
{
  return ever_free_bytes_remain;
}

static void heap_init(void)
{
  block_link_t *first_free_block;
  uint8_t *aligned_heap;
  uint32_t address;
  uint32_t total_heap_size = TOTAL_HEAP_SIZE;

  address = (uint32_t)heap;

  if ((address & BYTE_ALIGNMENT_MASK) != 0)
  {
    address += (BYTE_ALIGNMENT - 1);
    address &= ~((uint32_t)BYTE_ALIGNMENT_MASK);
    total_heap_size -= address - (uint32_t)heap;
  }

  aligned_heap = (uint8_t *)address;

  start.next_free = (void *)aligned_heap;
  start.block_size = (uint32_t)0;

  address = ((uint32_t)aligned_heap) + total_heap_size;
  address -= STRUCT_SIZE;
  address &= ~((uint32_t)BYTE_ALIGNMENT_MASK);
  end = (void *)address;
  end->block_size = 0;
  end->next_free = NULL;

  first_free_block = (void *)aligned_heap;
  first_free_block->block_size = address - (uint32_t)first_free_block;
  first_free_block->next_free = end;

  ever_free_bytes_remain = first_free_block->block_size;
  free_bytes_remain = first_free_block->block_size;

  block_allocated_bit = ((uint32_t)1) << ((sizeof(uint32_t) * BITS_PER_BYTE) - 1);
}

static void insert_into_free_list(block_link_t *block_to_insert)
{
  block_link_t *iterator;
  uint8_t *puc;

  for (iterator = &start; iterator->next_free < block_to_insert; iterator = iterator->next_free)
  {

  }

  puc = (uint8_t *)iterator;
  if ((puc + iterator->block_size) == (uint8_t *)block_to_insert)
  {
    iterator->block_size += block_to_insert->block_size;
    block_to_insert = iterator;
  }

  puc = (uint8_t *)block_to_insert;
  if ((puc + block_to_insert->block_size) == (uint8_t *)iterator->next_free)
  {
    if (iterator->next_free != end)
    {

      block_to_insert->block_size += iterator->next_free->block_size;
      block_to_insert->next_free = iterator->next_free->next_free;
    }
    else
    {
      block_to_insert->next_free = end;
    }
  }
  else
  {
    block_to_insert->next_free = iterator->next_free;
  }

  if (iterator != block_to_insert)
  {
    iterator->next_free = block_to_insert;
  }
}

void heap_print_block(void)
{
  uint32_t block_num = 0;
  block_link_t *block;

  for (block = start.next_free; block != end; block = block->next_free)
  {
    block_num++;
    mem_printf("block num: %3d, block size: %d\n", block_num, block->block_size);
  }
  mem_printf("free: %4d  ever free: %d\n", heap_get_free(), heap_get_ever_free());
}
