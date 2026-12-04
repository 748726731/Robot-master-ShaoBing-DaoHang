/*
 * Copyright (c) 2009-2017 ARM Limited. All rights reserved.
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

  MODULE  ?startup_ARMCA5

  PUBLIC  Reset_Handler
  PUBWEAK Undef_Handler
  PUBWEAK SVC_Handler
  PUBWEAK PAbt_Handler
  PUBWEAK DAbt_Handler
  PUBWEAK IRQ_Handler
  PUBWEAK FIQ_Handler

  SECTION SVC_STACK:DATA:NOROOT(3)
  SECTION IRQ_STACK:DATA:NOROOT(3)
  SECTION FIQ_STACK:DATA:NOROOT(3)
  SECTION ABT_STACK:DATA:NOROOT(3)
  SECTION UND_STACK:DATA:NOROOT(3)
  SECTION USR_STACK:DATA:NOROOT(3)

  section RESET:CODE:NOROOT(2)
  PUBLIC  Vectors

Vectors:  
  LDR    PC, =Reset_Handler
  LDR    PC, =Undef_Handler
  LDR    PC, =SVC_Handler
  LDR    PC, =PAbt_Handler
  LDR    PC, =DAbt_Handler
  NOP
  LDR    PC, =IRQ_Handler
  LDR    PC, =FIQ_Handler

  section .text:CODE:NOROOT(4)

  EXTERN  SystemInit
  EXTERN  __iar_program_start

Reset_Handler:  

  CPSID   if

  MRC     p15, 0, R0, c0, c0, 5
  ANDS    R0, R0, #3
goToSleep:
  WFINE
  BNE     goToSleep

  MRC     p15, 0, R0, c1, c0, 0  
  BIC     R0, R0, #(0x1 << 12)  
  BIC     R0, R0, #(0x1 <<  2)  
  BIC     R0, R0, #0x1        
  BIC     R0, R0, #(0x1 << 11)  
  BIC     R0, R0, #(0x1 << 13)  
  MCR     p15, 0, R0, c1, c0, 0  
  ISB

  MRC     p15, 0, r0, c1, c0, 1  
  ORR     r0, r0, #(1 <<  1)  
  MCR     p15, 0, r0, c1, c0, 1  

  LDR    R0, =Vectors
  MCR    p15, 0, R0, c12, c0, 0

  CPS    #0x11
  LDR    SP, =SFE(FIQ_STACK)
  CPS    #0x12
  LDR    SP, =SFE(IRQ_STACK)
  CPS    #0x13
  LDR    SP, =SFE(SVC_STACK)
  CPS    #0x17
  LDR    SP, =SFE(ABT_STACK)
  CPS    #0x1B
  LDR    SP, =SFE(UND_STACK)
  CPS    #0x1F
  LDR    SP, =SFE(USR_STACK)

  BL     SystemInit

  CPSIE  if

  BL     __iar_program_start

Undef_Handler:
SVC_Handler:
PAbt_Handler:
DAbt_Handler:
IRQ_Handler:
FIQ_Handler:
Default_Handler:
  B .

  END
