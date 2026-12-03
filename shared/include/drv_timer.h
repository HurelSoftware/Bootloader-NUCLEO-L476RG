/**
 * @file drv_timer.h
 * @brief Bare-metal STM32L476RG timer driver interface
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

#ifndef DRV_TIMER_H
#define DRV_TIMER_H

typedef void (*tim6_timeout_cb_t)(void);

/**
 * @brief Initialize the timer peripheral.
 */
void drv_timer_init(tim6_timeout_cb_t callback);

/**
 * @brief Enable and start the timer counter.
 */
void drv_timer_enable(void);

/**
 * @brief Stop and disable the timer counter.
 */
void drv_timer_disable(void);

#endif /* DRV_TIMER_H */
