# lm35-tiva-temperature – LM35 Temperature Measurement and UART Clock (TM4C123)

Adds reading an **LM35** temperature sensor with **ADC0** to the UART-settable clock from [tiva-uart-clock](https://github.com/kadir-y/tiva-uart-clock). The measurement can be requested from the PC serial port application.

![Tiva C LaunchPad with 16x2 LCD and LM35 on a breadboard](docs/hardware.jpg)

*Running on the board: line 1 shows the text sent from the PC (`Hello World`), line 2 shows the clock and the raw LM35 ADC value.*

## What it does

- **Timer0A** fires the clock interrupt every second and also triggers the ADC (`TimerControlTrigger`).
- **ADC0, Sequencer 1** takes 4 samples from PE3 (AIN0); the interrupt handler averages them.
- Temperature: `°C = raw * 330 / 4096` (LM35 10 mV/°C, 3.3 V reference, 12 bit).
- LCD line 2: the time on the left, the raw ADC value (0–4095) on the right.

## Serial command protocol (UART0, 9600 baud, 8N1)

| Command | Example | Effect / Reply |
|---------|---------|----------------|
| `!HH:MM:SS=` | `!12:34:56=` | Sets the time |
| `*text=` | `*Hello=` | Writes the text to line 1 of the LCD |
| `?` | `?` | Sends the temperature: `T:<°C>,<raw ADC>\n` (e.g. `T:25,310`) |

PC-side application: [tiva-serial-port-gui](https://github.com/kadir-y/tiva-serial-port-gui) (SharpDevelop / C# WinForms).

## LM35 wiring

| LM35 | TM4C123 |
|------|---------|
| +Vs  | VBUS (5 V) |
| Vout | PE3 (AIN0) |
| GND  | GND |

## LCD wiring (16x2, 4-bit mode)

| LCD | TM4C123 |
|-----|---------|
| RS  | PB0 |
| E   | PB1 |
| D4  | PB4 |
| D5  | PB5 |
| D6  | PB6 |
| D7  | PB7 |
| RW  | GND |

## Files

| File | Description |
|------|-------------|
| `main.c` | Main program |
| `lcd.c` / `lcd.h` | 4-bit HD44780 LCD driver (`LCD_Init`, `LCD_Print`, `LCD_GoTo`, `LCD_Clear`, scrolling text) |
| `lib.c` / `lib.h` | Delay helpers (`delay_ms`, `delay_us`) |
| `tm4c123gh6pm_startup_ccs.c` | Startup code and interrupt vector table |
| `tm4c123gh6pm.cmd` | Linker command file |
| `targetConfigs/` | Target / debug connection settings |

## Requirements

- **Board:** Texas Instruments Tiva C LaunchPad (EK-TM4C123GXL, TM4C123GH6PM)
- **IDE:** Code Composer Studio 12.8 (TI ARM compiler 20.2.7.LTS)
- **Library:** TivaWare C Series 2.2.0.295 (`C:\ti\TivaWare_C_Series-2.2.0.295`)

## Build and run

1. Clone the repository: `git clone <repo-url>`
2. In CCS, import the folder with **File → Import → Code Composer Studio → CCS Projects**.
3. If TivaWare is installed somewhere else, update the *Include Options* and *File Search Path* entries in the project properties.
4. Build with **Build** (Ctrl+B), then flash the board with **Debug** (F11).
