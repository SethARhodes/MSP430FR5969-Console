#include "clock.h"
#include "driverlib.h"
#include <msp430.h>
#include <stdbool.h>

static void set_aclk(clock_aclk_src_t src) {
  if (src == CLOCK_ACLK_LFXT)
    CS_initClockSignal(CS_ACLK, CS_LFXTCLK_SELECT, CS_CLOCK_DIVIDER_1);
  else
    CS_initClockSignal(CS_ACLK, CS_VLOCLK_SELECT, CS_CLOCK_DIVIDER_1);
}

void clock_init_1mhz(clock_aclk_src_t aclk_src) {
  CS_setDCOFreq(CS_DCORSEL_0, CS_DCOFSEL_0);
  CS_initClockSignal(CS_MCLK, CS_DCOCLK_SELECT, CS_CLOCK_DIVIDER_1);
  CS_initClockSignal(CS_SMCLK, CS_DCOCLK_SELECT, CS_CLOCK_DIVIDER_1);
  set_aclk(aclk_src);
}

void clock_init_8mhz(clock_aclk_src_t aclk_src) {
  CS_setDCOFreq(CS_DCORSEL_0, CS_DCOFSEL_3);
  CS_initClockSignal(CS_MCLK, CS_DCOCLK_SELECT, CS_CLOCK_DIVIDER_1);
  CS_initClockSignal(CS_SMCLK, CS_DCOCLK_SELECT, CS_CLOCK_DIVIDER_1);
  set_aclk(aclk_src);
}

int clock_enable_lfxt(unsigned drive) {
  // Route PJ.4/PJ.5 to LFXT and start it
  GPIO_setAsPeripheralModuleFunctionInputPin(
      GPIO_PORT_PJ, GPIO_PIN4 | GPIO_PIN5, GPIO_PRIMARY_MODULE_FUNCTION);

  CS_setExternalClockSource(32768, 0); // 32.768 kHz crystal

  if (drive > 3)
    drive = 3;
  CS_turnOnLFXT((uint16_t)drive);

  // Clear oscillator fault flags with DriverLib helper.
  // Returns true on success, false on timeout.
  return CS_clearAllOscFlagsWithTimeout(1000) ? 0 : 1; // 0 = OK, 1 = fault
}

uint32_t clock_get_mclk(void) { return CS_getMCLK(); }
uint32_t clock_get_smclk(void) { return CS_getSMCLK(); }
uint32_t clock_get_aclk(void) { return CS_getACLK(); }
