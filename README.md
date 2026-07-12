# BlackPillControlBot

![Status](https://img.shields.io/badge/status-completed-green)
![Python](https://img.shields.io/badge/python-3.13-blue)
![Platform](https://img.shields.io/badge/platform-STM32F411-orange)
![License](https://img.shields.io/badge/license-MIT-lightgrey)

A Telegram bot that controls an STM32F411 microcontroller over UART. Send `/led_on` from your phone — the LED toggles on the board. Responses are logged to CSV.

## Description

The project connects two stacks: a Python async Telegram bot (aiogram 3) on the host, and bare-metal C firmware on the STM32F411CE (Black Pill).

**Python side** (`bot.py`, `serial_link.py`, `logger.py`):

* Telegram bot built with **aiogram 3**, fully async via `asyncio`
* Serial communication via **pyserial** with `run_in_executor` to avoid blocking the event loop
* CSV event logging with timestamp for every command/response pair

**Firmware side** (`main.c`):

* Written in **C with direct register access** (bare-metal GPIO, UART, NVIC)
* HAL used only for system initialization (clock config, SysTick)
* UART receive handled via **interrupt** (`USART1_IRQHandler`), not polling
* Commands parsed from `rx_buffer` using `strcasecmp`

## Hardware

|Component|Details|
|-|-|
|Microcontroller|STM32F411CEU6 "Black Pill"|
|Programmer|ST-Link V2 (SWD)|
|USB-UART adapter|CP2102 or similar (3.3V logic)|

**Wiring — USB-UART adapter → Black Pill:**

|Adapter pin|STM32 pin|Note|
|-|-|-|
|3.3V|3.3V|Power (if not powered via USB)|
|GND|GND|Common ground|
|TX|PA10 (RX)|Crossed|
|RX|PA9 (TX)|Crossed|

> The on-board LED is on \*\*PC13\*\* (active-low).

## Project Structure

```
BlackPillBot/
├── bot.py           # Telegram bot, command handlers, aiogram dispatcher
├── serial_link.py   # Serial port open/send/read/close + async wrappers
├── logger.py        # CSV event logging
├── test_serial.py   # Manual serial test without the bot
├── firmware/        # STM32CubeIDE project (register-level C)
│   ├── Core/Src/main.c   # Main firmware logic
│   └── BlackPillBot.ioc  # CubeMX config (regenerates Drivers/)
├── requirements.txt
├── .env.example
└── .gitignore
```

## Setup \& Run

**1. Clone the repository:**

```bash
git clone https://github.com/Taras-Zaluzhnyi/BlackPillControlBot.git
cd BlackPillControlBot
```

**2. Flash the STM32:**

> **Note:** STM32 HAL drivers (firmware/Drivers/) are not included.  
> Add them via STM32CubeMX: open `firmware/BlackPillBot.ioc` and click **Generate Code**.

* Open `main.c` in STM32CubeIDE (or add to existing project)
* Build (`Ctrl+B`) — 0 errors expected
* Connect ST-Link V2: 3.3V, GND, SWDIO, SWCLK
* Flash (Run button)

**3. Create a Telegram bot:**

* Open [@BotFather](https://t.me/BotFather) → `/newbot` → save the token

**4. Configure `.env`:**

Find your COM port: Windows → Device Manager → Ports (COM \& LPT).  
On Linux: `/dev/ttyUSB0` or similar.

```
BOT_TOKEN="your_telegram_bot_token_here"
SERIAL_PORT="your_COM_port_here" 
```

**5. Install dependencies and run:**

```bash
python -m venv venv
venv\Scripts\activate        # Windows
# source venv/bin/activate   # Linux/macOS

pip install -r requirements.txt
python bot.py
```

## Available Commands

|Command|Firmware command sent|Expected response|
|-|-|-|
|`/led_on`|`LED_ON\r`|`OK`|
|`/led_off`|`LED_OFF\r`|`OK`|
|`/status`|`STATUS\r`|`LED IS ON` / `LED IS OFF`|

All events are logged to `log.csv` with ISO timestamp.

## Protocol

Text-based, line-oriented. Host sends ASCII command terminated with `\r`. Device responds with ASCII string terminated with `\r\n`. Baud rate: 9600.

```
Host  →  "LED_ON\r"
Device →  "OK\r\n"

Host  →  "STATUS\r"
Device →  "LED IS ON\r\n"
```

## What I Learned

* Async Python with `asyncio` and `aiogram 3` dispatcher pattern
* Dependency injection via `dp["key"]` for shared resources in handlers
* Diagnosing UART terminator mismatch (`\n` vs `\r`) at byte level
* `run_in_executor` as a bridge between blocking I/O and async event loop
* Register-level UART on STM32F4 (BRR calculation, RXNE interrupt, rx_buffer with command_ready flag)

## Possible Extensions

* [ ] Binary protocol with `struct` instead of ASCII text (more robust, less parsing)
* [ ] Retry logic on `NO_RESPONSE` with configurable timeout
* [ ] `/log` command — send last N entries from CSV directly in Telegram
* [ ] Connect a real sensor (temperature, IMU) instead of LED for meaningful telemetry

## License

MIT

