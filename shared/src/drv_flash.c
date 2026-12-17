/**
 * @file drv_flash.c
 * @brief Bare-metal STM32L476RG internal Flash memory driver implementation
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

#include "drv_flash.h"

#include <stdbool.h>
#include <stddef.h>
#include <string.h>

#include "memory_map.h"
#include "stm32l476xx.h"

#define FLASH_KEY1              (0x45670123U)
#define FLASH_KEY2              (0xCDEF89ABU)
#define FLASH_OPTKEY1           (0x08192A3BU)
#define FLASH_OPTKEY2           (0x4C5D6E7FU)

#define FLASH_BANK1_START_ADDR  FLASH_ACTIVE_BANK_START
#define FLASH_BANK1_END_ADDR    FLASH_ACTIVE_BANK_END
#define FLASH_BANK2_START_ADDR  FLASH_INACTIVE_BANK_START
#define FLASH_BANK2_END_ADDR    FLASH_INACTIVE_BANK_END

#define FLASH_SR_ALL_ERRORS     (FLASH_SR_OPERR  | FLASH_SR_PROGERR | FLASH_SR_WRPERR | \
                                 FLASH_SR_PGAERR | FLASH_SR_SIZERR  | FLASH_SR_PGSERR | \
                                 FLASH_SR_MISERR | FLASH_SR_FASTERR | FLASH_SR_RDERR  | \
                                 FLASH_SR_OPTVERR)

#define FLASH_TIMEOUT_PROG_DW   (25000U)    /* ~2 ms at 80 MHz   */
#define FLASH_TIMEOUT_ERASE     (1500000U)  /* ~100 ms at 80 MHz (Page or Mass) */

/**
 * @brief Wait for the Flash busy flag (FLASH_SR_BSY) to clear within a timeout.
 *
 * @param[in] timeout Maximum number of polling iterations.
 *
 * @return bool true if the Flash controller is idle, false on timeout.
 */
static inline bool flash_wait_not_busy(const uint32_t timeout)
{
    uint32_t remaining = timeout;
    
    while (((FLASH->SR & FLASH_SR_BSY) != 0U) && (remaining > 0U))
    {
        remaining--;
        __NOP();
    }

    return ((FLASH->SR & FLASH_SR_BSY) == 0U);
}

/**
 * @brief Unlock the Flash control register (FLASH->CR) for erase and program operations.
 *
 * @return bool true if unlocked successfully, false on busy timeout.
 */
static inline bool flash_unlock(void)
{
    if (!flash_wait_not_busy(FLASH_TIMEOUT_PROG_DW))
    {
        return false;
    }

    if ((FLASH->CR & FLASH_CR_LOCK) != 0U)
    {
        FLASH->KEYR = FLASH_KEY1;
        FLASH->KEYR = FLASH_KEY2;
    }

    return true;
}

/**
 * @brief Lock the Flash control register (FLASH->CR) after Flash access.
 */
static inline void flash_lock(void)
{
    FLASH->CR |= FLASH_CR_LOCK;
}

/**
 * @brief Check whether a byte range lies completely within physical Flash bounds.
 *
 * @param[in] start_addr Start address of the Flash range.
 * @param[in] length     Length of the range in bytes.
 *
 * @return uint8_t 1 if the range is valid, 0 otherwise.
 */
static inline uint8_t is_address_allowed(uint32_t start_addr, uint32_t length)
{
    uint8_t ret = 0U;

    if ((length > 0U) &&
        (start_addr >= FLASH_BANK1_START_ADDR) &&
        (start_addr <= FLASH_BANK2_END_ADDR) &&
        (length <= (FLASH_BANK2_END_ADDR - start_addr + 1U)))
    {
        ret = 1U;
    }

    return ret;
}

/**
 * @brief Flush instruction and data caches after Flash modification when enabled.
 */
static inline void flash_flush_caches(void)
{
    uint32_t acr = FLASH->ACR;

    /* Disable caches before resetting them (RM0351 requirement) */
    FLASH->ACR &= ~(FLASH_ACR_ICEN | FLASH_ACR_DCEN);

    /* Pulse reset bits */
    FLASH->ACR |= (FLASH_ACR_ICRST | FLASH_ACR_DCRST);
    FLASH->ACR &= ~(FLASH_ACR_ICRST | FLASH_ACR_DCRST);

    /* Restore original cache enable state */
    FLASH->ACR |= (acr & (FLASH_ACR_ICEN | FLASH_ACR_DCEN));
}


/**
 * @brief Erase a single 2 KB Flash page in the specified bank.
 *
 * @param[in] bank_bit Bank selection bit (0U for Bank 1, FLASH_CR_BKER for Bank 2).
 * @param[in] page_num Page index within the selected bank (0 to 255).
 *
 * @return flash_if_status_t FLASH_IF_OK on success, FLASH_IF_ERR_ERASE on hardware error.
 */
