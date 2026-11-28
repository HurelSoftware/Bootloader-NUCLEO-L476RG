/**
 * @file drv_uart.h
 * @brief Bare-metal STM32L476RG UART driver for ST-Link VCP (USART2 on PA2/PA3)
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

#ifndef DRV_UART_H
#define DRV_UART_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/**
 * @brief Initialize GPIOA PA2/PA3 (AF7) and USART2 in 8N1 mode.
 *
 * @param[in] baudrate Target baud rate in bps (must be > 0).
 */
void drv_uart_init(uint32_t baudrate);

/**
 * @brief Enable the USART2 peripheral.
 */
void drv_uart_enable(void);

/**
 * @brief Wait for ongoing transmission to complete and disable USART2.
 */
void drv_uart_disable(void);

/**
 * @brief Transmit a byte buffer over USART2.
 *
 * @param[in] data Pointer to the transmit buffer.
 * @param[in] len  Number of bytes to transmit.
 */
void drv_uart_write(const uint8_t *data, size_t len);

/**
 * @brief Receive a byte buffer over USART2 with a cycle-based timeout.
 *
 * @param[out] data           Pointer to the destination receive buffer.
 * @param[in]  len            Number of bytes to receive.
 * @param[in]  timeout_cycles Maximum polling iterations per byte (0 = no timeout).
 *
 * @return bool true if all bytes were received, false on invalid arguments or timeout.
 */
bool drv_uart_read(uint8_t *data, size_t len, uint32_t timeout_cycles);

#endif /* DRV_UART_H */
