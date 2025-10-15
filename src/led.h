#pragma once
#include <stdbool.h>
#include <stdint.h>

/* MSP-EXP430FR5969 LaunchPad LEDs:
 *  - RED   = P1.0
 *  - GREEN = P4.6
 */

typedef enum { LED_RED = 0, LED_GREEN = 1 } led_t;

void led_init(void);
void led_set(led_t which, bool on);
void led_toggle(led_t which);
bool led_get(led_t which); // returns true if ON
void led_all(bool on);
void led_status(void);

/* Registers the console command: "led ..." */
void led_register_cmds(void);
