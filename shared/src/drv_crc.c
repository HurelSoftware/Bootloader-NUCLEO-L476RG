/**
 * @file drv_crc.c
 * @brief Bare-metal STM32L476RG hardware CRC-32 driver implementation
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

#include "drv_crc.h"

#include "stm32l476xx.h"

/**
 * @brief Initialize the hardware CRC peripheral clock and default polynomial.
 */
void drv_crc_init(void)
{
    /* Enable CRC peripheral clock on AHB1 (Bit 12) */
    RCC->AHB1ENR |= RCC_AHB1ENR_CRCEN;
    (void)RCC->AHB1ENR;

    /* Ensure no CRC calculation is ongoing */
    (void)CRC->DR; 

    
    /* Configure standard CRC-32 (IEEE 802.3 / zlib):
     * - 32-bit polynomial: 0x04C11DB7
     * - Initial seed:      0xFFFFFFFF
     * - Input reversal:    By byte (REV_IN = 01)
     * - Output reversal:   Bit-level (REV_OUT = 1)
     */
    CRC->POL  = 0x04C11DB7U;
    CRC->INIT = 0xFFFFFFFFU;
    CRC->CR   = CRC_CR_REV_OUT | (1U << CRC_CR_REV_IN_Pos);

    drv_crc_reset();
}

/**
 * @brief Reset the hardware CRC calculation unit to its initial value.
 */
void drv_crc_reset(void)
{
    /* Reloads CRC_DR with CRC_INIT (auto-cleared by hardware) */
    CRC->CR |= CRC_CR_RESET;
}

/**
 * @brief Compute a CRC-32 checksum over a byte buffer.
 *
 * @param[in] data Pointer to the input byte buffer.
 * @param[in] len  Number of bytes to process.
 *
 * @return uint32_t Computed CRC-32 value, or 0 if data is NULL or len is 0.
 */
uint32_t drv_crc_compute(const uint8_t *data, size_t len)
{
    if ((data == NULL) || (len == 0U))
    {
        return 0U;
    }

    drv_crc_reset();

    size_t i = 0U;

    /* Fast path: 32-bit word writes when buffer is 4-byte aligned.
     * __REV() converts little-endian memory order so byte[0] enters MSB-first.
     */
    if ((((uintptr_t)data & 0x3U) == 0U) && (len >= 4U))
    {
        const uint32_t *words = (const uint32_t *)data;
        size_t word_count = len / 4U;

        for (size_t w = 0U; w < word_count; w++)
        {
            CRC->DR = __REV(words[w]);
        }
        i = word_count * 4U;
    }

    /* Tail bytes: 8-bit right-aligned access to CRC_DR */
    while (i < len)
    {
        *(__IO uint8_t *)&CRC->DR = data[i];
        i++;
    }

    /* Final XOR required by standard CRC-32 */
    return (CRC->DR ^ 0xFFFFFFFFU);
}
