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
#include <stdbool.h>
#include <stdint.h>
#include "stm32l476xx.h"

#define CLK_POLL_TIMEOUT (100000U)

/**
 * @brief Poll a hardware register until masked bits match an expected value or timeout expires.
 *
 * @param[in] reg      Pointer to the memory-mapped register to poll.
 * @param[in] mask     Bitmask applied to the register value.
 * @param[in] expected Expected masked value.
 * @param[in] timeout  Maximum number of polling iterations.
 *
 * @return bool true if the expected register state was reached, false on timeout.
 */
static inline bool clk_wait_flag(volatile const uint32_t *reg,
                                 uint32_t mask,
                                 uint32_t expected,
                                 const uint32_t timeout)
{
    uint32_t remaining = timeout;

    while (((*reg & mask) != expected) && (remaining > 0U))
    {
        remaining--;
    }

    return ((*reg & mask) == expected);
}

/**
 * @brief Initialize the system clock configuration.
 */
void drv_clk_init(void)
{
    // 1. Set Flash latency to 4 wait states + enable caches & prefetch (for 80 MHz in Range 1)
    FLASH->ACR = FLASH_ACR_LATENCY_4WS | FLASH_ACR_PRFTEN | FLASH_ACR_ICEN | FLASH_ACR_DCEN;
    if (!clk_wait_flag(&FLASH->ACR, FLASH_ACR_LATENCY, FLASH_ACR_LATENCY_4WS, CLK_POLL_TIMEOUT))
    {
        return;
    }

    // 2. Ensure PLL is disabled before configuring
    RCC->CR &= ~RCC_CR_PLLON;
    if (!clk_wait_flag(&RCC->CR, RCC_CR_PLLRDY, 0U, CLK_POLL_TIMEOUT))
    {
        return;
    }

    // 3. Configure PLL: Source = MSI (4 MHz), PLLM = 1 (0), PLLN = 40, PLLR = 2 (0), enable PLLR
    RCC->PLLCFGR = RCC_PLLCFGR_PLLSRC_MSI
                | (0U << RCC_PLLCFGR_PLLM_Pos)   // /1 -> 4 MHz input
                | (40U << RCC_PLLCFGR_PLLN_Pos)  // x40 -> 160 MHz VCO
                | (0U << RCC_PLLCFGR_PLLR_Pos)   // /2 -> 80 MHz PLLCLK
                | RCC_PLLCFGR_PLLREN;

    // 4. Enable PLL and wait for lock
    RCC->CR |= RCC_CR_PLLON;
    if (!clk_wait_flag(&RCC->CR, RCC_CR_PLLRDY, RCC_CR_PLLRDY, CLK_POLL_TIMEOUT))
    {
        return;
    }

    // 5. Switch SYSCLK to PLL and wait until active (HPRE, PPRE1, PPRE2 remain /1)
    RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW) | RCC_CFGR_SW_PLL;
    if (!clk_wait_flag(&RCC->CFGR, RCC_CFGR_SWS, RCC_CFGR_SWS_PLL, CLK_POLL_TIMEOUT))
    {
        return;
    }

    // 6. Update CMSIS SystemCoreClock variable
    SystemCoreClock = 80000000U;
}

/**
 * @brief Deinitialize the system clock configuration.
 */
void drv_clk_deinit(void)
{
    /* 1. Ensure MSI is ON and wait until ready */
    RCC->CR |= RCC_CR_MSION;
    if (!clk_wait_flag(&RCC->CR, RCC_CR_MSIRDY, RCC_CR_MSIRDY, CLK_POLL_TIMEOUT))
    {
        return;
    }

    /* Set MSI range to 4 MHz (0110b) and select range from RCC_CR */
    RCC->CR = (RCC->CR & ~RCC_CR_MSIRANGE_Msk) | RCC_CR_MSIRANGE_6 | RCC_CR_MSIRGSEL;
    if (!clk_wait_flag(&RCC->CR, RCC_CR_MSIRDY, RCC_CR_MSIRDY, CLK_POLL_TIMEOUT))
    {
        return;
    }

    /* 2. Switch SYSCLK source back to MSI (SW = 00) */
    RCC->CFGR &= ~RCC_CFGR_SW_Msk;
    if (!clk_wait_flag(&RCC->CFGR, RCC_CFGR_SWS_Msk, RCC_CFGR_SWS_MSI, CLK_POLL_TIMEOUT))
    {
        return;
    }

    /* 3. Disable Main PLL and wait until unlocked */
    RCC->CR &= ~RCC_CR_PLLON;
    if (!clk_wait_flag(&RCC->CR, RCC_CR_PLLRDY, 0U, CLK_POLL_TIMEOUT))
    {
        return;
    }

    /* Reset PLLCFGR and AHB/APB prescalers to default reset values */
    RCC->PLLCFGR = 0x00001000U;
    RCC->CFGR    = 0x00000000U;

    /* 4. Reduce Flash latency back to 0 Wait States (valid <= 16 MHz) */
    FLASH->ACR = (FLASH->ACR & ~FLASH_ACR_LATENCY_Msk) | FLASH_ACR_LATENCY_0WS;
    (void)clk_wait_flag(&FLASH->ACR, FLASH_ACR_LATENCY_Msk, FLASH_ACR_LATENCY_0WS, CLK_POLL_TIMEOUT);

    __DSB();
    __ISB();

    SystemCoreClock = 4000000U;
}