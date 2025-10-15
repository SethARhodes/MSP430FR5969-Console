#include "led.h"
#include "bc_uart.h"
#include "console.h"
#include "driverlib.h"
#include <msp430.h>
#include <stdbool.h>
#include <string.h>

/* Board mapping */
#define LED_RED_PORT GPIO_PORT_P4
#define LED_RED_PIN GPIO_PIN6
#define LED_GREEN_PORT GPIO_PORT_P1
#define LED_GREEN_PIN GPIO_PIN0

static inline void print(const char *s) { bc_uart_puts(s); }
static inline void crlf(void) { bc_uart_puts("\r\n"); }

/* ----------------- Public LED API ----------------- */
void led_init(void) {
  GPIO_setAsOutputPin(LED_RED_PORT, LED_RED_PIN);
  GPIO_setAsOutputPin(LED_GREEN_PORT, LED_GREEN_PIN);
  /* default off */
  GPIO_setOutputLowOnPin(LED_RED_PORT, LED_RED_PIN);
  GPIO_setOutputLowOnPin(LED_GREEN_PORT, LED_GREEN_PIN);
}

void led_set(led_t which, bool on) {
  uint8_t port = (which == LED_RED) ? LED_RED_PORT : LED_GREEN_PORT;
  uint16_t pin = (which == LED_RED) ? LED_RED_PIN : LED_GREEN_PIN;
  if (on)
    GPIO_setOutputHighOnPin(port, pin);
  else
    GPIO_setOutputLowOnPin(port, pin);
}

void led_toggle(led_t which) {
  uint8_t port = (which == LED_RED) ? LED_RED_PORT : LED_GREEN_PORT;
  uint16_t pin = (which == LED_RED) ? LED_RED_PIN : LED_GREEN_PIN;
  GPIO_toggleOutputOnPin(port, pin);
}

static volatile uint8_t *outreg_for_port(uint8_t port) {
  switch (port) {
  case GPIO_PORT_P1:
    return &P1OUT;
  case GPIO_PORT_P2:
    return &P2OUT;
  case GPIO_PORT_P3:
    return &P3OUT;
  case GPIO_PORT_P4:
    return &P4OUT;
#ifdef PJOUT
  case GPIO_PORT_PJ:
    return &PJOUT;
#endif
  default:
    return 0;
  }
}

bool led_get(led_t which) {
  uint8_t port = (which == LED_RED) ? LED_RED_PORT : LED_GREEN_PORT;
  uint16_t pin = (which == LED_RED) ? LED_RED_PIN : LED_GREEN_PIN;
  volatile uint8_t *outreg = outreg_for_port(port);
  if (!outreg)
    return false;
  return (*outreg & pin) ? true : false;
}

void led_all(bool on) {
  led_set(LED_RED, on);
  led_set(LED_GREEN, on);
}

void led_status(void) {
  print("LEDs: red=");
  print(led_get(LED_RED) ? "on" : "off");
  print("  green=");
  print(led_get(LED_GREEN) ? "on" : "off");
  crlf();
}

/* ---------------- Console command ----------------- */

static int cmd_led(int argc, char **argv) {
  if (argc < 2) {
    print("usage:\r\n");
    print("  led red on|off|toggle\r\n");
    print("  led green on|off|toggle\r\n");
    print("  led all on|off\r\n");
    print("  led status\r\n");
    return 0;
  }

  /* normalize simple strings */
  const char *tgt = argv[1];

  if (!strcmp(tgt, "status")) {
    led_status();
    return 0;
  }

  /* parse target: red/green/all */
  int which = -1; // 0 = red, 1 = green, 2 = all
  if (!strcmp(tgt, "red"))
    which = 0;
  else if (!strcmp(tgt, "green"))
    which = 1;
  else if (!strcmp(tgt, "all"))
    which = 2;

  if (which < 0) {
    print("unknown target: ");
    print(tgt);
    crlf();
    return 0;
  }

  if (argc < 3) {
    print("missing action (on|off|toggle)\r\n");
    return 0;
  }

  const char *act = argv[2];
  if (!strcmp(act, "on")) {
    if (which == 2)
      led_all(true);
    else
      led_set((which == 0) ? LED_RED : LED_GREEN, true);
  } else if (!strcmp(act, "off")) {
    if (which == 2)
      led_all(false);
    else
      led_set((which == 0) ? LED_RED : LED_GREEN, false);
  } else if (!strcmp(act, "toggle")) {
    if (which == 2) {
      led_toggle(LED_RED);
      led_toggle(LED_GREEN);
    } else
      led_toggle((which == 0) ? LED_RED : LED_GREEN);
  } else {
    print("unknown action: ");
    print(act);
    crlf();
  }

  return 0;
}

void led_register_cmds(void) {
  /* Ensure pins are configured before first use */
  led_init();
  console_register("led", "LED control: red/green/all on|off|toggle; status",
                   cmd_led);
}
