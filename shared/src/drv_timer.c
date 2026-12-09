/**
 * @file drv_timer.c
 * @brief Bare-metal STM32L476RG timer driver implementation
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

#include <stddef.h>

#include "stm32l476xx.h" 
#include "drv_timer.h"

static tim6_timeout_cb_t g_timeout_cb = NULL;

/**
 * @brief Initialize the timer peripheral.
 */
void drv_timer_init(tim6_timeout_cb_t callback)
{
    NVIC_DisableIRQ(TIM6_DAC_IRQn);
    g_timeout_cb = callback;

    /* 1. Enable TIM6 clock on APB1 */
    RCC->APB1ENR1 |= RCC_APB1ENR1_TIM6EN;
    (void)RCC->APB1ENR1;

    /* 2. One-Pulse Mode + URS so UG does not trigger an immediate interrupt */
    TIM6->CR1 = TIM_CR1_URS | TIM_CR1_OPM;
    TIM6->PSC = 40000U - 1U;  /* 80 MHz / 40000 = 2 kHz (0.5 ms tick) */
    TIM6->ARR = 10000U - 1U;  /* 10,000 * 0.5 ms = 5.000 s (fits in 16-bit ARR) */

    /* 3. Load shadow registers and clear status flag */
    TIM6->EGR = TIM_EGR_UG;
    TIM6->SR  = 0U;

    /* 4. Enable Update Interrupt and NVIC line */
    TIM6->DIER = TIM_DIER_UIE;
    NVIC_ClearPendingIRQ(TIM6_DAC_IRQn);
    NVIC_EnableIRQ(TIM6_DAC_IRQn);

    /* 5. Start counter */
    TIM6->CR1 |= TIM_CR1_CEN;
}

/**
 * @brief Enable and start the timer counter.
 */
void drv_timer_enable(void)
{
    TIM6->CR1 |= TIM_CR1_CEN;
}

/**
 * @brief Stop and disable the timer counter.
 */
void drv_timer_disable(void)
{
    TIM6->CR1  = 0U;
    TIM6->DIER = 0U;
    TIM6->SR   = 0U;

    NVIC_DisableIRQ(TIM6_DAC_IRQn);
    NVIC_ClearPendingIRQ(TIM6_DAC_IRQn);

    RCC->APB1RSTR1 |= RCC_APB1RSTR1_TIM6RST;
    RCC->APB1RSTR1 &= ~RCC_APB1RSTR1_TIM6RST;
    RCC->APB1ENR1  &= ~RCC_APB1ENR1_TIM6EN;
}

void TIM6_DAC_IRQHandler(void)
{
    if ((TIM6->SR & TIM_SR_UIF) != 0U)
    {
        TIM6->SR &= ~TIM_SR_UIF;

        tim6_timeout_cb_t cb = g_timeout_cb;
        if (cb != NULL)
        {
            cb();
        }
    }
}