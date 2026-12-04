/*
 * Copyright (c) 2009-2018 Arm Limited. All rights reserved.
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

#include <ARMCA5.h>

#define USR_MODE 0x10             
#define FIQ_MODE 0x11             
#define IRQ_MODE 0x12             
#define SVC_MODE 0x13             
#define ABT_MODE 0x17             
#define UND_MODE 0x1B             
#define SYS_MODE 0x1F             

void Vectors       (void) __attribute__ ((section("RESET")));
void Reset_Handler (void);

void Undef_Handler (void) __attribute__ ((weak, alias("Default_Handler")));
void SVC_Handler   (void) __attribute__ ((weak, alias("Default_Handler")));
void PAbt_Handler  (void) __attribute__ ((weak, alias("Default_Handler")));
void DAbt_Handler  (void) __attribute__ ((weak, alias("Default_Handler")));
void IRQ_Handler   (void) __attribute__ ((weak, alias("Default_Handler")));
void FIQ_Handler   (void) __attribute__ ((weak, alias("Default_Handler")));

__ASM void Vectors(void) {
  PRESERVE8

  IMPORT Undef_Handler
  IMPORT SVC_Handler
  IMPORT PAbt_Handler
  IMPORT DAbt_Handler
  IMPORT IRQ_Handler
  IMPORT FIQ_Handler
  LDR    PC, =Reset_Handler
  LDR    PC, =Undef_Handler
  LDR    PC, =SVC_Handler
  LDR    PC, =PAbt_Handler
  LDR    PC, =DAbt_Handler
  NOP
  LDR    PC, =IRQ_Handler
  LDR    PC, =FIQ_Handler
}

__ASM void Reset_Handler(void) {
  PRESERVE8

  CPSID  if                           

  MRC    p15, 0, R0, c0, c0, 5        
  ANDS   R0, R0, #3
goToSleep
  WFINE
  BNE    goToSleep

  MRC    p15, 0, R0, c1, c0, 0        
  BIC    R0, R0, #(0x1 << 12)         
  BIC    R0, R0, #(0x1 <<  2)         
  BIC    R0, R0, #0x1                 
  BIC    R0, R0, #(0x1 << 11)         
  BIC    R0, R0, #(0x1 << 13)         
  MCR    p15, 0, R0, c1, c0, 0        
  ISB

  MRC    p15, 0, r0, c1, c0, 1        
  ORR    r0, r0, #(1 <<  1)           
  MCR    p15, 0, r0, c1, c0, 1        

  LDR    R0, =Vectors
  MCR    p15, 0, R0, c12, c0, 0

  IMPORT |Image$$FIQ_STACK$$ZI$$Limit|
  IMPORT |Image$$IRQ_STACK$$ZI$$Limit|
  IMPORT |Image$$SVC_STACK$$ZI$$Limit|
  IMPORT |Image$$ABT_STACK$$ZI$$Limit|
  IMPORT |Image$$UND_STACK$$ZI$$Limit|
  IMPORT |Image$$ARM_LIB_STACK$$ZI$$Limit|
  CPS    #0x11
  LDR    SP, =|Image$$FIQ_STACK$$ZI$$Limit|
  CPS    #0x12
  LDR    SP, =|Image$$IRQ_STACK$$ZI$$Limit|
  CPS    #0x13
  LDR    SP, =|Image$$SVC_STACK$$ZI$$Limit|
  CPS    #0x17
  LDR    SP, =|Image$$ABT_STACK$$ZI$$Limit|
  CPS    #0x1B
  LDR    SP, =|Image$$UND_STACK$$ZI$$Limit|
  CPS    #0x1F
  LDR    SP, =|Image$$ARM_LIB_STACK$$ZI$$Limit|

  IMPORT SystemInit
  BL     SystemInit

  CPSIE  if

  IMPORT __main
  BL     __main
}

void Default_Handler(void) {
  while(1);
}
