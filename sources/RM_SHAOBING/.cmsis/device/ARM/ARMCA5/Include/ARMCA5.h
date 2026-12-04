/*
 * Copyright (c) 2009-2019 Arm Limited. All rights reserved.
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

#ifndef __ARMCA5_H__
#define __ARMCA5_H__

#ifdef __cplusplus
extern "C" {
#endif

typedef enum IRQn
{

  SGI0_IRQn            =  0,         
  SGI1_IRQn            =  1,         
  SGI2_IRQn            =  2,         
  SGI3_IRQn            =  3,         
  SGI4_IRQn            =  4,         
  SGI5_IRQn            =  5,         
  SGI6_IRQn            =  6,         
  SGI7_IRQn            =  7,         
  SGI8_IRQn            =  8,         
  SGI9_IRQn            =  9,         
  SGI10_IRQn           = 10,         
  SGI11_IRQn           = 11,         
  SGI12_IRQn           = 12,         
  SGI13_IRQn           = 13,         
  SGI14_IRQn           = 14,         
  SGI15_IRQn           = 15,         

  GlobalTimer_IRQn     = 27,         
  PrivTimer_IRQn       = 29,         
  PrivWatchdog_IRQn    = 30,         

  Watchdog_IRQn        = 32,         
  Timer0_IRQn          = 34,         
  Timer1_IRQn          = 35,         
  RTClock_IRQn         = 36,         
  UART0_IRQn           = 37,         
  UART1_IRQn           = 38,         
  UART2_IRQn           = 39,         
  UART3_IRQn           = 40,         
  MCI0_IRQn            = 41,         
  MCI1_IRQn            = 42,         
  AACI_IRQn            = 43,         
  Keyboard_IRQn        = 44,         
  Mouse_IRQn           = 45,         
  CLCD_IRQn            = 46,         
  Ethernet_IRQn        = 47,         
  VFS2_IRQn            = 73,         
} IRQn_Type;

#define VE_A5_MP_FLASH_BASE0                  (0x00000000UL)                                 
#define VE_A5_MP_FLASH_BASE1                  (0x0C000000UL)                                 
#define VE_A5_MP_SRAM_BASE                    (0x14000000UL)                                 
#define VE_A5_MP_PERIPH_BASE_CS2              (0x18000000UL)                                 
#define VE_A5_MP_VRAM_BASE                    (0x00000000UL + VE_A5_MP_PERIPH_BASE_CS2)      
#define VE_A5_MP_ETHERNET_BASE                (0x02000000UL + VE_A5_MP_PERIPH_BASE_CS2)      
#define VE_A5_MP_USB_BASE                     (0x03000000UL + VE_A5_MP_PERIPH_BASE_CS2)      
#define VE_A5_MP_PERIPH_BASE_CS3              (0x1C000000UL)                                 
#define VE_A5_MP_DAP_BASE                     (0x00000000UL + VE_A5_MP_PERIPH_BASE_CS3)      
#define VE_A5_MP_SYSTEM_REG_BASE              (0x00010000UL + VE_A5_MP_PERIPH_BASE_CS3)      
#define VE_A5_MP_SERIAL_BASE                  (0x00030000UL + VE_A5_MP_PERIPH_BASE_CS3)      
#define VE_A5_MP_AACI_BASE                    (0x00040000UL + VE_A5_MP_PERIPH_BASE_CS3)      
#define VE_A5_MP_MMCI_BASE                    (0x00050000UL + VE_A5_MP_PERIPH_BASE_CS3)      
#define VE_A5_MP_KMI0_BASE                    (0x00060000UL + VE_A5_MP_PERIPH_BASE_CS3)      
#define VE_A5_MP_UART_BASE                    (0x00090000UL + VE_A5_MP_PERIPH_BASE_CS3)      
#define VE_A5_MP_WDT_BASE                     (0x000F0000UL + VE_A5_MP_PERIPH_BASE_CS3)      
#define VE_A5_MP_TIMER_BASE                   (0x00110000UL + VE_A5_MP_PERIPH_BASE_CS3)      
#define VE_A5_MP_DVI_BASE                     (0x00160000UL + VE_A5_MP_PERIPH_BASE_CS3)      
#define VE_A5_MP_RTC_BASE                     (0x00170000UL + VE_A5_MP_PERIPH_BASE_CS3)      
#define VE_A5_MP_UART4_BASE                   (0x001B0000UL + VE_A5_MP_PERIPH_BASE_CS3)      
#define VE_A5_MP_CLCD_BASE                    (0x001F0000UL + VE_A5_MP_PERIPH_BASE_CS3)      
#define VE_A5_MP_PRIVATE_PERIPH_BASE          (0x2C000000UL)                                 
#define VE_A5_MP_GIC_DISTRIBUTOR_BASE         (0x00001000UL + VE_A5_MP_PRIVATE_PERIPH_BASE)  
#define VE_A5_MP_GIC_INTERFACE_BASE           (0x00000100UL + VE_A5_MP_PRIVATE_PERIPH_BASE)  
#define VE_A5_MP_PRIVATE_TIMER                (0x00000600UL + VE_A5_MP_PRIVATE_PERIPH_BASE)  
#define VE_A5_MP_PL310_BASE                   (0x000F0000UL + VE_A5_MP_PRIVATE_PERIPH_BASE)  
#define VE_A5_MP_SSRAM_BASE                   (0x2E000000UL)                                 
#define VE_A5_MP_DRAM_BASE                    (0x80000000UL)                                 
#define GIC_DISTRIBUTOR_BASE                  VE_A5_MP_GIC_DISTRIBUTOR_BASE
#define GIC_INTERFACE_BASE                    VE_A5_MP_GIC_INTERFACE_BASE
#define TIMER_BASE                            VE_A5_MP_PRIVATE_TIMER

#define L2C_310_BASE                          VE_A5_MP_PL310_BASE

#define __CA_REV        0x0000U     
#define __CORTEX_A           5U     
#define __FPU_PRESENT        1U     
#define __GIC_PRESENT        1U     
#define __TIM_PRESENT        1U     
#define __L2C_PRESENT        0U     

#include "core_ca.h"
#include <system_ARMCA5.h>

#ifdef __cplusplus
}
#endif

#endif   
