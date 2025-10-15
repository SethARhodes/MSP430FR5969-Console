#include <msp430.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "bc_uart.h"
#include "clock.h"
#include "console.h"
#include "driverlib.h"

/* ---------------- Configuration ---------------- */
#ifndef CONSOLE_LINE_MAX
#define CONSOLE_LINE_MAX 64
#endif

#ifndef CONSOLE_HIST_MAX
#define CONSOLE_HIST_MAX 8
#endif

#ifndef CONSOLE_CMD_MAX
#define CONSOLE_CMD_MAX 16 // built-ins + user-registered
#endif

/* -------------- Local state / helpers ----------- */
typedef struct {
  const char *name;
  const char *help;
  console_cmd_fn fn;
} cmd_t;

static cmd_t s_cmds[CONSOLE_CMD_MAX];
static unsigned s_cmds_used = 0;

static char s_prompt[24] = "> ";
static char s_line[CONSOLE_LINE_MAX];
static uint8_t s_len = 0;    // current line length
static uint8_t s_cursor = 0; // cursor position within s_line

/* History ring */
static char s_hist[CONSOLE_HIST_MAX][CONSOLE_LINE_MAX];
static uint8_t s_hist_count = 0; // number stored (<= MAX)
static int8_t s_hist_head = -1;  // last committed line index in ring
static int8_t s_hist_view = -1;  // which entry we’re viewing (-1 = editing new)

/* ESC sequence parser */
typedef enum { ESC_NONE, ESC_SEEN, ESC_BRACKET } esc_state_t;
static esc_state_t s_esc = ESC_NONE;

/* UART print helpers (no stdio) */
static void puts_raw(const char *s) { bc_uart_puts(s); }
static void putc_raw(char c) { bc_uart_putc(c); }
static void crlf(void) { bc_uart_puts("\r\n"); }

static void print_prompt(void) { bc_uart_puts(s_prompt); }

static void print_u32(uint32_t v) {
  char buf[11];
  int i = 0;
  if (v == 0) {
    putc_raw('0');
    return;
  }
  while (v && i < 10) {
    buf[i++] = '0' + (v % 10);
    v /= 10;
  }
  while (i--)
    putc_raw(buf[i]);
}

/* Clear line on terminal and reprint prompt + buffer */
static void redraw_line(void) {
  puts_raw("\x1b[2K\r"); // clear entire line & return carriage
  print_prompt();
  for (uint8_t i = 0; i < s_len; i++)
    putc_raw(s_line[i]);
  /* Place cursor to s_cursor */
  if (s_len > s_cursor) {
    char seq[8]; // move left N
    uint8_t n = s_len - s_cursor;
    // ESC [ n D
    seq[0] = 0x1b;
    seq[1] = '[';
    // write n as decimal
    char d[3];
    uint8_t k = 0;
    if (n >= 100) {
      d[k++] = '0' + (n / 100) % 10;
    }
    if (n >= 10 || k) {
      d[k++] = '0' + (n / 10) % 10;
    }
    d[k++] = '0' + (n % 10);
    for (uint8_t i = 0; i < k; i++)
      putc_raw(d[i]);
    putc_raw('D');
  }
}

/* Commit current line to history (if not empty / not duplicate of last) */
static void hist_commit(const char *line) {
  if (!line || !line[0])
    return;
  if (s_hist_count > 0 && strcmp(line, s_hist[s_hist_head]) == 0)
    return;

  s_hist_head = (s_hist_head + 1) % CONSOLE_HIST_MAX;
  strncpy(s_hist[s_hist_head], line, CONSOLE_LINE_MAX - 1);
  s_hist[s_hist_head][CONSOLE_LINE_MAX - 1] = 0;
  if (s_hist_count < CONSOLE_HIST_MAX)
    s_hist_count++;
}

/* Load a history entry into the edit buffer and redraw */
static void hist_load(int8_t idx) {
  if (idx < 0 || s_hist_count == 0)
    return;
  /* idx is absolute ring index (0..MAX-1) */
  strncpy(s_line, s_hist[idx], CONSOLE_LINE_MAX - 1);
  s_line[CONSOLE_LINE_MAX - 1] = 0;
  s_len = s_cursor = (uint8_t)strlen(s_line);
  redraw_line();
}

