#include "bc_uart.h"
#include "clock.h"
#include "console.h"
#include "driverlib.h"
#include "led.h"
#include <msp430.h>

int main(void) {
  WDT_A_hold(WDT_A_BASE);
  PMM_unlockLPM5();

  clock_init_1mhz(CLOCK_ACLK_VLO);
  bc_uart_init_9600_smclk_1mhz_secondary();

  bc_uart_set_echo(0);                      // console handles echo/editing
  console_init("msp430$ ");                 // set a Linux-y prompt
  bc_uart_set_rx_callback(console_rx_char); // feed RX into console

  /* Register LED CLI */
  led_register_cmds();

  __enable_interrupt();

  for (;;) {
    // your app loop; console runs from RX ISR callbacks
    // (optional) sleep or heartbeat here
    __no_operation();
  }
}
