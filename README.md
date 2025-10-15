# MSP430FR5969 Console + DriverLib Example

This project is a modular, headless firmware framework for the **TI MSP430FR5969** microcontroller using **MSP430-GCC**, **DriverLib**, and **DSLite** for flashing.  
It provides a lightweight interactive **UART console**, system clock management, LED control commands, and a clean base for future peripheral development.

---

## 🧠 Overview

This codebase was designed to be:
- **Headless** — runs without Code Composer Studio.
- **Modular** — each subsystem (UART, clock, console, LEDs) is self-contained.
- **DriverLib-based** — uses TI's official peripheral library.
- **Portable** — adaptable to other MSP430 families (e.g. F5529).

The UART console provides a Linux-like interface over the backchannel UART (via the eZ-FET debugger).  
It supports typed commands, a prompt, basic help, and command history.

---

## 📂 Directory Structure

```
msp430fr5969-console/
├── src/
│   ├── main.c           # Entry point
│   ├── bc_uart.c/.h     # Backchannel UART driver
│   ├── clock.c/.h       # System clock configuration
│   ├── console.c/.h     # Interactive UART console + command registry
│   ├── led.c/.h         # LED driver and console command bindings
│
├── Makefile             # Build & flash automation (GCC + DSLite)
├── FR5969_ezfet.ccxml   # Debugger configuration file for DSLite
└── build/               # Auto-generated build artifacts
```

---

## ⚙️ Build Requirements

You’ll need the following TI tools installed:

| Component | Path Example | Notes |
|------------|---------------|-------|
| **MSP430 GCC** | `~/ti/msp430-gcc` | Compiler & linker |
| **DriverLib** | `~/ti/driverlib/MSP430FR5xx_6xx` | Peripheral drivers |
| **CCS DSLite** | `~/ti/ccs2031/ccs/ccs_base/DebugServer/bin/DSLite` | Command-line flasher |

Ensure these paths exist or adjust them in the **Makefile**.

---

## 🛠️ Building

```bash
make
```

This compiles:
- All application sources under `src/`
- All DriverLib modules under the appropriate `MSP430FR5xx_6xx` directory  
- Links against `msp430fr5969.ld` from the TI GCC distribution

Artifacts are placed in `build/`:
```
build/msp430fr5969-uart.elf
build/msp430fr5969-uart.map
build/msp430fr5969-uart.hex
```

---

## ⚡ Flashing the MSP430

Make sure your launchpad is connected and the isolation jumpers are in place.

```bash
make flash
```

This calls DSLite with the included `FR5969_ezfet.ccxml`:
```bash
DSLite load --config=FR5969_ezfet.ccxml build/msp430fr5969-uart.elf
```

To erase the MCU:
```bash
make erase
```

---

## 💬 UART Console

Once flashed, connect to the **backchannel UART** (`/dev/ttyACM1` on Linux) at:
```
Baud: 9600
Data: 8 bits
Parity: None
Stop: 1
Flow control: None
```

You can use:
```bash
screen /dev/ttyACM1 9600
# or
minicom -D /dev/ttyACM1 -b 9600
```

To exit `screen`, press `Ctrl+A` then `K`.

---

## 🧩 Available Console Commands

| Command | Description |
|----------|-------------|
| `help` | List all available commands |
| `version` | Display firmware version |
| `led on <red|green>` | Turn on the specified LED |
| `led off <red|green>` | Turn off the specified LED |
| `history` | Show previous console inputs |

The console supports line editing and command recall (↑ / ↓ arrows).

---

## 🧱 Architecture Overview

```
            ┌────────────────────────┐
            │      UART Console      │
            │  (input parsing, cmds) │
            └──────────┬─────────────┘
                       │
              console_register()
                       │
     ┌─────────────────┴─────────────────┐
     │                                   │
┌────────────┐                  ┌────────────────┐
│ LED Module │                  │  Other Modules │
│  (GPIO)    │                  │   (future...)  │
└────────────┘                  └────────────────┘
                       │
                ┌───────────────┐
                │  bc_uart.c    │
                │  (UART driver)│
                └───────┬───────┘
                        │
                ┌───────────────┐
                │  clock.c      │
                │ (DCO/LFXT cfg)│
                └───────────────┘
```

---

## 🧮 Versioning

The build system can embed a firmware version string.

By default:
```bash
make VERSION=1.2.0
```
If no version is supplied, it defaults to `"dev"`.

You can check it over the console:
```
> version
MSP430FR5969 console / driverlib v1.2.0
```

---

## 🔄 Portability

This framework can be adapted to other MSP430 families by changing:
- `MCU` and linker script (`.ld`) in the **Makefile**
- DriverLib family (`DRIVERLIB_ARCH`)
- UART pin definitions in `bc_uart.c`
- Clock setup in `clock.c`

Tested on:
- MSP430FR5969 LaunchPad
- Compatible with F5529 (minor changes to clock/UART)

---

## 📜 License

This project uses the **TI BSD License** from the original DriverLib distribution.  
You’re free to reuse and modify this code for personal or commercial projects.

---

## ✨ Acknowledgements

- [TI DriverLib for MSP430FR5xx_6xx](https://www.ti.com/tool/MSP430WARE)
- [MSP430-GCC Open Toolchain](https://www.ti.com/tool/MSP430-GCC-OPENSOURCE)
- [MSP430FR5969 LaunchPad](https://www.ti.com/tool/MSP-EXP430FR5969)

---

> *“Small, efficient, and open-source — a modern C framework for TI MSP430 development.”*
