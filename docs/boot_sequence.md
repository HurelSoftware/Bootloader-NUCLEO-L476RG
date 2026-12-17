# Boot Sequence & Application Handoff

This document describes the runtime startup, timeout wait, peripheral/clock teardown, and vector-table handoff between the **STM32L476RG bootloader** (`0x08000000`) and the **user application** (`0x08008800`) in the active Flash bank.

## Sequence Diagram

```mermaid
sequenceDiagram
    autonumber
    participant CPU as "Cortex-M4 / Startup"
    participant BL as "Bootloader (main.c)"
    participant DRV as "Shared Drivers"
    participant STUB as "Jump Stub (jump_stub.s)"
    participant APP as "Application (main.c)"

    Note over CPU: Reset vector fetched from FLASH_BOOTLOADER_START (0x08000000)
    CPU->>CPU: Reset_Handler: set MSP=_estack, SystemInit(), copy .data, zero .bss, __libc_init_array
    CPU->>BL: Branch to main()

    BL->>BL: SystemInit() & SCB->VTOR = 0x08000000
    BL->>DRV: drv_clk_init()
    Note right of DRV: 4 Flash WS + caches, MSI 4 MHz -> PLL 80 MHz
    BL->>DRV: drv_pwm_init(1U, 100U) & drv_pwm_enable()
    Note right of DRV: PA5 / TIM2_CH1 (LD2) 1 Hz, 100% duty
    BL->>DRV: drv_timer_init(timer_callback) & drv_timer_enable()
    Note right of DRV: TIM6 One-Pulse Mode, 5.000 s timeout, TIM6_DAC_IRQn enabled

    loop Wait for timeout (Thread mode)
        BL->>BL: while (!jump_flag) __WFI()
    end

    DRV-->>BL: TIM6_DAC_IRQHandler() -> timer_callback() -> jump_flag = true
    BL->>BL: bootloader_jump_to_app()
    Note over BL: Read app_msp = *(0x08008800), app_reset = *(0x08008804)

    alt Valid SRAM app_msp && Thumb Flash app_reset
        BL->>DRV: drv_timer_disable()
        BL->>DRV: drv_pwm_disable()
        BL->>DRV: drv_clk_deinit()
        Note right of DRV: Restore MSI 4 MHz, disable PLL, 0 Flash WS

        BL->>BL: __disable_irq()
        BL->>BL: Clear NVIC->ICER[0..7] & ICPR[0..7], __DSB()
        BL->>BL: Reset SysTick (CTRL=0, LOAD=0, VAL=0) & clear PENDSTCLR
        BL->>BL: SCB->VTOR = FLASH_APP_START (0x08008800)
        BL->>BL: __enable_irq()

        BL->>STUB: execute_user_code(app_msp, app_reset)
        Note over STUB: msr msp, r0 / isb / bx r1
        STUB->>CPU: Branch to Application Reset_Handler
        CPU->>CPU: App Reset_Handler: set MSP=_estack, SystemInit(), .data/.bss, __libc_init_array
        CPU->>APP: Branch to App main()

        APP->>APP: SystemInit()
        APP->>DRV: drv_clk_init() (80 MHz PLL)
        APP->>DRV: drv_pwm_init(1U, 50U) & drv_pwm_enable()
        loop Application idle
            APP->>APP: while (1) __WFI()
        end
    else Erased / invalid application slot (0xFFFFFFFF)
        BL-->>CPU: Return from main() -> LoopForever
    end
```

## Phase Breakdown

1. **Bootloader Reset & C Runtime Init** ([startup_stm32l476xx.s](../cmsis/device/src/startup_stm32l476xx.s#L61-L104))
   - Cortex-M4 loads the initial Main Stack Pointer (`_estack`) and branches to `Reset_Handler`.
   - `SystemInit()` runs, `.data` is copied from Flash to SRAM, `.bss` is zeroed, `__libc_init_array` runs, and `main()` is called.
2. **80 MHz Clock & Indicator Setup** ([bootloader/src/main.c](../bootloader/src/main.c#L44-L59))
   - `drv_clk_init()` configures 4 Flash wait states, enables prefetch/caches, and locks the PLL at 80 MHz from the 4 MHz MSI ([drv_clk.c](../shared/src/drv_clk.c#L59-L98)).
   - `drv_pwm_init(1U, 100U)` + `drv_pwm_enable()` drives `LD2` (`PA5` / `TIM2_CH1`) solid ON while in the bootloader ([drv_pwm.c](../shared/src/drv_pwm.c#L34-L74)).
   - `drv_timer_init(timer_callback)` configures `TIM6` in One-Pulse Mode (`PSC = 39999`, `ARR = 9999` → 5.000 s at 80 MHz) and enters `__WFI()` until `TIM6_DAC_IRQHandler()` sets `jump_flag = true` ([drv_timer.c](../shared/src/drv_timer.c#L34-L98)).
3. **Teardown & Core State Reset** ([bootloader/src/main.c](../bootloader/src/main.c#L71-L107))
   - Validates `app_msp` (`vector_table[0]`) is 8-byte aligned inside `SRAM1`/`SRAM2` and `app_reset` (`vector_table[1]`) has the Thumb bit set within `[FLASH_APP_START, FLASH_APP_END]` (`0x08008800`–`0x0807FFFF` in [memory_map.h](../shared/include/memory_map.h)).
   - Disables `TIM6` (`drv_timer_disable()`), stops `TIM2_CH1` (`drv_pwm_disable()`), and reverts `SYSCLK` to 4 MHz MSI with 0 Flash wait states (`drv_clk_deinit()`).
   - Disables global interrupts, clears all 8 `NVIC->ICER` and `NVIC->ICPR` banks, issues `__DSB()`, zeroes `SysTick` (and clears `SCB_ICSR_PENDSTCLR`), sets `SCB->VTOR = FLASH_APP_START`, and re-enables interrupts.
4. **Isolated Assembly Handoff** ([jump_stub.s](../bootloader/src/jump_stub.s#L13-L16))
   - `execute_user_code(app_msp, app_reset)` updates `MSP` (`msr msp, r0`), synchronizes the pipeline (`isb`), and branches (`bx r1`) to the application's `Reset_Handler`.
5. **Application Execution** ([app/src/main.c](../app/src/main.c#L33-L45))
   - The application initializes its own `.data`/`.bss`, brings `SYSCLK` back up to 80 MHz, and drives `LD2` at 1 Hz with a 50% duty cycle (`drv_pwm_init(1U, 50U)`).

## Core & Peripheral State at Handoff

| Resource | Bootloader Active State | State Passed to Application |
| --- | --- | --- |
| `SYSCLK` | 80 MHz (PLL from MSI) | 4 MHz (MSI), 0 Flash WS |
| `SCB->VTOR` | `0x08000000` (`FLASH_BOOTLOADER_START`) | `0x08008800` (`FLASH_APP_START`) |
| `MSP` | Bootloader stack | `*(uint32_t *)0x08008800` |
| `TIM6` | Running (One-Pulse 5.0 s) | Disabled, reset, clock gated |
| `TIM2_CH1` (`PA5`) | Running (1 Hz, 100% duty) | Counter & channel disabled |
| `NVIC` & `SysTick` | `TIM6_DAC_IRQn` enabled | All IRQs disabled & pending cleared, `SysTick` zeroed |
