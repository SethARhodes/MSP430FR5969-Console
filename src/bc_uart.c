#include "bc_uart.h"
#include "driverlib.h"
#include <msp430.h>

static volatile uint8_t s_echo = 1;
static void (*s_rx_cb)(uint8_t) = 0;

void bc_uart_set_rx_callback(void (*cb)(uint8_t)) { s_rx_cb = cb; }
void bc_uart_set_echo(uint8_t enable) { s_echo = enable ? 1 : 0; }

void bc_uart_putc(char c) {
  while (!EUSCI_A_UART_getInterruptStatus(EUSCI_A0_BASE,
                                          EUSCI_A_UART_TRANSMIT_INTERRUPT_FLAG))
    ;
  EUSCI_A_UART_transmitData(EUSCI_A0_BASE, (uint8_t)c);
}
void bc_uart_puts(const char *s) {
  while (*s)
    bc_uart_putc(*s++);
}

void bc_uart_init_9600_smclk_1mhz_secondary(void) {
  GPIO_setAsPeripheralModuleFunctionInputPin(
      GPIO_PORT_P2, GPIO_PIN0 | GPIO_PIN1, GPIO_SECONDARY_MODULE_FUNCTION);

  EUSCI_A_UART_initParam p = {0};
  p.selectClockSource = EUSCI_A_UART_CLOCKSOURCE_SMCLK;
  p.clockPrescalar = 6;
  p.firstModReg = 8;
  p.secondModReg = 0x20;
  p.parity = EUSCI_A_UART_NO_PARITY;
  p.msborLsbFirst = EUSCI_A_UART_LSB_FIRST;
  p.numberofStopBits = EUSCI_A_UART_ONE_STOP_BIT;
  p.uartMode = EUSCI_A_UART_MODE;
  p.overSampling = EUSCI_A_UART_OVERSAMPLING_BAUDRATE_GENERATION;

  if (!EUSCI_A_UART_init(EUSCI_A0_BASE, &p))
    while (1)
      ;
  EUSCI_A_UART_enable(EUSCI_A0_BASE);

  EUSCI_A_UART_clearInterrupt(EUSCI_A0_BASE, EUSCI_A_UART_RECEIVE_INTERRUPT);
  EUSCI_A_UART_enableInterrupt(EUSCI_A0_BASE, EUSCI_A_UART_RECEIVE_INTERRUPT);
}

void __attribute__((interrupt(USCI_A0_VECTOR))) USCI_A0_ISR(void) {
  switch (UCA0IV) {
  case 0x02: { // UCRXIFG
    uint8_t b = EUSCI_A_UART_receiveData(EUSCI_A0_BASE);
    if (s_rx_cb)
      s_rx_cb(b);
    else if (s_echo)
      bc_uart_putc((char)b);
  } break;
  default:
    break;
  }
}
