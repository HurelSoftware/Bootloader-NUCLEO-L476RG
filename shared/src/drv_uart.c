/**
 * @file drv_uart.c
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

#include "drv_uart.h"

#include "stm32l476xx.h"

#define UART_RX_RING_SIZE  512U
#define UART_RX_RING_MASK  (UART_RX_RING_SIZE - 1U)
#define UART_POLL_TIMEOUT  (100000U)

static volatile uint8_t  g_rx_buffer[UART_RX_RING_SIZE];
static volatile uint16_t g_rx_head = 0U; 
static volatile uint16_t g_rx_tail = 0U;
static volatile bool     g_rx_overflow = false;

/**
 * @brief Poll USART2->ISR until the specified status flag is set or timeout expires.
 *
 * @param[in] flag    Bitmask of the USART2 status flag to wait for.
 * @param[in] timeout Maximum number of polling iterations.
 *
 * @return bool true if the flag was set, false on timeout.
 */
static inline bool uart_wait_flag(uint32_t flag, const uint32_t timeout)
{
    uint32_t remaining = timeout;

    while (((USART2->ISR & flag) == 0U) && (remaining > 0U))
    {
        remaining--;
        __NOP();
    }

    return ((USART2->ISR & flag) != 0U);
}

/**
 * @brief Wait until at least one byte is available in the RX ring buffer or timeout expires.
 *
 * @param[in] timeout_cycles Maximum polling iterations (0 = wait indefinitely).
 *
 * @return bool true if a byte is ready to read, false on timeout.
 */
static inline bool uart_wait_rx_byte(const uint32_t timeout_cycles)
{
    uint32_t elapsed = 0U;
    bool timed_out = false;

    while ((g_rx_head == g_rx_tail) && (!timed_out))
    {
        if (timeout_cycles > 0U)
        {
            elapsed++;
            if (elapsed >= timeout_cycles)
            {
                timed_out = true;
            }
        }
    }

    return (!timed_out);
}

/**
 * @brief Initialize GPIOA PA2/PA3 (AF7) and USART2 in 8N1 mode.
 *
 * @param[in] baudrate Target baud rate in bps (must be > 0).
 */
void drv_uart_init(uint32_t baudrate)
{
    if (baudrate > 0U)
    {
        RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN;
        RCC->APB1ENR1 |= RCC_APB1ENR1_USART2EN;
        (void)RCC->APB1ENR1;

        GPIOA->MODER &= ~(GPIO_MODER_MODE2_Msk | GPIO_MODER_MODE3_Msk);
        GPIOA->MODER |= (2U << GPIO_MODER_MODE2_Pos) | (2U << GPIO_MODER_MODE3_Pos);
        GPIOA->AFR[0] &= ~(GPIO_AFRL_AFSEL2_Msk | GPIO_AFRL_AFSEL3_Msk);
        GPIOA->AFR[0] |= (7U << GPIO_AFRL_AFSEL2_Pos) | (7U << GPIO_AFRL_AFSEL3_Pos);

        g_rx_head = 0U;
        g_rx_tail = 0U;
        g_rx_overflow = false;

        USART2->BRR = (SystemCoreClock + (baudrate / 2U)) / baudrate;
        USART2->CR1 = USART_CR1_TE | USART_CR1_RE | USART_CR1_RXNEIE | USART_CR1_UE;

        NVIC_SetPriority(USART2_IRQn, 1U);
        NVIC_ClearPendingIRQ(USART2_IRQn);
        NVIC_EnableIRQ(USART2_IRQn);
    }
}

/**
 * @brief Enable the USART2 peripheral and its RX interrupt.
 */
void drv_uart_enable(void)
{
    USART2->CR1 |= USART_CR1_TE | USART_CR1_RE | USART_CR1_RXNEIE | USART_CR1_UE;
    NVIC_EnableIRQ(USART2_IRQn);
}

/**
 * @brief Wait for ongoing transmission to complete and disable USART2.
 */
void drv_uart_disable(void)
{
    if ((USART2->CR1 & USART_CR1_UE) != 0U)
    {
        (void)uart_wait_flag(USART_ISR_TC, UART_POLL_TIMEOUT);
    }

    NVIC_DisableIRQ(USART2_IRQn);
    NVIC_ClearPendingIRQ(USART2_IRQn);

    USART2->CR1 = 0U;
}

/**
 * @brief Transmit a byte buffer over USART2.
 *
 * @param[in] data Pointer to the transmit buffer.
 * @param[in] len  Number of bytes to transmit.
 */
void drv_uart_write(const uint8_t *data, size_t len)
{
    if ((data != NULL) && (len > 0U))
    {
        for (size_t i = 0U; i < len; i++)
        {
            if (!uart_wait_flag(USART_ISR_TXE, UART_POLL_TIMEOUT))
            {
                return;
            }

            USART2->TDR = data[i];
        }

    }
}

/**
 * @brief Receive a byte buffer from the USART2 RX ring buffer with a cycle-based timeout.
 *
 * @param[out] data           Pointer to the destination receive buffer.
 * @param[in]  len            Number of bytes to receive.
 * @param[in]  timeout_cycles Maximum polling iterations per byte (0 = no timeout).
 *
 * @return bool true if all bytes were received, false on invalid arguments or timeout.
 */
bool drv_uart_read(uint8_t *data, size_t len, uint32_t timeout_cycles)
{
    bool ret = false;

    if ((data != NULL) && (len > 0U))
    {
        ret = true;

        for (size_t i = 0U; (i < len) && ret; i++)
        {
            ret = uart_wait_rx_byte(timeout_cycles);

            if (ret)
            {
                uint16_t tail = g_rx_tail;
                data[i] = g_rx_buffer[tail];
                g_rx_tail = (tail + 1U) & UART_RX_RING_MASK;
            }
        }
    }

    return ret;
}

/**
 * @brief USART2 interrupt handler for RX ring-buffer reception and error clearing.
 */
void USART2_IRQHandler(void)
{
    uint32_t isr = USART2->ISR;

    if ((isr & (USART_ISR_ORE | USART_ISR_FE | USART_ISR_NE)) != 0U)
    {
        USART2->ICR = USART_ICR_ORECF | USART_ICR_FECF | USART_ICR_NCF;
    }

    if ((isr & USART_ISR_RXNE) != 0U)
    {
        uint8_t data = (uint8_t)(USART2->RDR & 0xFFU);
        uint16_t next_head = (g_rx_head + 1U) & UART_RX_RING_MASK;

        if (next_head != g_rx_tail)
        {
            g_rx_buffer[g_rx_head] = data;
            __DMB();
            g_rx_head = next_head;
        }
        else
        {
            /* Ring buffer full: drop incoming byte and latch overflow flag */
            g_rx_overflow = true;
        }
    }
}