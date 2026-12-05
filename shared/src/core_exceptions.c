/**
 * @file core_exceptions.c
 * @brief Cortex-M4 core exception and reset startup handlers
 * @project Bootloader-NUCLEO-L476RG
 *
 * @author Morgan Hurel
 * @copyright Copyright (c) 2026 Morgan Hurel
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "core_exceptions.h"
#include <stdint.h>

#include "stm32l476xx.h"

extern uint32_t _sidata[];
extern uint32_t _sdata[];
extern uint32_t _edata[];
extern uint32_t _sbss[];
extern uint32_t _ebss[];

extern void SystemInit(void);
extern void __libc_init_array(void);
extern int main(void);

/**
 * @brief Reset exception handler (C runtime startup and entry to main).
 */
void Reset_Handler(void)
{
    const uint32_t *src = _sidata;
    uint32_t *dst = _sdata;

    /* 1. Initialize .data segment */
    while ((uintptr_t)dst < (uintptr_t)_edata)
    {
        *dst++ = *src++;
    }

    /* 2. Zero-initialize .bss segment */
    dst = _sbss;
    while ((uintptr_t)dst < (uintptr_t)_ebss)
    {
        *dst++ = 0U;
    }

    /* 3. Initialize MCU system (FPU and VTOR) */
    SystemInit();

    /* 4. Initialize standard library / static constructors */
    __libc_init_array();

    /* 5. Enter application */
    (void)main();

    /* 6. Fallback trap */
    while (1)
    {
        __WFI();
    }
}

/**
 * @brief Non-Maskable Interrupt exception handler.
 */
void NMI_Handler(void)
{
    /* TODO: Handle Non-Maskable Interrupt (e.g., CSS clock failure). */
    while (1)
    {
        __WFI();
    }
}

/**
 * @brief HardFault exception handler.
 */
void HardFault_Handler(void)
{
    /* TODO: Capture fault status registers (CFSR/HFSR) or reset safely. */
    while (1)
    {
        __WFI();
    }
}

/**
 * @brief Supervisor Call (SVC) exception handler.
 */
void SVC_Handler(void)
{
    /* TODO: Implement Supervisor Call handler if needed. */
}

/**
 * @brief PendSV exception handler.
 */
void PendSV_Handler(void)
{
    /* TODO: Implement PendSV handler if needed. */
}

/**
 * @brief System Tick timer (SysTick) exception handler.
 */
void SysTick_Handler(void)
{
    /* TODO: Increment system millisecond tick counter. */
}
