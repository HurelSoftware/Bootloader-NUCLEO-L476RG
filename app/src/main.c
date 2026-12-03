/**
 * @file main.c
 * @brief Test application entry point for STM32L476RG bootloader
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

#include "stm32l476xx.h" 
#include "drv_clk.h"
#include "drv_pwm.h"

/**
 * @brief Application entry point.
 *
 * @return int Unused in bare-metal execution (loops indefinitely).
 */
int main(void)
{
    /* Initialisation minimale */
    SystemInit();
    drv_clk_init();

    drv_pwm_init(1U, 50U);
    drv_pwm_enable();

    while (1)
    {
        __WFI();
    }

    return 0;
}