#pragma once
#include <stdint.h>

/* Backchannel UART (eUSCI_A0 on P2.0 TX / P2.1 RX, secondary function).
 * Assumes SMCLK already configured (e.g. 1 MHz).
 */

void bc_uart_init_9600_smclk_1mhz_secondary(void);

void bc_uart_putc(char c);
void bc_uart_puts(const char *s);

void bc_uart_set_rx_callback(void (*cb)(uint8_t byte));
void bc_uart_set_echo(uint8_t enable);
