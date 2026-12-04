#ifndef __FIFO_H__
#define __FIFO_H__
#ifdef __cplusplus
"C"
{
#endif

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

#define NDEBUG
#define USE_DYNAMIC_MEMORY  

#include "stm32f4xx_hal.h"

#define FIFO_ENTER_CRITICAL __disable_irq
#define FIFO_EXIT_CRITICAL __enable_irq
#define FIFO_GET_CPU_SR __get_PRIMASK
#define FIFO_RESTORE_CPU_SR(CPU_SR) __set_PRIMASK(CPU_SR)
#define FIFO_CPU_SR_TYPE register unsigned long

  typedef struct
  {
    char *p_start_addr;  
    char *p_end_addr;    
    int free_num;        
    int used_num;        
    char *p_read_addr;   
    char *p_write_addr;  
  } fifo_s_t;

  typedef struct
  {
    char *p_start_addr;  
    char *p_end_addr;    
    int free_num;        
    int used_num;        
    int unit_size;       
    char *p_read_addr;   
    char *p_write_addr;  
  } fifo_t;

#ifdef USE_DYNAMIC_MEMORY

  fifo_s_t *fifo_s_create(int uint_cnt);

  void fifo_s_destroy(fifo_s_t * p_fifo);

#endif  

  int fifo_s_init(fifo_s_t * p_fifo, void *p_base_addr, int uint_cnt);

  int fifo_s_put(fifo_s_t * p_fifo, char element);

  int fifo_s_puts(fifo_s_t * p_fifo, char *p_source, int len);
  int fifo_s_puts_noprotect(fifo_s_t * p_fifo, char *p_source, int len);

  char fifo_s_get(fifo_s_t * p_fifo);
  int fifo_s_gets(fifo_s_t * p_fifo, char *p_dest, int len);
  int fifo_s_gets_noprotect(fifo_s_t * p_fifo, char *p_dest, int len);

  char fifo_s_preread(fifo_s_t * p_fifo, int offset);
  int fifo_s_prereads(fifo_s_t * p_fifo, char *p_dest, int offset, int len);

  char fifo_s_isempty(fifo_s_t * p_fifo);

  char fifo_s_isfull(fifo_s_t * p_fifo);

  int fifo_s_used(fifo_s_t * p_fifo);

  int fifo_s_free(fifo_s_t * p_fifo);

  void fifo_s_flush(fifo_s_t * p_fifo);
  int fifo_s_discard(fifo_s_t * p_fifo, int len);

  fifo_t *fifo_create(char unit_size, int unit_cnt);

  void fifo_destory(fifo_t * p_fifo);

  int fifo_init(fifo_t * p_fifo, void *p_base_addr, char unit_size, int unit_cnt);

  int fifo_put(fifo_t * p_fifo, void *p_element);
  int fifo_put_noprotect(fifo_t * p_fifo, void *p_element);

  int fifo_get(fifo_t * p_fifo, void *p_element);
  int fifo_get_noprotect(fifo_t * p_fifo, void *p_element);

  int fifo_pre_read(fifo_t * p_fifo, char offset, void *p_element);

  int fifo_is_empty(fifo_t * p_fifo);

  int fifo_is_full(fifo_t * p_fifo);

  int fifo_used(fifo_t * p_fifo);

  int fifo_free(fifo_t * p_fifo);

  int fifo_flush(fifo_t * p_fifo);

#ifdef __cplusplus
}
#endif

#endif  
