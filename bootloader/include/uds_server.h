/**
 * @file uds_server.h
 * @brief Lightweight UDS server interface for the STM32L476RG bootloader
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

#ifndef UDS_SERVER_H
#define UDS_SERVER_H

#include "uds_types.h"

typedef struct {
    bool     (*flash_erase)(uint32_t addr, uint32_t size);
    bool     (*flash_write)(uint32_t addr, const uint8_t *data, size_t len);
    uint32_t (*crc32_compute)(const uint8_t *data, size_t len);
    bool     (*commit_image)(uint32_t staging_addr, uint32_t size, uint32_t expected_crc);
    void     (*ecu_reset)(void);
} uds_hal_ops_t;

typedef struct {
    uds_session_type_t active_session;
    bool               memory_erased;
    bool               transfer_active;
    uint32_t           target_addr;
    uint32_t           total_size;
    uint32_t           bytes_received;
    uint8_t            expected_block_seq;
    bool               reset_pending;
    const uds_hal_ops_t *ops;
} uds_server_ctx_t;

void     uds_server_init(uds_server_ctx_t *ctx, const uds_hal_ops_t *ops);
uint16_t uds_server_process_pdu(uds_server_ctx_t *ctx,
                                const uint8_t *req, uint16_t req_len,
                                uint8_t *rsp, uint16_t rsp_max_len);

#endif /* UDS_SERVER_H */