static flash_if_status_t erase_single_page(uint32_t bank_bit, uint32_t page_num)
{
    if (!flash_wait_not_busy(FLASH_TIMEOUT_ERASE))
    {
        return FLASH_IF_ERR_ERASE;
    }

    FLASH->SR = FLASH_SR_ALL_ERRORS | FLASH_SR_EOP;

    /* Configure PER, BKER (0 = Bank 1, FLASH_CR_BKER = Bank 2), and PNB[7:0] */
    uint32_t cr = FLASH->CR;
    cr &= ~(FLASH_CR_PG | FLASH_CR_MER1 | FLASH_CR_MER2 | FLASH_CR_BKER | FLASH_CR_PNB);
    cr |= FLASH_CR_PER | bank_bit | ((page_num << FLASH_CR_PNB_Pos) & FLASH_CR_PNB);
    FLASH->CR = cr;

    /* Start page erase */
    FLASH->CR |= FLASH_CR_STRT;

    /* Wait for completion */
    bool ready = flash_wait_not_busy(FLASH_TIMEOUT_ERASE);

    /* Clean control bits */
    FLASH->CR &= ~(FLASH_CR_PER | FLASH_CR_BKER | FLASH_CR_PNB);

    if (!ready)
    {
        return FLASH_IF_ERR_ERASE;
    }

    if ((FLASH->SR & FLASH_SR_ALL_ERRORS) != 0U) 
    {
        FLASH->SR = FLASH_SR_ALL_ERRORS;
        return FLASH_IF_ERR_ERASE;
    }

    FLASH->SR = FLASH_SR_EOP;
    return FLASH_IF_OK;
}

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
flash_if_status_t flash_if_erase_range(uint32_t start_addr, uint32_t size_bytes)
{
    if (!is_address_allowed(start_addr, size_bytes) || 
    ((start_addr % FLASH_PAGE_SIZE_BYTES) != 0U)) 
    {
        return FLASH_IF_ERR_ADDR;
    }

    uint32_t num_pages = (size_bytes + FLASH_PAGE_SIZE_BYTES - 1U) / FLASH_PAGE_SIZE_BYTES;
    uint32_t current_addr = start_addr;

    if (!flash_unlock())
    {
        return FLASH_IF_ERR_ERASE;
    }

    bool bank2_active = flash_if_is_bank2_active();

    for (uint32_t i = 0U; i < num_pages; i++) 
    {
        bool addr_in_upper_half = (current_addr > FLASH_BANK1_END_ADDR);
        bool use_physical_bank2 = (addr_in_upper_half != bank2_active);
        uint32_t bank_bit = use_physical_bank2 ? FLASH_CR_BKER : 0U;
        uint32_t page_num = addr_in_upper_half
                          ? ((current_addr - FLASH_BANK2_START_ADDR) / FLASH_PAGE_SIZE_BYTES)
                          : ((current_addr - FLASH_BANK1_START_ADDR) / FLASH_PAGE_SIZE_BYTES);

        if (erase_single_page(bank_bit, page_num) != FLASH_IF_OK) 
        {
            flash_lock();
            return FLASH_IF_ERR_ERASE;
        }

        current_addr += FLASH_PAGE_SIZE_BYTES;
    }

    flash_lock();
    flash_flush_caches();
    return FLASH_IF_OK;
}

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
flash_if_status_t flash_if_write(uint32_t dest_addr, const uint8_t *data, uint32_t length)
{
    if ((data == NULL) || 
        !is_address_allowed(dest_addr, length) || 
        ((dest_addr % 8U) != 0U)) 
    {
        return FLASH_IF_ERR_ADDR;
    }

    if (!flash_unlock())
    {
        return FLASH_IF_ERR_WRITE;
    }

    if (!flash_wait_not_busy(FLASH_TIMEOUT_PROG_DW))
    {
        flash_lock();
        return FLASH_IF_ERR_WRITE;
    }

    FLASH->SR = FLASH_SR_ALL_ERRORS | FLASH_SR_EOP;

    /* Enable standard double-word programming */
    FLASH->CR &= ~(FLASH_CR_PER | FLASH_CR_MER1 | FLASH_CR_MER2 | FLASH_CR_FSTPG);
    FLASH->CR |= FLASH_CR_PG;

    flash_if_status_t status = FLASH_IF_OK;
    uint32_t offset = 0U;

    while ((offset < length) && (status == FLASH_IF_OK))
    {
        uint32_t words[2] = { 0xFFFFFFFFU, 0xFFFFFFFFU };
        uint32_t remaining = length - offset;
        uint32_t chunk_len = (remaining >= 8U) ? 8U : remaining;

        memcpy(words, &data[offset], chunk_len);

        /* Program 64-bit double-word as two consecutive 32-bit word writes */
        *(__IO uint32_t *)(dest_addr + offset)      = words[0];
        *(__IO uint32_t *)(dest_addr + offset + 4U) = words[1];

        if (!flash_wait_not_busy(FLASH_TIMEOUT_PROG_DW))
        {
            status = FLASH_IF_ERR_WRITE;
        }
        else if ((FLASH->SR & FLASH_SR_ALL_ERRORS) != 0U)
        {
            FLASH->SR = FLASH_SR_ALL_ERRORS;
            status = FLASH_IF_ERR_WRITE;
        }
        else
        {
            FLASH->SR = FLASH_SR_EOP;
            offset += 8U;
        }
    }

    /* Disable programming mode and re-lock */
    FLASH->CR &= ~FLASH_CR_PG;

    flash_lock();
    flash_flush_caches();

    if (status != FLASH_IF_OK) 
    {
        return status;
    }

    /* Post-write readback verification after cache flush */
    for (uint32_t i = 0U; i < length; i += 8U) 
    {
        uint32_t expected[2] = { 0xFFFFFFFFU, 0xFFFFFFFFU };
        uint32_t remaining = length - i;
        uint32_t chunk_len = (remaining >= 8U) ? 8U : remaining;
        memcpy(expected, &data[i], chunk_len);

        if ((*(__IO uint32_t *)(dest_addr + i)      != expected[0]) ||
            (*(__IO uint32_t *)(dest_addr + i + 4U) != expected[1])) 
        {
            return FLASH_IF_ERR_VERIFY;
        }
    }

    return FLASH_IF_OK;
}

