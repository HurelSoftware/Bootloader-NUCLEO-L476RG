# Bootloader-NUCLEO-L476RG

Bare-metal custom bootloader and application firmware for the **STMicroelectronics NUCLEO-L476RG** (`STM32L476RG`, ARM Cortex-M4F).

The project is written in C11 directly on top of CMSIS (without STM32 HAL/LL) and includes:
- **`bootloader/`**: Bootloader firmware linked at the start of internal Flash.
- **`app/`**: Test application targets (`app_v1` and `app_v2`) linked at the application Flash offset with relocated vector tables (`VTOR`).
- **`shared/`**: Shared bare-metal drivers (`drv_common`) for system clock (80 MHz PLL), internal Flash erase/program, UART (`USART2`), hardware CRC-32, PWM (`TIM2_CH1`), core exception handlers, and the single-source-of-truth memory map (`shared/include/memory_map.h`).
- **`linker/`**: Preprocessed GNU linker script templates (`.ld.S`) derived from `memory_map.h`.

## Flash Memory Layout

| Region | Start Address | Size |
| --- | --- | --- |
| Bootloader | `0x08000000` | 32 KB (16 × 2 KB pages) |
| Application | `0x08008000` | 992 KB |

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

## License

Licensed under the Apache License, Version 2.0. See [LICENSE](LICENSE) for details.
