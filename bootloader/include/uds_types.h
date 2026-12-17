/**
 * @file uds_types.h
 * @brief UDS (ISO 14229-1) protocol types, SIDs, and NRC definitions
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

#ifndef UDS_TYPES_H
#define UDS_TYPES_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

/** @brief Positive Response Offset (Request SID + 0x40) */
#define UDS_POSITIVE_RESPONSE_OFFSET       (0x40U)
#define UDS_SUPPRESS_POS_RSP_MASK          (0x80U)
#define UDS_SUBFUNCTION_MASK               (0x7FU)

/** @brief ISO 14229-1 Service Identifiers (Request SIDs) */
typedef enum {
    UDS_SID_DIAGNOSTIC_SESSION_CONTROL = 0x10U,
    UDS_SID_ECU_RESET                  = 0x11U,
    UDS_SID_SECURITY_ACCESS            = 0x27U,
    UDS_SID_ROUTINE_CONTROL            = 0x31U,
    UDS_SID_REQUEST_DOWNLOAD           = 0x34U,
    UDS_SID_TRANSFER_DATA              = 0x36U,
    UDS_SID_REQUEST_TRANSFER_EXIT      = 0x37U,
    UDS_SID_TESTER_PRESENT             = 0x3EU,
    UDS_SID_NEGATIVE_RESPONSE          = 0x7FU
} uds_sid_t;

/** @brief DiagnosticSessionControl (0x10) Sub-Functions */
typedef enum {
    UDS_SESSION_DEFAULT     = 0x01U,
    UDS_SESSION_PROGRAMMING = 0x02U,
    UDS_SESSION_EXTENDED    = 0x03U
} uds_session_type_t;

/** @brief ECUReset (0x11) Sub-Functions */
typedef enum {
    UDS_RESET_HARD = 0x01U,
    UDS_RESET_SOFT = 0x03U
} uds_reset_type_t;

/** @brief RoutineControl (0x31) Sub-Functions */
typedef enum {
    UDS_ROUTINE_START          = 0x01U,
    UDS_ROUTINE_STOP           = 0x02U,
    UDS_ROUTINE_REQUEST_RESULT = 0x03U
} uds_routine_ctrl_type_t;

/** @brief Routine Identifiers (ISO 14229-1 Annex F + OEM/App specific) */
typedef enum {
    UDS_RID_CHECK_MEMORY            = 0x0202U, /* Verify inactive bank CRC-32 */
    UDS_RID_ERASE_MEMORY            = 0xFF00U, /* ISO Reserved: Erase inactive bank metadata & app */
    UDS_RID_CHECK_PROG_DEPENDENCIES = 0xFF01U  /* ISO Reserved: Verify CRC, write metadata & prep BFB2 swap */
} uds_routine_id_t;

/** @brief ISO 14229-1 Negative Response Codes (NRCs) */
typedef enum {
    UDS_NRC_POSITIVE_RESPONSE              = 0x00U, /* Internal sentinel */
    UDS_NRC_SERVICE_NOT_SUPPORTED          = 0x11U,
    UDS_NRC_SUBFUNCTION_NOT_SUPPORTED      = 0x12U,
    UDS_NRC_INCORRECT_MSG_LEN_OR_FORMAT    = 0x13U,
    UDS_NRC_CONDITIONS_NOT_CORRECT         = 0x22U,
    UDS_NRC_REQUEST_SEQUENCE_ERROR         = 0x24U,
    UDS_NRC_REQUEST_OUT_OF_RANGE           = 0x31U,
    UDS_NRC_SECURITY_ACCESS_DENIED         = 0x33U,
    UDS_NRC_INVALID_KEY                    = 0x35U,
    UDS_NRC_EXCEEDED_NUMBER_OF_ATTEMPTS    = 0x36U,
    UDS_NRC_UPLOAD_DOWNLOAD_NOT_ACCEPTED   = 0x70U,
    UDS_NRC_TRANSFER_DATA_SUSPENDED        = 0x71U,
    UDS_NRC_GENERAL_PROGRAMMING_FAILURE    = 0x72U,
    UDS_NRC_WRONG_BLOCK_SEQUENCE_COUNTER   = 0x73U,
    UDS_NRC_SUBFUNC_NOT_SUPPORTED_IN_SESS  = 0x7EU,
    UDS_NRC_SERVICE_NOT_SUPPORTED_IN_SESS  = 0x7FU
} uds_nrc_t;

/** @brief UDS Bootloader State Machine States */
typedef enum {
    UDS_STATE_DEFAULT_SESSION     = 0x01U,
    UDS_STATE_PROGRAMMING_SESSION = 0x02U,
    UDS_STATE_MEMORY_ERASED       = 0x03U,
    UDS_STATE_DOWNLOADING         = 0x04U,
    UDS_STATE_TRANSFER_COMPLETE   = 0x05U,
    UDS_STATE_READY_TO_RESET      = 0x06U
} uds_state_t;

#endif /* UDS_TYPES_H */
