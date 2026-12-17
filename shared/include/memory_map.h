/**
 * @file memory_map.h
 * @brief Single source of truth for STM32L476RG Flash and SRAM memory layout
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

#ifndef MEMORY_MAP_H
#define MEMORY_MAP_H

#ifdef __LINKER__
#define MEM_U(x) (x)
#else
#define MEM_U_CONCAT(x) x##U
#define MEM_U(x)        MEM_U_CONCAT(x)
#endif

/* --------------------------------------------------------------------------
 * STM32L476RG Physical Memory Geometry
 * -------------------------------------------------------------------------- */
#define FLASH_BASE_ADDR        MEM_U(0x08000000)
#define FLASH_TOTAL_SIZE       MEM_U(0x00100000) /* 1024 KB (2 x 512 KB banks) */
#define FLASH_BANK_SIZE        MEM_U(0x00080000) /* 512 KB per bank */
#define FLASH_PAGE_SIZE_BYTES  MEM_U(0x00000800) /* 2 KB per page */

#define FLASH_ACTIVE_BANK_START   FLASH_BASE_ADDR
#define FLASH_ACTIVE_BANK_END     (FLASH_ACTIVE_BANK_START + FLASH_BANK_SIZE - MEM_U(1))
#define FLASH_INACTIVE_BANK_START (FLASH_BASE_ADDR + FLASH_BANK_SIZE)
#define FLASH_INACTIVE_BANK_END   (FLASH_INACTIVE_BANK_START + FLASH_BANK_SIZE - MEM_U(1))

#define SRAM1_BASE_ADDR        MEM_U(0x20000000)
#define SRAM1_SIZE_BYTES       MEM_U(0x00018000) /* 96 KB */

#define SRAM2_BASE_ADDR        MEM_U(0x10000000)
#define SRAM2_SIZE_BYTES       MEM_U(0x00008000) /* 32 KB */

/* --------------------------------------------------------------------------
 * Symmetrical Dual-Bank Flash Partitioning (BFB2 Hardware Ping-Pong)
 *
 * Each 512 KB bank has the exact same layout:
 *   [ Bootloader (32 KB) | Metadata (2 KB) | Application (478 KB) ]
 *
 * Active bank is always mapped at 0x08000000; inactive bank at 0x08080000.
 * -------------------------------------------------------------------------- */
#define FLASH_BOOTLOADER_START FLASH_ACTIVE_BANK_START
#define FLASH_BOOTLOADER_SIZE  MEM_U(0x00008000) /* 32 KB (16 pages) */
#define FLASH_BOOTLOADER_END   (FLASH_BOOTLOADER_START + FLASH_BOOTLOADER_SIZE - MEM_U(1))

#define FLASH_META_START       (FLASH_BOOTLOADER_START + FLASH_BOOTLOADER_SIZE)
#define FLASH_META_SIZE        FLASH_PAGE_SIZE_BYTES /* 2 KB (1 page) */
#define FLASH_META_END         (FLASH_META_START + FLASH_META_SIZE - MEM_U(1))

#define FLASH_APP_START        (FLASH_META_START + FLASH_META_SIZE)
#define FLASH_APP_SIZE         (FLASH_BANK_SIZE - FLASH_BOOTLOADER_SIZE - FLASH_META_SIZE) /* 478 KB (239 pages) */
#define FLASH_APP_END          (FLASH_APP_START + FLASH_APP_SIZE - MEM_U(1))

#define FLASH_APP_VTOR_OFFSET  (FLASH_APP_START - FLASH_BASE_ADDR)

/* Inactive bank mirror addresses (staging target during UDS updates) */
#define FLASH_INACTIVE_BOOTLOADER_START FLASH_INACTIVE_BANK_START
#define FLASH_INACTIVE_BOOTLOADER_END   (FLASH_INACTIVE_BOOTLOADER_START + FLASH_BOOTLOADER_SIZE - MEM_U(1))

#define FLASH_INACTIVE_META_START       (FLASH_INACTIVE_BOOTLOADER_START + FLASH_BOOTLOADER_SIZE)
#define FLASH_INACTIVE_META_END         (FLASH_INACTIVE_META_START + FLASH_META_SIZE - MEM_U(1))

#define FLASH_INACTIVE_APP_START        (FLASH_INACTIVE_META_START + FLASH_META_SIZE)
#define FLASH_INACTIVE_APP_END          (FLASH_INACTIVE_APP_START + FLASH_APP_SIZE - MEM_U(1))

/* --------------------------------------------------------------------------
 * Compile-Time Contract Verification (C only)
 * -------------------------------------------------------------------------- */
#if !defined(__LINKER__) && !defined(__ASSEMBLER__)

_Static_assert((2U * FLASH_BANK_SIZE) == FLASH_TOTAL_SIZE,
               "Two equal banks must sum to total STM32L476RG flash size");
_Static_assert((FLASH_BOOTLOADER_SIZE % FLASH_PAGE_SIZE_BYTES) == 0U,
               "Bootloader flash size must be a multiple of 2 KB flash page");
_Static_assert((FLASH_META_SIZE % FLASH_PAGE_SIZE_BYTES) == 0U,
               "Metadata flash size must be a multiple of 2 KB flash page");
_Static_assert((FLASH_APP_SIZE % FLASH_PAGE_SIZE_BYTES) == 0U,
               "Application flash size must be a multiple of 2 KB flash page");
_Static_assert((FLASH_BOOTLOADER_SIZE + FLASH_META_SIZE + FLASH_APP_SIZE) == FLASH_BANK_SIZE,
               "Per-bank flash partitions must sum to 512 KB bank size");
_Static_assert(FLASH_META_START == (FLASH_BOOTLOADER_END + 1U),
               "Metadata page must immediately follow bootloader flash");
_Static_assert(FLASH_APP_START == (FLASH_META_END + 1U),
               "Application flash must immediately follow metadata page");
_Static_assert(FLASH_APP_END == FLASH_ACTIVE_BANK_END,
               "Application flash must end at active bank boundary");
_Static_assert(FLASH_INACTIVE_APP_END == FLASH_INACTIVE_BANK_END,
               "Inactive application flash must end at inactive bank boundary");
_Static_assert((FLASH_APP_VTOR_OFFSET % 0x200U) == 0U,
               "Application VTOR offset must be at least 512-byte aligned");

#endif /* !__LINKER__ && !__ASSEMBLER__ */

#endif /* MEMORY_MAP_H */
