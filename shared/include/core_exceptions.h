/**
 * @file core_exceptions.h
 * @brief Cortex-M4 core exception handler declarations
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

#ifndef CORE_EXCEPTIONS_H
#define CORE_EXCEPTIONS_H

#include <stdint.h>

extern uint32_t _sidata[];
extern uint32_t _sdata[];
extern uint32_t _edata[];
extern uint32_t _sbss[];
extern uint32_t _ebss[];

extern void __libc_init_array(void);
extern int main(void);

/**
 * @brief Reset exception handler (C runtime startup and entry to main).
 */
void Reset_Handler(void);

/**
 * @brief Non-Maskable Interrupt exception handler.
 */
void NMI_Handler(void);

/**
 * @brief HardFault exception handler.
 */
void HardFault_Handler(void);

/**
 * @brief Supervisor Call (SVC) exception handler.
 */
void SVC_Handler(void);

/**
 * @brief PendSV exception handler.
 */
void PendSV_Handler(void);

/**
 * @brief System Tick timer (SysTick) exception handler.
 */
void SysTick_Handler(void);

#endif /* CORE_EXCEPTIONS_H */
