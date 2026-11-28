/**
 * @file drv_clk.c
 * @brief Bare-metal STM32L476RG system clock driver implementation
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

#include "drv_clk.h"
#include "stm32l476xx.h"

/**
 * @brief Initialize the system clock configuration.
 */
void drv_clk_init(void)
{
    // 1. Set Flash latency to 4 wait states + enable caches & prefetch (for 80 MHz in Range 1)
    FLASH->ACR = FLASH_ACR_LATENCY_4WS | FLASH_ACR_PRFTEN | FLASH_ACR_ICEN | FLASH_ACR_DCEN;
    while ((FLASH->ACR & FLASH_ACR_LATENCY) != FLASH_ACR_LATENCY_4WS);

    // 2. Ensure PLL is disabled before configuring
    RCC->CR &= ~RCC_CR_PLLON;
    while (RCC->CR & RCC_CR_PLLRDY);

    // 3. Configure PLL: Source = MSI (4 MHz), PLLM = 1 (0), PLLN = 40, PLLR = 2 (0), enable PLLR
    RCC->PLLCFGR = RCC_PLLCFGR_PLLSRC_MSI
                | (0U << RCC_PLLCFGR_PLLM_Pos)   // /1 -> 4 MHz input
                | (40U << RCC_PLLCFGR_PLLN_Pos)  // x40 -> 160 MHz VCO
                | (0U << RCC_PLLCFGR_PLLR_Pos)   // /2 -> 80 MHz PLLCLK
                | RCC_PLLCFGR_PLLREN;

    // 4. Enable PLL and wait for lock
    RCC->CR |= RCC_CR_PLLON;
    while (!(RCC->CR & RCC_CR_PLLRDY));

    // 5. Switch SYSCLK to PLL and wait until active (HPRE, PPRE1, PPRE2 remain /1)
    RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW) | RCC_CFGR_SW_PLL;
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL);

    // 6. Update CMSIS SystemCoreClock variable (if used)
    SystemCoreClock = 80000000U;
}
