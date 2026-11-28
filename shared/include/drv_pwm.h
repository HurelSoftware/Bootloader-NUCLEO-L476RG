/**
 * @file drv_pwm.h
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

#ifndef DRV_PWM_H
#define DRV_PWM_H

#include <stdint.h>

/**
 * @brief Initialize GPIOA PA5 (AF1) and TIM2_CH1 for PWM output.
 *
 * @param[in] freq_hz      Target PWM frequency in Hz (must be > 0).
 * @param[in] duty_percent Initial duty cycle percentage (0 to 100).
 */
void drv_pwm_init(uint32_t freq_hz, uint8_t duty_percent);

/**
 * @brief Start the TIM2 counter and enable PWM output on PA5.
 */
void drv_pwm_enable(void);

/**
 * @brief Stop the TIM2 counter and disable PWM output on PA5.
 */
void drv_pwm_disable(void);

/**
 * @brief Update the PWM duty cycle on TIM2_CH1.
 *
 * @param[in] duty_percent Duty cycle percentage (0 to 100).
 */
void drv_pwm_set_duty(uint8_t duty_percent);

#endif /* DRV_PWM_H */
