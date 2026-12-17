/**
 * @file main.c
 * @brief Bootloader entry point for STM32L476RG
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

#include <stdbool.h>
#include <stdint.h>

#include "stm32l476xx.h"
#include "memory_map.h"
#include "main.h"
#include "drv_clk.h"
#include "drv_pwm.h"
#include "drv_timer.h"

static volatile bool jump_flag = false;

static void bootloader_jump_to_app(void);
static bool is_valid_app_vector_table(uint32_t app_msp, uint32_t app_reset);
static void timer_callback(void);

/**
 * @brief Bootloader entry point.
 *
 * @return int Unused in bare-metal execution (loops indefinitely).
 */
int main(void)
{
    SystemInit();
    /* Ensure VTOR points to active bank Flash (required when ST ROM boots BFB2 = 1) */
    SCB->VTOR = FLASH_BOOTLOADER_START;
    __DSB();
    __ISB();

    drv_clk_init();

    drv_pwm_init(1U, 100U);
    drv_pwm_enable();

    drv_timer_init(timer_callback);
    drv_timer_enable();

    /* Wait in Thread mode until the timer ISR sets the flag */
    while (!jump_flag)
    {
        __WFI(); /* Wait For Interrupt to save power while idling */
    }

    bootloader_jump_to_app();

    return 0;
}

static void timer_callback(void)
{
    jump_flag = true;
}

static bool is_valid_app_vector_table(uint32_t app_msp, uint32_t app_reset)
{
    const bool msp_in_sram1 = (app_msp >= SRAM1_BASE_ADDR) &&
                              (app_msp <= (SRAM1_BASE_ADDR + SRAM1_SIZE_BYTES));
    const bool msp_in_sram2 = (app_msp >= SRAM2_BASE_ADDR) &&
                              (app_msp <= (SRAM2_BASE_ADDR + SRAM2_SIZE_BYTES));
    const bool msp_valid    = (msp_in_sram1 || msp_in_sram2) && ((app_msp & 0x7U) == 0U);
    const bool reset_valid  = (app_reset >= FLASH_APP_START) &&
                              (app_reset <= FLASH_APP_END) &&
                              ((app_reset & 0x1U) != 0U);

    return (msp_valid && reset_valid);
}

static void bootloader_jump_to_app(void)
{
    const volatile uint32_t *const vector_table = (const volatile uint32_t *)FLASH_APP_START;
    
    const uint32_t app_msp = vector_table[0];
    const uint32_t app_reset = vector_table[1];

    if (is_valid_app_vector_table(app_msp, app_reset))
    {
        drv_timer_disable();
        drv_pwm_disable();
        drv_clk_deinit();

        /* 1. Disable global interrupts */
        __disable_irq();

        /* 2. Clear NVIC enable and pending registers */
        for (uint8_t i = 0U; i < 8U; i++)
        {
            NVIC->ICER[i] = 0xFFFFFFFFU;
            NVIC->ICPR[i] = 0xFFFFFFFFU;
        }

        __DSB();

        /* 3. Reset SysTick timer and clear pending SysTick exception */
        SysTick->CTRL = 0U;
        SysTick->LOAD = 0U;
        SysTick->VAL  = 0U;
        SCB->ICSR     = SCB_ICSR_PENDSTCLR_Msk;

        /* 4. Update VTOR register */
        SCB->VTOR = FLASH_APP_START;

        __enable_irq();

        /* 5. Hand over control via isolated assembly stub */
        execute_user_code(app_msp, app_reset);
    }
}
