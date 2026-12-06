#pragma once
#include <stdbool.h>
#include <stdint.h>

void uart_init(void);                 /* USART1 on PA9 (TX) / PA10 (RX), 115200 8N1 */
void uart_putc(char c);
void uart_puts(const char *s);
void uart_put_uint(uint32_t v);
void uart_put_hex(uint32_t v);
bool uart_getc(char *c);              /* non-blocking; data arrives via RX interrupt */
uint32_t uart_rx_dropped(void);
