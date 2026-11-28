/**
 * @file drv_pwm.c
 * @brief Bare-metal STM32L476RG PWM driver for LD2 (PA5 / TIM2_CH1)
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

#include "drv_pwm.h"

#include "stm32l476xx.h"

/**
 * @brief Initialize GPIOA PA5 (AF1) and TIM2_CH1 for PWM output.
 *
 * @param[in] freq_hz      Target PWM frequency in Hz (must be > 0).
 * @param[in] duty_percent Initial duty cycle percentage (0 to 100).
 */
void drv_pwm_init(uint32_t freq_hz, uint8_t duty_percent)
{
    if ((freq_hz > 0U) && (duty_percent <= 100U))
    {
        uint32_t total_ticks = SystemCoreClock / freq_hz;
        uint32_t psc = total_ticks / 65536U;
        uint32_t period = total_ticks / (psc + 1U);
        uint32_t arr = (period > 0U) ? (period - 1U) : 0U;

        RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN;
        RCC->APB1ENR1 |= RCC_APB1ENR1_TIM2EN;
        (void)RCC->APB1ENR1;

        GPIOA->MODER &= ~GPIO_MODER_MODE5_Msk;
        GPIOA->MODER |= (2U << GPIO_MODER_MODE5_Pos);
        GPIOA->AFR[0] &= ~GPIO_AFRL_AFSEL5_Msk;
        GPIOA->AFR[0] |= (1U << GPIO_AFRL_AFSEL5_Pos); /* AF1 = TIM2_CH1 */

        TIM2->CR1 &= ~TIM_CR1_CEN;
        TIM2->PSC = psc;
        TIM2->ARR = arr;
        TIM2->CCR1 = ((arr + 1U) * (uint32_t)duty_percent) / 100U;

        TIM2->CCMR1 &= ~(TIM_CCMR1_CC1S_Msk | TIM_CCMR1_OC1M_Msk);
        TIM2->CCMR1 |= (6U << TIM_CCMR1_OC1M_Pos) | TIM_CCMR1_OC1PE;

        TIM2->CR1 |= TIM_CR1_ARPE;
        TIM2->EGR = TIM_EGR_UG;
        TIM2->SR &= ~TIM_SR_UIF;
        TIM2->CCER |= TIM_CCER_CC1E;
    }
}

/**
 * @brief Start the TIM2 counter and enable PWM output on PA5.
 */
void drv_pwm_enable(void)
{
    TIM2->CCER |= TIM_CCER_CC1E;
    TIM2->CR1 |= TIM_CR1_CEN;
}

/**
 * @brief Stop the TIM2 counter and disable PWM output on PA5.
 */
void drv_pwm_disable(void)
{
    TIM2->CR1 &= ~TIM_CR1_CEN;
    TIM2->CCER &= ~TIM_CCER_CC1E;
}

/**
 * @brief Update the PWM duty cycle on TIM2_CH1.
 *
 * @param[in] duty_percent Duty cycle percentage (0 to 100).
 */
void drv_pwm_set_duty(uint8_t duty_percent)
{
    if (duty_percent <= 100U)
    {
        TIM2->CCR1 = ((TIM2->ARR + 1U) * (uint32_t)duty_percent) / 100U;
    }
}