/* Convert argc/argv style from s_line (in-place parsing) */
static int make_argv(char *line, char **argv, int max) {
  int argc = 0;
  bool in_tok = false;
  for (char *p = line; *p && argc < max; p++) {
    if (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') {
      *p = 0;
      in_tok = false;
    } else if (!in_tok) {
      argv[argc++] = p;
      in_tok = true;
    }
  }
  return argc;
}

/* ---------------- Built-in commands ---------------- */
static int cmd_help(int argc, char **argv) {
  (void)argc;
  (void)argv;
  puts_raw("Commands:\r\n");
  for (unsigned i = 0; i < s_cmds_used; i++) {
    puts_raw("  ");
    puts_raw(s_cmds[i].name);
    if (s_cmds[i].help) {
      puts_raw(" - ");
      puts_raw(s_cmds[i].help);
    }
    crlf();
  }
  return 0;
}

static int cmd_clear(int argc, char **argv) {
  (void)argc;
  (void)argv;
  puts_raw("\x1b[2J\x1b[H"); // clear screen, home
  return 0;
}

static int cmd_echo(int argc, char **argv) {
  for (int i = 1; i < argc; i++) {
    if (i > 1)
      putc_raw(' ');
    puts_raw(argv[i]);
  }
  crlf();
  return 0;
}

static int cmd_version(int argc, char **argv) {
  (void)argc;
  (void)argv;

#ifdef VERSION_STRING
  puts_raw("Firmware version: ");
  puts_raw(VERSION_STRING);
  puts_raw("\r\n");
#else
  puts_raw("Firmware version: (not defined)\r\n");
#endif
  return 0;
}

static int cmd_clocks(int argc, char **argv) {
  (void)argc;
  (void)argv;
  puts_raw("MCLK=");
  print_u32(clock_get_mclk());
  puts_raw(" Hz  ");
  puts_raw("SMCLK=");
  print_u32(clock_get_smclk());
  puts_raw(" Hz  ");
  puts_raw("ACLK=");
  print_u32(clock_get_aclk());
  puts_raw(" Hz\r\n");
  return 0;
}

static int cmd_history(int argc, char **argv) {
  (void)argc;
  (void)argv;
  if (s_hist_count == 0) {
    puts_raw("(empty)\r\n");
    return 0;
  }
  puts_raw("History:\r\n");
  /* Oldest first */
  int first = (s_hist_count == CONSOLE_HIST_MAX)
                  ? (s_hist_head + 1) % CONSOLE_HIST_MAX
                  : 0;
  for (int i = 0; i < s_hist_count; i++) {
    int idx = (first + i) % CONSOLE_HIST_MAX;
    putc_raw(' ');
    print_u32(i + 1);
    puts_raw(": ");
    puts_raw(s_hist[idx]);
    crlf();
  }
  return 0;
}

/* -------------- Command table management ----------- */
static int add_builtin(const char *name, const char *help, console_cmd_fn fn) {
  if (s_cmds_used >= CONSOLE_CMD_MAX)
    return -1;
  s_cmds[s_cmds_used++] = (cmd_t){name, help, fn};
  return 0;
}

int console_register(const char *name, const char *help, console_cmd_fn fn) {
  return add_builtin(name, help, fn);
}

/* --------------- Execute a command line ------------ */
static void exec_line(char *line) {
  /* history */
  hist_commit(line);
  s_hist_view = -1;

  /* tokenize */
  char *argv[8];
  int argc = make_argv(line, argv, 8);
  if (argc == 0)
    return;

  /* find command */
  for (unsigned i = 0; i < s_cmds_used; i++) {
    if (strcmp(argv[0], s_cmds[i].name) == 0) {
      s_cmds[i].fn(argc, argv);
      return;
    }
  }
  puts_raw("Unknown command: ");
  puts_raw(argv[0]);
  crlf();
}

/* ---------------- Public API ---------------------- */
void console_init(const char *prompt) {
  if (prompt && prompt[0]) {
    size_t n = strlen(prompt);
    if (n >= sizeof(s_prompt))
      n = sizeof(s_prompt) - 1;
    memcpy(s_prompt, prompt, n);
    s_prompt[n] = 0;
  }
  s_len = s_cursor = 0;
  s_hist_count = 0;
  s_hist_head = -1;
  s_hist_view = -1;
  s_esc = ESC_NONE;

  /* built-ins */
  add_builtin("help", "List commands", cmd_help);
  add_builtin("clear", "Clear screen", cmd_clear);
  add_builtin("cls", "Alias for clear", cmd_clear);
  add_builtin("echo", "Echo args", cmd_echo);
  add_builtin("version", "Firmware version string", cmd_version);
  add_builtin("clocks", "Show MCLK/SMCLK/ACLK Hz", cmd_clocks);
  add_builtin("history", "Show command history", cmd_history);

  print_prompt();
}

