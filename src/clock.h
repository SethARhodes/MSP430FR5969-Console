#pragma once
#include <stdint.h>

/* Initializes system clocks for MSP430FR5969 using DriverLib.
 * - MCLK = SMCLK = DCO (1 MHz or 8 MHz)
 * - ACLK = VLO (~10 kHz) by default or LFXT (32.768 kHz) if enabled.
 */

typedef enum {
  CLOCK_ACLK_VLO, // ACLK = VLO (~10 kHz)
  CLOCK_ACLK_LFXT // ACLK = LFXT (32.768 kHz crystal)
} clock_aclk_src_t;

void clock_init_1mhz(clock_aclk_src_t aclk_src);
void clock_init_8mhz(clock_aclk_src_t aclk_src);

/* Optional: start LFXT safely (no timeout). Returns 0 on success. */
int clock_enable_lfxt(unsigned drive);

/* Query current clock speeds via DriverLib getters. */
uint32_t clock_get_mclk(void);
uint32_t clock_get_smclk(void);
uint32_t clock_get_aclk(void);
