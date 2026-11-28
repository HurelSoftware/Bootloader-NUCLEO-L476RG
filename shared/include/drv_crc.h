/**
 * @file drv_crc.h
 * @brief Bare-metal STM32L476RG hardware CRC-32 driver interface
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

#ifndef DRV_CRC_H
#define DRV_CRC_H

#include <stddef.h>
#include <stdint.h>

/**
 * @brief Initialize the hardware CRC peripheral clock and default polynomial.
 */
void drv_crc_init(void);

/**
 * @brief Reset the hardware CRC calculation unit to its initial value.
 */
void drv_crc_reset(void);

/**
 * @brief Compute a CRC-32 checksum over a byte buffer.
 *
 * @param[in] data Pointer to the input byte buffer.
 * @param[in] len  Number of bytes to process.
 *
 * @return uint32_t Computed CRC-32 value, or 0 if data is NULL or len is 0.
 */
uint32_t drv_crc_compute(const uint8_t *data, size_t len);

#endif /* DRV_CRC_H */
