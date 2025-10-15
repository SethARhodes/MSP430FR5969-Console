#pragma once
#include <stdint.h>

/* Minimal UART console:
 * - line editing (backspace, ^U kill line)
 * - history (Up/Down arrows, or ^P/^N)
 * - prompt + help system
 *
 * Usage:
 *   console_init();
 *   bc_uart_set_echo(0);                          // console handles echoing
 *   bc_uart_set_rx_callback(console_rx_char);     // feed chars to console
 */

void console_init(const char *prompt);

/* Feed a received character (call from your UART RX callback / ISR context). */
void console_rx_char(uint8_t c);

/* Optional: change the prompt at runtime */
void console_set_prompt(const char *prompt);

/* --- Command extension API (optional) ---
 * Register additional commands at runtime.
 * Returns 0 on success, -1 if command table full.
 */
typedef int (*console_cmd_fn)(int argc, char **argv);
int console_register(const char *name, const char *help, console_cmd_fn fn);
