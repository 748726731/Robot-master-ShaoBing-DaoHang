/*
 * Copyright (c) 2022 Arm Limited. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Licensed under the Apache License, Version 2.0 (the License); you may
 * not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an AS IS BASIS, WITHOUT
 * WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#ifndef ARMCM85_H
#define ARMCM85_H

#ifdef __cplusplus
extern "C" {
#endif

typedef enum IRQn
{

  NonMaskableInt_IRQn           = -14,      
  HardFault_IRQn                = -13,      
  MemoryManagement_IRQn         = -12,      
  BusFault_IRQn                 = -11,      
  UsageFault_IRQn               = -10,      
  SecureFault_IRQn              =  -9,      
  SVCall_IRQn                   =  -5,      
  DebugMonitor_IRQn             =  -4,      
  PendSV_IRQn                   =  -2,      
  SysTick_IRQn                  =  -1,      

  Interrupt0_IRQn               =   0,
  Interrupt1_IRQn               =   1,
  Interrupt2_IRQn               =   2,
  Interrupt3_IRQn               =   3,
  Interrupt4_IRQn               =   4,
  Interrupt5_IRQn               =   5,
  Interrupt6_IRQn               =   6,
  Interrupt7_IRQn               =   7,
  Interrupt8_IRQn               =   8,
  Interrupt9_IRQn               =   9

 ,TIMER0_IRQn                   =  10,
  UART0RX_IRQn                  =  11,
  UART0TX_IRQn                  =  12
} IRQn_Type;

#if   defined (__CC_ARM)
  #pragma push
  #pragma anon_unions
#elif defined (__ICCARM__)
  #pragma language=extended
#elif defined(__ARMCC_VERSION) && (__ARMCC_VERSION >= 6010050)
  #pragma clang diagnostic push
  #pragma clang diagnostic ignored "-Wc11-extensions"
  #pragma clang diagnostic ignored "-Wreserved-id-macro"
#elif defined (__GNUC__)

#elif defined (__TMS470__)

#elif defined (__TASKING__)
  #pragma warning 586
#elif defined (__CSMC__)

#else
  #warning Not supported compiler type
#endif

#define __CM85_REV                0x0001U    
#define __NVIC_PRIO_BITS          3U         
#define __Vendor_SysTickConfig    0U         
#define __VTOR_PRESENT            1U         
#define __MPU_PRESENT             1U         
#define __FPU_PRESENT             1U         
#define __FPU_DP                  1U         
#define __DSP_PRESENT             1U         
#define __SAUREGION_PRESENT       1U         
#define __PMU_PRESENT             1U         
#define __PMU_NUM_EVENTCNT        8U         
#define __ICACHE_PRESENT          1U         
#define __DCACHE_PRESENT          1U         

#include "core_cm85.h"                       
#include "system_ARMCM85.h"                  

#if   defined (__CC_ARM)
  #pragma pop
#elif defined (__ICCARM__)

#elif (defined(__ARMCC_VERSION) && (__ARMCC_VERSION >= 6010050))
  #pragma clang diagnostic pop
#elif defined (__GNUC__)

#elif defined (__TMS470__)

#elif defined (__TASKING__)
  #pragma warning restore
#elif defined (__CSMC__)

#else
  #warning Not supported compiler type
#endif

#ifdef __cplusplus
}
#endif

#endif   
