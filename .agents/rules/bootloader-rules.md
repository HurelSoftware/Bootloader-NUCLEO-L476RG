# Project Rules — Bootloader-NUCLEO-L476RG

## Target & Toolchain
- MCU: STM32L476RG (NUCLEO-L476RG), Cortex-M4 with FPU hard-float (`-mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard`).
- Language & compiler: C11 (`arm-none-eabi-gcc` via `cmake/arm-none-eabi.cmake`).
- Configure with: `cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=cmake/arm-none-eabi.cmake`
- Build with: `cmake --build build`

## Architecture & Dependencies
- **Bare-metal CMSIS only**: Use direct register access via `cmsis/` headers (`stm32l476xx.h`). Do not introduce STM32 HAL or LL drivers.
- **Vendor files**: Do not modify files under `cmsis/` directly; configure options like `STM32L476xx` or `USER_VECT_TAB_ADDRESS` via CMake compile definitions.
- **Module separation**:
  - `shared/` (`drv_common`): Reusable drivers with no bootloader/app-specific logic.
  - `bootloader/`: Bootloader logic (`0x08000000`, `32K`), linked with `linker/stm32l476rg_bootloader.ld`.
  - `app/`: Test applications (`app_v1.elf`, `app_v2.elf`), linked with `linker/stm32l476rg_app.ld`.

## Driver Convention (`shared/`)
- Keep shared modules minimal and direct-CMSIS, scoped to the few peripherals actually used by the project (avoid generic multi-instance tables, `*_cfg.c` boilerplate, or unused peripheral abstractions).
- Each module consists of a header and source pair (`shared/include/drv_<name>.h` and `shared/src/drv_<name>.c`).
- Use a single exit point per non-`void` function, storing the return value in a local `ret` variable and returning it at the end.
- **Formatting**: Use Allman brace style (opening `{` on its own line) for functions and all control-flow blocks (`if`, `else`, `for`, `while`, `switch`, `do`).

## Memory Map & Bootloader Contract
- Bootloader Flash: `0x08000000` – `0x08007FFF` (`32K`).
- Application Flash: `0x08008000` – `0x080FFFFF` (`992K`), with `USER_VECT_TAB_ADDRESS` and `VECT_TAB_OFFSET=0x00008000U`.
- SRAM1: `0x20000000` (`96K`), SRAM2: `0x10000000` (`32K`).
- Keep bootloader and application flash boundaries synchronized across `linker/*.ld`, `app/CMakeLists.txt`, and bootloader jump/erase code.

## Licensing & File Headers
- Project license: Apache-2.0 (`LICENSE` at repository root).
- Every new `.c` and `.h` file under `shared/`, `bootloader/`, and `app/` must start with the standard Doxygen + Apache-2.0 header (`@file`, `@brief`, `@project Bootloader-NUCLEO-L476RG`, `@author Morgan Hurel`, `@copyright Copyright (c) 2026 Morgan Hurel`, `SPDX-License-Identifier: Apache-2.0`, and the Apache-2.0 notice block).
- Document every function (declarations in `.h` and definitions/helpers/ISRs in `.c`) using Doxygen comments (`@brief`, `@param[in]`/`@param[out]`, `@return`/`@retval`).