/**
 * @brief Check whether physical Flash Bank 2 is currently mapped to 0x08000000.
 *
 * @return bool true if physical Bank 2 is active, false if physical Bank 1 is active.
 */
bool flash_if_is_bank2_active(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_SYSCFGEN;
    (void)RCC->APB2ENR;

    return ((SYSCFG->MEMRMP & SYSCFG_MEMRMP_FB_MODE) != 0U);
}

/**
 * @brief Ensure the inactive Flash bank contains an identical copy of the active bootloader.
 *
 * @return flash_if_status_t FLASH_IF_OK if synchronized, or an erase/write/verify error.
 */
flash_if_status_t flash_if_sync_bootloader_to_inactive_bank(void)
{
    const uint8_t *active_bl   = (const uint8_t *)FLASH_BOOTLOADER_START;
    const uint8_t *inactive_bl = (const uint8_t *)FLASH_INACTIVE_BOOTLOADER_START;

    if (memcmp(active_bl, inactive_bl, FLASH_BOOTLOADER_SIZE) == 0)
    {
        return FLASH_IF_OK;
    }

    flash_if_status_t status = flash_if_erase_range(FLASH_INACTIVE_BOOTLOADER_START,
                                                    FLASH_BOOTLOADER_SIZE);
    if (status != FLASH_IF_OK)
    {
        return status;
    }

    return flash_if_write(FLASH_INACTIVE_BOOTLOADER_START,
                          active_bl,
                          FLASH_BOOTLOADER_SIZE);
}

/**
 * @brief Toggle the BFB2 Option Byte to swap active Flash banks and trigger a hardware reset.
 *
 * @return flash_if_status_t Does not return on success; FLASH_IF_ERR_OPT on failure.
 */
flash_if_status_t flash_if_swap_banks(void)
{
    bool bank2_active = flash_if_is_bank2_active();

    if (!flash_unlock())
    {
        return FLASH_IF_ERR_OPT;
    }

    if ((FLASH->CR & FLASH_CR_OPTLOCK) != 0U)
    {
        FLASH->OPTKEYR = FLASH_OPTKEY1;
        FLASH->OPTKEYR = FLASH_OPTKEY2;
    }

    if ((FLASH->CR & FLASH_CR_OPTLOCK) != 0U)
    {
        flash_lock();
        return FLASH_IF_ERR_OPT;
    }

    if (!flash_wait_not_busy(FLASH_TIMEOUT_ERASE))
    {
        FLASH->CR |= FLASH_CR_OPTLOCK;
        flash_lock();
        return FLASH_IF_ERR_OPT;
    }

    FLASH->SR = FLASH_SR_ALL_ERRORS | FLASH_SR_EOP;

    /* Read-modify-write only FLASH_OPTR_BFB2 to preserve RDP, DUALBANK, etc. */
    uint32_t optr = FLASH->OPTR;
    if (bank2_active)
    {
        optr &= ~FLASH_OPTR_BFB2;
    }
    else
    {
        optr |= FLASH_OPTR_BFB2;
    }
    FLASH->OPTR = optr;

    /* Commit Option Bytes to Flash */
    FLASH->CR |= FLASH_CR_OPTSTRT;

    bool ready = flash_wait_not_busy(FLASH_TIMEOUT_ERASE);
    if (!ready || ((FLASH->SR & FLASH_SR_ALL_ERRORS) != 0U))
    {
        FLASH->SR = FLASH_SR_ALL_ERRORS;
        FLASH->CR |= FLASH_CR_OPTLOCK;
        flash_lock();
        return FLASH_IF_ERR_OPT;
    }

    FLASH->SR = FLASH_SR_EOP;

    /* Reload Option Bytes (forces immediate hardware reset) */
    FLASH->CR |= FLASH_CR_OBL_LAUNCH;
    __DSB();

    /* Should not be reached after OBL_LAUNCH */
    FLASH->CR |= FLASH_CR_OPTLOCK;
    flash_lock();
    return FLASH_IF_ERR_OPT;
}