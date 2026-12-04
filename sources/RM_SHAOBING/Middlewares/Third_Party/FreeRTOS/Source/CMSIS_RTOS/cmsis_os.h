/* ----------------------------------------------------------------------
 * $Date:        5. February 2013
 * $Revision:    V1.02
 *
 * Project:      CMSIS-RTOS API
 * Title:        cmsis_os.h header file
 *
 * Version 0.02
 *    Initial Proposal Phase
 * Version 0.03
 *    osKernelStart added, optional feature: main started as thread
 *    osSemaphores have standard behavior
 *    osTimerCreate does not start the timer, added osTimerStart
 *    osThreadPass is renamed to osThreadYield
 * Version 1.01
 *    Support for C++ interface
 *     - const attribute removed from the osXxxxDef_t typedef's
 *     - const attribute added to the osXxxxDef macros
 *    Added: osTimerDelete, osMutexDelete, osSemaphoreDelete
 *    Added: osKernelInitialize
 * Version 1.02
 *    Control functions for short timeouts in microsecond resolution:
 *    Added: osKernelSysTick, osKernelSysTickFrequency, osKernelSysTickMicroSec
 *    Removed: osSignalGet 
 *    
 *  
 *----------------------------------------------------------------------------
 *
 * Portions Copyright © 2016 STMicroelectronics International N.V. All rights reserved.
 * Portions Copyright (c) 2013 ARM LIMITED
 * All rights reserved.
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *  - Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *  - Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *  - Neither the name of ARM  nor the names of its contributors may be used
 *    to endorse or promote products derived from this software without
 *    specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED. IN NO EVENT SHALL COPYRIGHT HOLDERS AND CONTRIBUTORS BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 *---------------------------------------------------------------------------*/

#include "FreeRTOS.h"
#include "task.h"
#include "timers.h"
#include "queue.h"
#include "semphr.h"
#include "event_groups.h"

/**
\page cmsis_os_h Header File Template: cmsis_os.h

The file \b cmsis_os.h is a template header file for a CMSIS-RTOS compliant Real-Time Operating System (RTOS).
Each RTOS that is compliant with CMSIS-RTOS shall provide a specific \b cmsis_os.h header file that represents
its implementation.

The file cmsis_os.h contains:
 - CMSIS-RTOS API function definitions
 - struct definitions for parameters and return types
 - status and priority values used by CMSIS-RTOS API functions
 - macros for defining threads and other kernel objects

<b>Name conventions and header file modifications</b>

All definitions are prefixed with \b os to give an unique name space for CMSIS-RTOS functions.
Definitions that are prefixed \b os_ are not used in the application code but local to this header file.
All definitions and functions that belong to a module are grouped and have a common prefix, i.e. \b osThread.

Definitions that are marked with <b>CAN BE CHANGED</b> can be adapted towards the needs of the actual CMSIS-RTOS implementation.
These definitions can be specific to the underlying RTOS kernel.

Definitions that are marked with <b>MUST REMAIN UNCHANGED</b> cannot be altered. Otherwise the CMSIS-RTOS implementation is no longer
compliant to the standard. Note that some functions are optional and need not to be provided by every CMSIS-RTOS implementation.

<b>Function calls from interrupt service routines</b>

The following CMSIS-RTOS functions can be called from threads and interrupt service routines (ISR):
  - \ref osSignalSet
  - \ref osSemaphoreRelease
  - \ref osPoolAlloc, \ref osPoolCAlloc, \ref osPoolFree
  - \ref osMessagePut, \ref osMessageGet
  - \ref osMailAlloc, \ref osMailCAlloc, \ref osMailGet, \ref osMailPut, \ref osMailFree

Functions that cannot be called from an ISR are verifying the interrupt status and return in case that they are called
from an ISR context the status code \b osErrorISR. In some implementations this condition might be caught using the HARD FAULT vector.

Some CMSIS-RTOS implementations support CMSIS-RTOS function calls from multiple ISR at the same time.
If this is impossible, the CMSIS-RTOS rejects calls by nested ISR functions with the status code \b osErrorISRRecursive.

<b>Define and reference object definitions</b>

With <b>\#define osObjectsExternal</b> objects are defined as external symbols. This allows to create a consistent header file
that is used throughout a project as shown below:

<i>Header File</i>
\code
#include <cmsis_os.h>                                         // CMSIS RTOS header file

// Thread definition
extern void thread_sample (void const *argument);             // function prototype
osThreadDef (thread_sample, osPriorityBelowNormal, 1, 100);

// Pool definition
osPoolDef(MyPool, 10, long);
\endcode

This header file defines all objects when included in a C/C++ source file. When <b>\#define osObjectsExternal</b> is
present before the header file, the objects are defined as external symbols. A single consistent header file can therefore be
used throughout the whole project.

<i>Example</i>
\code
#include "osObjects.h"     // Definition of the CMSIS-RTOS objects
\endcode

\code
#define osObjectExternal   // Objects will be defined as external symbols
#include "osObjects.h"     // Reference to the CMSIS-RTOS objects
\endcode

*/