void console_set_prompt(const char *prompt) {
  if (!prompt)
    return;
  size_t n = strlen(prompt);
  if (n >= sizeof(s_prompt))
    n = sizeof(s_prompt) - 1;
  memcpy(s_prompt, prompt, n);
  s_prompt[n] = 0;
  redraw_line();
}

/* Insert character at cursor (simple insert-mode) */
static void line_insert(char c) {
  if (s_len >= CONSOLE_LINE_MAX - 1)
    return; // full
  /* shift right */
  for (int i = s_len; i >= (int)s_cursor; --i)
    s_line[i + 1] = s_line[i];
  s_line[s_cursor] = c;
  s_len++;
  s_cursor++;
  redraw_line();
}

/* Backspace (delete char to left of cursor) */
static void line_backspace(void) {
  if (s_cursor == 0)
    return;
  for (uint8_t i = s_cursor - 1; i < s_len; i++)
    s_line[i] = s_line[i + 1];
  s_len--;
  s_cursor--;
  redraw_line();
}

/* Kill entire line (^U) */
static void line_kill(void) {
  s_len = s_cursor = 0;
  redraw_line();
}

/* History navigation: dir = -1 (up), +1 (down) */
static void history_nav(int dir) {
  if (s_hist_count == 0)
    return;

  if (s_hist_view < 0) {
    /* start from "just after head" so Up selects head */
    s_hist_view = s_hist_head;
  } else {
    /* move */
    if (dir < 0)
      s_hist_view = (s_hist_view - 1 + CONSOLE_HIST_MAX) % CONSOLE_HIST_MAX;
    else
      s_hist_view = (s_hist_view + 1) % CONSOLE_HIST_MAX;
  }

  /* Clamp view within stored count */
  // find valid range: last s_hist_count items ending at head
  int first = (s_hist_count == CONSOLE_HIST_MAX)
                  ? (s_hist_head + 1) % CONSOLE_HIST_MAX
                  : 0;
  int idx = s_hist_view;
  // If viewing outside populated window, wrap to first/head accordingly
  bool in_window = false;
  for (int i = 0; i < s_hist_count; i++)
    if (((first + i) % CONSOLE_HIST_MAX) == idx) {
      in_window = true;
      break;
    }
  if (!in_window)
    idx = (dir < 0) ? s_hist_head : first;

  s_hist_view = idx;
  hist_load(idx);
}

void console_rx_char(uint8_t c) {
  /* Handle ESC sequences for arrows: ESC [ A/B */
  if (s_esc != ESC_NONE) {
    if (s_esc == ESC_SEEN) {
      if (c == '[') {
        s_esc = ESC_BRACKET;
        return;
      }
      s_esc = ESC_NONE; // unknown
    } else if (s_esc == ESC_BRACKET) {
      if (c == 'A') {
        history_nav(-1);
      } // Up
      else if (c == 'B') {
        history_nav(+1);
      } // Down
      /* Left/Right could be added if you want cursor move */
      s_esc = ESC_NONE;
    }
    return;
  }

  switch (c) {
  case 0x1B: /* ESC */
    s_esc = ESC_SEEN;
    return;

  case '\r':
  case '\n':
    putc_raw('\r');
    putc_raw('\n');
    s_line[s_len] = 0;
    exec_line(s_line);
    s_len = s_cursor = 0;
    s_line[0] = 0;
    print_prompt();
    return;

  case 0x7F: /* DEL from some terminals */
  case 0x08: /* Backspace */
    line_backspace();
    return;

  case 0x15: /* ^U kill line */
    line_kill();
    return;

  case 0x10: /* ^P = Up */
    history_nav(-1);
    return;

  case 0x0E: /* ^N = Down */
    history_nav(+1);
    return;

  default:
    if (c >= 0x20 && c < 0x7F) { // printable
      line_insert((char)c);
    }
    return;
  }
}
