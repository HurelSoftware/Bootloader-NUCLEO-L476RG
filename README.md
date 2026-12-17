# Bootloader-NUCLEO-L476RG

[![Checked with Spartan Check](https://img.shields.io/badge/Checked%20with-Spartan%20Check-0F172A?style=flat-square)](https://spartan-check.com/)
[![Standards: BARR-C:2018 | CERT-C | ANSSI-C](https://img.shields.io/badge/Standards-BARR--C%3A2018%20%7C%20CERT--C%20%7C%20ANSSI--C-2563EB?style=flat-square)](https://spartan-check.com/)
[![Target: STM32L476RG Cortex-M4F](https://img.shields.io/badge/Target-STM32L476RG%20(Cortex--M4F)-059669?style=flat-square)](#flash-memory-layout)
[![C11 Bare-Metal](https://img.shields.io/badge/C11-Bare--Metal%20(CMSIS)-475569?style=flat-square)](#building)
[![License: Apache-2.0](https://img.shields.io/badge/License-Apache--2.0-64748B?style=flat-square)](LICENSE)

Bare-metal custom bootloader and application firmware for the **STMicroelectronics NUCLEO-L476RG** (`STM32L476RG`, ARM Cortex-M4F).

The project is written in C11 directly on top of CMSIS (without STM32 HAL/LL) and serves as a real-world bare-metal reference codebase checked with [Spartan Check](https://spartan-check.com/):

- **`bootloader/`**: Bootloader firmware linked at the start of internal Flash, handling system clock setup, `TIM6` timeout jump, peripheral/clock teardown, `VTOR` relocation, and application handoff via `jump_stub.s`.
- **`app/`**: Test application targets (`app_v1` and `app_v2`) linked at the application Flash offset with relocated vector tables (`VTOR`) and PWM output on `LD2`.
- **`shared/`**: Shared bare-metal drivers (`drv_common`) for system clock (80 MHz PLL + deinit), internal Flash erase/program, UART (`USART2`), hardware CRC-32, PWM (`TIM2_CH1`), timer (`TIM6`), core exception handlers, and the single-source-of-truth memory map (`shared/include/memory_map.h`).
- **`linker/`**: Preprocessed GNU linker script templates (`.ld.S`) derived from `memory_map.h`.

## Flash Memory Layout (Dual-Bank `BFB2` Ping-Pong)

Both 512 KB Flash banks share an identical layout. The active bank is hardware-mapped to `0x08000000` and the inactive bank to `0x08080000`:

| Region | Active Bank | Inactive Bank (Staging) | Size |
| --- | --- | --- | --- |
| Bootloader | `0x08000000` – `0x08007FFF` | `0x08080000` – `0x08087FFF` | 32 KB (16 × 2 KB pages) |
| Metadata | `0x08008000` – `0x080087FF` | `0x08088000` – `0x080887FF` | 2 KB (1 × 2 KB page) |
| Application | `0x08008800` – `0x0807FFFF` | `0x08088800` – `0x080FFFFF` | 478 KB (239 × 2 KB pages) |

## Documentation

- [Boot Sequence & Application Handoff](docs/boot_sequence.md) — Mermaid sequence diagram and handoff register state from reset through `TIM6` timeout, teardown, `VTOR` relocation, and `jump_stub.s`.

## Prerequisites

- **CMake** >= 3.20
- **ARM GNU Toolchain** (`arm-none-eabi-gcc`, `arm-none-eabi-objcopy`, `arm-none-eabi-size`)
- **Make** or **Ninja**

## Building

Configure and build all targets (`bootloader.elf`, `app_v1.elf`, `app_v2.elf`, and their `.bin` images):

```bash
cmake -B build -DCMAKE_TOOLCHAIN_FILE=cmake/arm-none-eabi.cmake
cmake --build build
```

Generated firmware binaries:
- `build/bootloader/bootloader.elf` / `build/bootloader/bootloader.bin`
- `build/app/app_v1.elf` / `build/app/app_v1.bin`
- `build/app/app_v2.elf` / `build/app/app_v2.bin`

## Roadmap

- [x] Drivers
- [x] Basic applications
- [x] Check bootloader jump to application
- [ ] Add UART flashing and CRC check

## Static Analysis with Spartan Check

This codebase is checked with **[Spartan Check](https://spartan-check.com/)** — deterministic static analysis paired with targeted AI patch generation for embedded C/C++ (`BARR-C:2018`, `CERT-C`, and `ANSSI-C`).

**Try it on this repository in seconds:**
1. Open **[spartan-check.com](https://spartan-check.com/)** (free tier available, no credit card required).
2. Audit directly via **Git URL / Commit SHA-1** or drag-and-drop your local clone — no CMake or CI pipeline changes needed.
3. Inspect compliance findings and ready-to-apply unified diffs (ephemeral RAM analysis, zero model retraining).

## License

Licensed under the Apache License, Version 2.0. See [LICENSE](LICENSE) for details.