#ifndef _CMSIS_OS_H
#define _CMSIS_OS_H

#define osCMSIS           0x10002       

#define osCMSIS_KERNEL    0x10000	    

#define osKernelSystemId "KERNEL V1.00"    

#define osFeature_MainThread   1        
#define osFeature_Pool         1        
#define osFeature_MailQ        1        
#define osFeature_MessageQ     1        
#define osFeature_Signals      8        
#define osFeature_Semaphore    1       
#define osFeature_Wait         0        
#define osFeature_SysTick      1        

#ifdef  __cplusplus
extern "C"
{
#endif

typedef enum  {
  osPriorityIdle          = -3,           
  osPriorityLow           = -2,           
  osPriorityBelowNormal   = -1,           
  osPriorityNormal        =  0,           
  osPriorityAboveNormal   = +1,           
  osPriorityHigh          = +2,           
  osPriorityRealtime      = +3,           
  osPriorityError         =  0x84         
} osPriority;

#define osWaitForever     0xFFFFFFFF      

typedef enum  {
  osOK                    =     0,        
  osEventSignal           =  0x08,        
  osEventMessage          =  0x10,        
  osEventMail             =  0x20,        
  osEventTimeout          =  0x40,        
  osErrorParameter        =  0x80,        
  osErrorResource         =  0x81,        
  osErrorTimeoutResource  =  0xC1,        
  osErrorISR              =  0x82,        
  osErrorISRRecursive     =  0x83,        
  osErrorPriority         =  0x84,        
  osErrorNoMemory         =  0x85,        
  osErrorValue            =  0x86,        
  osErrorOS               =  0xFF,        
  os_status_reserved      =  0x7FFFFFFF   
} osStatus;

#if ( INCLUDE_eTaskGetState == 1 )

typedef enum {
	osThreadRunning   = 0x0,	       
	osThreadReady     = 0x1 ,			         
	osThreadBlocked   = 0x2,		         
	osThreadSuspended = 0x3,	       
	osThreadDeleted   = 0x4,		              
  osThreadError     = 0x7FFFFFFF
} osThreadState;
#endif  

typedef enum  {
  osTimerOnce             =     0,        
  osTimerPeriodic         =     1         
} os_timer_type;

typedef void (*os_pthread) (void const *argument);

typedef void (*os_ptimer) (void const *argument);

typedef TaskHandle_t osThreadId;

typedef TimerHandle_t osTimerId;

typedef SemaphoreHandle_t osMutexId;

typedef SemaphoreHandle_t osSemaphoreId;

typedef struct os_pool_cb *osPoolId;

typedef QueueHandle_t osMessageQId;

typedef struct os_mailQ_cb *osMailQId;

#if( configSUPPORT_STATIC_ALLOCATION == 1 )

typedef StaticTask_t               osStaticThreadDef_t;
typedef StaticTimer_t              osStaticTimerDef_t;
typedef StaticSemaphore_t          osStaticMutexDef_t;         
typedef StaticSemaphore_t          osStaticSemaphoreDef_t;
typedef StaticQueue_t              osStaticMessageQDef_t;

#endif

typedef struct os_thread_def  {
  char                   *name;         
  os_pthread             pthread;       
  osPriority             tpriority;     
  uint32_t               instances;     
  uint32_t               stacksize;     
#if( configSUPPORT_STATIC_ALLOCATION == 1 )
  uint32_t               *buffer;       
  osStaticThreadDef_t    *controlblock;      
#endif
} osThreadDef_t;

typedef struct os_timer_def  {
  os_ptimer                 ptimer;     
#if( configSUPPORT_STATIC_ALLOCATION == 1 )
  osStaticTimerDef_t        *controlblock;       
#endif
} osTimerDef_t;

typedef struct os_mutex_def  {
  uint32_t                   dummy;     
#if( configSUPPORT_STATIC_ALLOCATION == 1 )
  osStaticMutexDef_t         *controlblock;       
#endif
} osMutexDef_t;

typedef struct os_semaphore_def  {
  uint32_t                   dummy;     
#if( configSUPPORT_STATIC_ALLOCATION == 1 )
  osStaticSemaphoreDef_t     *controlblock;       
#endif
} osSemaphoreDef_t;

typedef struct os_pool_def  {
  uint32_t                 pool_sz;     
  uint32_t                 item_sz;     
  void                       *pool;     
} osPoolDef_t;

typedef struct os_messageQ_def  {
  uint32_t                queue_sz;     
  uint32_t                item_sz;     
#if( configSUPPORT_STATIC_ALLOCATION == 1 )
  uint8_t                 *buffer;       
  osStaticMessageQDef_t   *controlblock;      
#endif

} osMessageQDef_t;

typedef struct os_mailQ_def  {
  uint32_t                queue_sz;     
  uint32_t                 item_sz;     
  struct os_mailQ_cb **cb;
} osMailQDef_t;

typedef struct  {
  osStatus                 status;      
  union  {
    uint32_t                    v;      
    void                       *p;      
    int32_t               signals;      
  } value;                              
  union  {
    osMailQId             mail_id;      
    osMessageQId       message_id;      
  } def;                                
} osEvent;

osStatus osKernelInitialize (void);

osStatus osKernelStart (void);

int32_t osKernelRunning(void);

#if (defined (osFeature_SysTick)  &&  (osFeature_SysTick != 0))      

uint32_t osKernelSysTick (void);

#define osKernelSysTickFrequency      (configTICK_RATE_HZ)

#define osKernelSysTickMicroSec(microsec) (((uint64_t)microsec * (osKernelSysTickFrequency)) / 1000000)

#endif     

#if defined (osObjectsExternal)   
#define osThreadDef(name, thread, priority, instances, stacksz)  \
extern const osThreadDef_t os_thread_def_##name
#else                             

#if( configSUPPORT_STATIC_ALLOCATION == 1 )
#define osThreadDef(name, thread, priority, instances, stacksz)  \
const osThreadDef_t os_thread_def_##name = \
{ #name, (thread), (priority), (instances), (stacksz), NULL, NULL }

#define osThreadStaticDef(name, thread, priority, instances, stacksz, buffer, control)  \
const osThreadDef_t os_thread_def_##name = \
{ #name, (thread), (priority), (instances), (stacksz), (buffer), (control) }
#else  

#define osThreadDef(name, thread, priority, instances, stacksz)  \
const osThreadDef_t os_thread_def_##name = \
{ #name, (thread), (priority), (instances), (stacksz)}
#endif
#endif

#define osThread(name)  \
&os_thread_def_##name

osThreadId osThreadCreate (const osThreadDef_t *thread_def, void *argument);

osThreadId osThreadGetId (void);

osStatus osThreadTerminate (osThreadId thread_id);

osStatus osThreadYield (void);

osStatus osThreadSetPriority (osThreadId thread_id, osPriority priority);

osPriority osThreadGetPriority (osThreadId thread_id);

osStatus osDelay (uint32_t millisec);

#if (defined (osFeature_Wait)  &&  (osFeature_Wait != 0))      

osEvent osWait (uint32_t millisec);

#endif   

#if defined (osObjectsExternal)   
#define osTimerDef(name, function)  \
extern const osTimerDef_t os_timer_def_##name
#else                             

#if( configSUPPORT_STATIC_ALLOCATION == 1 ) 
#define osTimerDef(name, function)  \
const osTimerDef_t os_timer_def_##name = \
{ (function), NULL }

#define osTimerStaticDef(name, function, control)  \
const osTimerDef_t os_timer_def_##name = \
{ (function), (control) }
#else  
#define osTimerDef(name, function)  \
const osTimerDef_t os_timer_def_##name = \
{ (function) }
#endif
#endif

#define osTimer(name) \
&os_timer_def_##name

osTimerId osTimerCreate (const osTimerDef_t *timer_def, os_timer_type type, void *argument);

osStatus osTimerStart (osTimerId timer_id, uint32_t millisec);

osStatus osTimerStop (osTimerId timer_id);

osStatus osTimerDelete (osTimerId timer_id);

int32_t osSignalSet (osThreadId thread_id, int32_t signals);

int32_t osSignalClear (osThreadId thread_id, int32_t signals);

osEvent osSignalWait (int32_t signals, uint32_t millisec);

#if defined (osObjectsExternal)   
#define osMutexDef(name)  \
extern const osMutexDef_t os_mutex_def_##name
#else                             

#if( configSUPPORT_STATIC_ALLOCATION == 1 )
#define osMutexDef(name)  \
const osMutexDef_t os_mutex_def_##name = { 0, NULL }

#define osMutexStaticDef(name, control)  \
const osMutexDef_t os_mutex_def_##name = { 0, (control) }
#else  
#define osMutexDef(name)  \
const osMutexDef_t os_mutex_def_##name = { 0 }

#endif

#endif

#define osMutex(name)  \
&os_mutex_def_##name

osMutexId osMutexCreate (const osMutexDef_t *mutex_def);

osStatus osMutexWait (osMutexId mutex_id, uint32_t millisec);

osStatus osMutexRelease (osMutexId mutex_id);

osStatus osMutexDelete (osMutexId mutex_id);

#if (defined (osFeature_Semaphore)  &&  (osFeature_Semaphore != 0))      

#if defined (osObjectsExternal)   
#define osSemaphoreDef(name)  \
extern const osSemaphoreDef_t os_semaphore_def_##name
#else                             

#if( configSUPPORT_STATIC_ALLOCATION == 1 )
#define osSemaphoreDef(name)  \
const osSemaphoreDef_t os_semaphore_def_##name = { 0, NULL }

#define osSemaphoreStaticDef(name, control)  \
const osSemaphoreDef_t os_semaphore_def_##name = { 0, (control) }

#else  
#define osSemaphoreDef(name)  \
const osSemaphoreDef_t os_semaphore_def_##name = { 0 }
#endif
#endif

#define osSemaphore(name)  \
&os_semaphore_def_##name

osSemaphoreId osSemaphoreCreate (const osSemaphoreDef_t *semaphore_def, int32_t count);

int32_t osSemaphoreWait (osSemaphoreId semaphore_id, uint32_t millisec);

osStatus osSemaphoreRelease (osSemaphoreId semaphore_id);

osStatus osSemaphoreDelete (osSemaphoreId semaphore_id);

#endif      

#if (defined (osFeature_Pool)  &&  (osFeature_Pool != 0))   

#if defined (osObjectsExternal)   
#define osPoolDef(name, no, type)   \
extern const osPoolDef_t os_pool_def_##name
#else                             
#define osPoolDef(name, no, type)   \
const osPoolDef_t os_pool_def_##name = \
{ (no), sizeof(type), NULL }
#endif

#define osPool(name) \
&os_pool_def_##name

osPoolId osPoolCreate (const osPoolDef_t *pool_def);

void *osPoolAlloc (osPoolId pool_id);

void *osPoolCAlloc (osPoolId pool_id);

osStatus osPoolFree (osPoolId pool_id, void *block);

#endif    

#if (defined (osFeature_MessageQ)  &&  (osFeature_MessageQ != 0))      

#if defined (osObjectsExternal)   
#define osMessageQDef(name, queue_sz, type)   \
extern const osMessageQDef_t os_messageQ_def_##name
#else                             
#if( configSUPPORT_STATIC_ALLOCATION == 1 )
#define osMessageQDef(name, queue_sz, type)   \
const osMessageQDef_t os_messageQ_def_##name = \
{ (queue_sz), sizeof (type), NULL, NULL  }

#define osMessageQStaticDef(name, queue_sz, type, buffer, control)   \
const osMessageQDef_t os_messageQ_def_##name = \
{ (queue_sz), sizeof (type) , (buffer), (control)}
#else  
#define osMessageQDef(name, queue_sz, type)   \
const osMessageQDef_t os_messageQ_def_##name = \
{ (queue_sz), sizeof (type) }

#endif
#endif

#define osMessageQ(name) \
&os_messageQ_def_##name

osMessageQId osMessageCreate (const osMessageQDef_t *queue_def, osThreadId thread_id);

osStatus osMessagePut (osMessageQId queue_id, uint32_t info, uint32_t millisec);

osEvent osMessageGet (osMessageQId queue_id, uint32_t millisec);

#endif      

#if (defined (osFeature_MailQ)  &&  (osFeature_MailQ != 0))      

#if defined (osObjectsExternal)   
#define osMailQDef(name, queue_sz, type) \
extern struct os_mailQ_cb *os_mailQ_cb_##name \
extern osMailQDef_t os_mailQ_def_##name
#else                             
#define osMailQDef(name, queue_sz, type) \
struct os_mailQ_cb *os_mailQ_cb_##name; \
const osMailQDef_t os_mailQ_def_##name =  \
{ (queue_sz), sizeof (type), (&os_mailQ_cb_##name) }
#endif

#define osMailQ(name)  \
&os_mailQ_def_##name

osMailQId osMailCreate (const osMailQDef_t *queue_def, osThreadId thread_id);

void *osMailAlloc (osMailQId queue_id, uint32_t millisec);

void *osMailCAlloc (osMailQId queue_id, uint32_t millisec);

osStatus osMailPut (osMailQId queue_id, void *mail);

osEvent osMailGet (osMailQId queue_id, uint32_t millisec);

osStatus osMailFree (osMailQId queue_id, void *mail);

#endif   

void osSystickHandler(void);

#if ( INCLUDE_eTaskGetState == 1 )

osThreadState osThreadGetState(osThreadId thread_id);
#endif  

#if ( INCLUDE_eTaskGetState == 1 )

osStatus osThreadIsSuspended(osThreadId thread_id);

#endif  

osStatus osThreadSuspend (osThreadId thread_id);

osStatus osThreadResume (osThreadId thread_id);

osStatus osThreadSuspendAll (void);

osStatus osThreadResumeAll (void);

osStatus osDelayUntil (uint32_t *PreviousWakeTime, uint32_t millisec);

osStatus osAbortDelay(osThreadId thread_id);

osStatus osThreadList (uint8_t *buffer);

osEvent osMessagePeek (osMessageQId queue_id, uint32_t millisec);

uint32_t osMessageWaiting(osMessageQId queue_id);

uint32_t osMessageAvailableSpace(osMessageQId queue_id);

osStatus osMessageDelete (osMessageQId queue_id);

osMutexId osRecursiveMutexCreate (const osMutexDef_t *mutex_def);

osStatus osRecursiveMutexRelease (osMutexId mutex_id);

osStatus osRecursiveMutexWait (osMutexId mutex_id, uint32_t millisec);

uint32_t osSemaphoreGetCount(osSemaphoreId semaphore_id);

#ifdef  __cplusplus
}
#endif

#endif   
