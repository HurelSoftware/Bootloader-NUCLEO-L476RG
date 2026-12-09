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
#define FLASH_TOTAL_SIZE       MEM_U(0x00100000) /* 1024 KB */
#define FLASH_PAGE_SIZE_BYTES  MEM_U(0x00000800) /* 2 KB per page */

#define SRAM1_BASE_ADDR        MEM_U(0x20000000)
#define SRAM1_SIZE_BYTES       MEM_U(0x00018000) /* 96 KB */

#define SRAM2_BASE_ADDR        MEM_U(0x10000000)
#define SRAM2_SIZE_BYTES       MEM_U(0x00008000) /* 32 KB */

/* --------------------------------------------------------------------------
 * Flash Partitioning (Bootloader + Application)
 * -------------------------------------------------------------------------- */
#define FLASH_BOOTLOADER_START FLASH_BASE_ADDR
#define FLASH_BOOTLOADER_SIZE  MEM_U(0x00008000) /* 32 KB (16 pages) */
#define FLASH_BOOTLOADER_END   (FLASH_BOOTLOADER_START + FLASH_BOOTLOADER_SIZE - MEM_U(1))

#define FLASH_APP_START        (FLASH_BOOTLOADER_START + FLASH_BOOTLOADER_SIZE)
#define FLASH_APP_SIZE         (FLASH_TOTAL_SIZE - FLASH_BOOTLOADER_SIZE) /* 992 KB */
#define FLASH_APP_END          (FLASH_APP_START + FLASH_APP_SIZE - MEM_U(1))

#define FLASH_APP_VTOR_OFFSET  (FLASH_APP_START - FLASH_BASE_ADDR)

/* --------------------------------------------------------------------------
 * Compile-Time Contract Verification (C only)
 * -------------------------------------------------------------------------- */
#if !defined(__LINKER__) && !defined(__ASSEMBLER__)

_Static_assert((FLASH_BOOTLOADER_SIZE % FLASH_PAGE_SIZE_BYTES) == 0U,
               "Bootloader flash size must be a multiple of 2 KB flash page");
_Static_assert((FLASH_APP_SIZE % FLASH_PAGE_SIZE_BYTES) == 0U,
               "Application flash size must be a multiple of 2 KB flash page");
_Static_assert((FLASH_BOOTLOADER_SIZE + FLASH_APP_SIZE) == FLASH_TOTAL_SIZE,
               "Flash partitions must sum to total STM32L476RG flash size");
_Static_assert(FLASH_APP_START == (FLASH_BOOTLOADER_END + 1U),
               "Application flash must immediately follow bootloader flash");
_Static_assert((FLASH_APP_VTOR_OFFSET % 0x200U) == 0U,
               "Application VTOR offset must be at least 512-byte aligned");

#endif /* !__LINKER__ && !__ASSEMBLER__ */

#endif /* MEMORY_MAP_H */
