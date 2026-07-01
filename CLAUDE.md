# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Overview

This repo contains three **independent** firmware projects for the **PY32F002B** (Puya) Cortex-M0 MCU, targeting the 野火 (EmbedFire) `ebf_py32f002b` PY32 dev board. They are three sensor nodes for a multi-sensor system that communicate over UART using a shared custom framing protocol.

Each top-level directory is a self-contained Keil MDK-ARM (uVision) project — there is no shared library, no build system, and no test suite. The repo is not a git repository.

| Directory | Sensor node | Device ID | Source of sensor reading |
|-----------|-------------|-----------|--------------------------|
| `spark-color/` | Gray / line sensor | `0xA2` | ADC + 3 white LEDs, polling |
| `spark-ultrasion/` | Ultrasonic distance (CS100A) | `0xA3` | TIM1 input-capture echo + TIM14 trigger |
| `spark-touch/` | Touch / key sensor | `0xA4` | GPIO key read |

`spark-touch/` holds two parallel variants of the same firmware: `USART_Base_IT` (RX-byte interrupt) and `USART_IDLE_IT` (RX + idle-line interrupt, for variable-length frames).

## Build / Flash

There is no CLI build. Each project is built and flashed through **Keil µVision**:

- Open `spark-*/MDK-Project/Project.uvprojx` (or `spark-touch/USART_*/MDK-Project/Project.uvprojx`) in Keil.
- Target device is `PY32F002Bx5`; target name `gpio_led_key`; output `Project.axf` / `Project.hex`.
- Build (F7), download to flash (F8) via the configured debugger (UL2CM3 + `PY32F002Bxx_24.FLM`).

Headless build is possible with `UV4 -b Project.uvprojx` but is not configured here. There are no tests, lint, or format commands.

## Shared UART framing protocol

All three nodes use an identical hand-rolled framing layer, duplicated verbatim in each `main.c`. **When changing the protocol, change it in all three.** The frame layout:

```
[0x5A head][sID][oID=0x97][len][index][data[len]]...[checksum][0xA5 footer]
```

- `sID` = device ID of the sender (0xA2 / 0xA3 / 0xA4).
- `len` = payload byte count; total frame length = `len + 7`.
- `checksum` = `(sum of all bytes from head through data) & 0xFF` (i.e. excludes checksum and footer).
- `MultiUart_SendFrame(transerf_data, data, len, index)` builds and sends a frame; `transerf_data` is `uart_send_more`, which wraps `HAL_UART_Transmit`.
- `dataAgreeAnalys()` + `FrameParser`/`ParserState` state machine parse incoming frames (defined in each `main.c`; usage varies per node).

Payload formats are ASCII, `sprintf`-built:
- color: `"%d,%d"` → `<filtered_adc>,<line_state>`
- ultrasion: `"%d/%d"` → `<distance_cm>/<pulse_width_us>`
- touch: `"%d"` → key pressed flag (0/1)

## Architecture per node

Common layout inside each project: `User/main.c` (app + protocol), `User/{adc,key,led,systick,tim1,tim14,usart,...}/bsp_*.c|h` (per-peripheral BSP), `Drivers/` (Puya HAL + CMSIS), `MDK-Project/` (Keil project), `Doc/readme.txt` (Chinese, original 野火 sample description).

- **spark-color** — ADC software-trigger polling on channel 4 (PA7). ADC driver is in `User/adc/bsp_adc_timer_trigger.c`; `main.c` also contains an extended gray-sensor algorithm (`sample_gray_sensor`, `calculate_gray_value`) with config macros (`SIMPLE_GRAY`, `GRAY_CALC_METHOD`, `USE_AMBIENT_COMP`) that is currently **not called by `main()`** — `main()` uses `ADC_Polling_Sample` / `ADC_GetFilteredValue` / `ADC_GetLineDetectionStable` from the BSP instead. A `bsp_adc_timer_trigger.c.backup` exists; the active `.c` diverges from it.
- **spark-ultrasion** — `Trigger_Send()` (TIM14 OC) emits the ultrasonic burst; TIM1 input capture measures echo pulse width (`pulse_width_us`). `main()` waits up to 70 ms for `echo_done`, converts `pulse_width_us * 0.01715` to cm, clamps to 0–255, runs a 3-sample median filter, then transmits. Distance 255 = no echo / timeout.
- **spark-touch** — Reads `Key1` GPIO level in the main loop and transmits a 0/1 flag at ~100 Hz. The `USART_IDLE_IT` variant additionally handles variable-length RX via idle-line interrupt.

### UART wiring (115200, 8N1)

Pin assignment differs between projects — verify the project's `bsp_usart_debug.h` before assuming:
- spark-touch / spark-ultrasion: USART1, TX=PA3, RX=PA4 (AF1).
- spark-color: USART1, TX=PB4, RX=PB5 (per `Doc/readme.txt`; the color `.h` may differ — check `spark-color/User/usart/bsp_usart_debug.h`).
- LEDs (common-anode, active-low): LED2=PA1, LED3=PA5, LED4=PA4 (color node uses these as the gray-sensor illumination LEDs).
- Keys: KEY1=PA0, KEY2=PA3 (active-low, hardware-debounced).

## Code conventions & gotchas

- Source comments are in Chinese (GB2312/GBK encoded — `cat`/grep may show mojibake; the bytes are fine). Match the existing language and encoding when editing; do not re-encode files.
- The protocol layer (`_AGREEMENT`, `MultiUart_SendFrame`, `dataAgreeAnalys`, `FrameParser`) is **copy-pasted** across all `main.c` files with only the device ID macro changed. Fix bugs in every copy.
- `bsp_*.h` files define hardware pin/port/clock macros; peripheral config (clocks, GPIO alt function, IRQ priority) lives in the matching `bsp_*.c` and in `py32f002b_hal_msp.c` / `py32f002b_it.c` (interrupt handlers).
- `APP_ErrorHandler()` is a dead-loop fault trap.
- The base HAL is Puya `PY32F002B_HAL_Driver` (header `py32f0xx_hal.h`), API-compatible with ST's STM32 HAL (`HAL_ADC_*`, `HAL_UART_*`, `HAL_TIM_*`).
