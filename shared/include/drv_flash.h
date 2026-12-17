/**
 * @file drv_flash.h
 * @brief Bare-metal STM32L476RG internal Flash memory driver interface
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

#ifndef DRV_FLASH_H
#define DRV_FLASH_H

#include <stdbool.h>
#include <stdint.h>

/**
 * @brief Status codes returned by internal Flash interface operations.
 */
typedef enum
{
    FLASH_IF_OK = 0,          /**< Operation completed successfully */
    FLASH_IF_ERR_ADDR = 1,    /**< Invalid, unaligned, or out-of-bounds address/length */
    FLASH_IF_ERR_ERASE = 2,   /**< Hardware error during Flash page erase */
    FLASH_IF_ERR_WRITE = 3,   /**< Hardware error during Flash double-word program */
    FLASH_IF_ERR_VERIFY = 4,  /**< Post-write readback verification mismatch */
    FLASH_IF_ERR_OPT = 5      /**< Hardware error during Option Byte programming */
} flash_if_status_t;

/**
 * @brief Erase all 2 KB Flash pages covering the specified address range.
 *
 * @param[in] start_addr Start address of the range to erase (must be 2 KB page-aligned).
 * @param[in] size_bytes Number of bytes to cover (must be > 0 and within Flash bounds).
 *
 * @return flash_if_status_t Operation status code.
 * @retval FLASH_IF_OK        All covered pages were erased successfully.
 * @retval FLASH_IF_ERR_ADDR  @p start_addr or @p size_bytes is invalid or unaligned.
 * @retval FLASH_IF_ERR_ERASE Hardware error occurred while erasing a Flash page.
 */
flash_if_status_t flash_if_erase_range(uint32_t start_addr, uint32_t size_bytes);

/**
 * @brief Program a byte buffer into Flash memory and verify the written contents.
 *
 * @note If @p length is not a multiple of 8 bytes, the final 64-bit double-word is
 *       padded with 0xFF (erased Flash state). Because STM32L4 Flash computes ECC per
 *       double-word, a partially padded double-word cannot be programmed again without
 *       erasing the page first.
 *
 * @param[in] dest_addr Destination Flash start address (must be 8-byte aligned).
 * @param[in] data      Pointer to the source byte buffer.
 * @param[in] length    Number of bytes to program (must be > 0 and within Flash bounds).
 *
 * @return flash_if_status_t Operation status code.
 * @retval FLASH_IF_OK         Buffer was programmed and verified successfully.
 * @retval FLASH_IF_ERR_ADDR   @p data is NULL, or @p dest_addr / @p length is invalid or unaligned.
 * @retval FLASH_IF_ERR_WRITE  Hardware error occurred during double-word programming.
 * @retval FLASH_IF_ERR_VERIFY Post-write readback verification failed.
 */
flash_if_status_t flash_if_write(uint32_t dest_addr, const uint8_t *data, uint32_t length);

/**
 * @brief Check whether physical Flash Bank 2 is currently mapped to 0x08000000.
 *
 * Reads @c SYSCFG->MEMRMP (FB_MODE) rather than @c FLASH->OPTR (BFB2) so the
 * result reflects the actual active bank even if the ST ROM bootloader fell
 * back to Bank 1.
 *
 * @return bool true if physical Bank 2 is active at 0x08000000, false if Bank 1 is active.
 */
bool flash_if_is_bank2_active(void);

/**
 * @brief Ensure the inactive Flash bank contains an identical copy of the active bootloader.
 *
 * Compares @c FLASH_BOOTLOADER_START against @c FLASH_INACTIVE_BOOTLOADER_START.
 * If they differ, erases and clones the active bootloader region into the
 * inactive bank with post-write readback verification.
 *
 * @return flash_if_status_t FLASH_IF_OK if synchronized, or an erase/write/verify error.
 */
flash_if_status_t flash_if_sync_bootloader_to_inactive_bank(void);

/**
 * @brief Toggle the BFB2 Option Byte to swap active Flash banks and trigger a hardware reset.
 *
 * Read-modify-writes only @c FLASH_OPTR_BFB2 (to the opposite of @c FB_MODE),
 * preserving @c RDP, @c DUALBANK, and all other option bits, then sets
 * @c FLASH_CR_OBL_LAUNCH to reload option bytes and reset the MCU.
 *
 * @return flash_if_status_t Does not return on success (MCU resets); returns
 *         FLASH_IF_ERR_OPT if Option Byte unlock or programming fails.
 */
flash_if_status_t flash_if_swap_banks(void);

#endif /* DRV_FLASH_H */
