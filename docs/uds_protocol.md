# UDS Firmware Update Sequence (Dual-Bank `BFB2` Ping-Pong)

```mermaid
sequenceDiagram
    autonumber
    participant Host as Host Flasher<br/>(Python / pyserial)
    participant BL as STM32L476 Bootloader<br/>(Active Bank @ 0x08000000)
    participant HW as Flash, CRC & OB Hardware<br/>(Inactive Bank @ 0x08080000)

    Note over BL: Power-On / Reset (SCB->VTOR = 0x08000000)<br/>State 1: DEFAULT_SESSION (0x01)<br/>TIM6 5s boot window started

    rect rgb(235, 245, 255)
        Note right of Host: Phase 1: Enter Programming Session
        Host->>BL: [AA 55][00 02][10 02][CRC32]
        Note over BL: Reload TIM6 (5s)<br/>State 2: PROGRAMMING_SESSION
        BL-->>Host: [AA 55][00 06][50 02 00 32 01 F4][CRC32]
    end

    rect rgb(255, 248, 230)
        Note right of Host: Phase 2: Erase Inactive Bank Metadata & App
        Host->>BL: [AA 55][00 04][31 01 FF 00][CRC32]
        BL->>HW: flash_if_erase_range(0x08088000, 480 KB) [FB_MODE-aware BKER]
        HW-->>BL: OK
        Note over BL: Reload TIM6 (5s)<br/>State 3: MEMORY_ERASED
        BL-->>Host: [AA 55][00 04][71 01 FF 00][CRC32]
    end

    rect rgb(235, 255, 240)
        Note right of Host: Phase 3: Negotiate Download Window
        Host->>BL: [AA 55][00 07][34 00 04 + Size][CRC32]
        Note over BL: Set target = 0x08088800, validate Size <= 478 KB<br/>State 4: DOWNLOADING (BSC = 0x01)
        BL-->>Host: [AA 55][00 04][74 20 01 02][CRC32]
        Note right of BL: maxBlockLength = 258B<br/>(SID + BSC + 256B data)
    end

    loop For each 256B chunk (BSC: 0x01 .. 0xFF .. 0x00)
        Host->>BL: [AA 55][Len][36 BSC <256B data>][CRC32]
        alt Valid CRC & Expected BSC
            BL->>HW: flash_if_write(0x08088800 + offset, data, len) [RWW]
            HW-->>BL: OK
            Note over BL: Reload TIM6 (5s), BSC++
            BL-->>Host: [AA 55][00 02][76 BSC][CRC32]
        else Duplicate BSC (Retry)
            BL-->>Host: [AA 55][00 02][76 BSC][CRC32]
        else Wrong BSC
            BL-->>Host: [AA 55][00 03][7F 36 73][CRC32]
        end
    end

    rect rgb(245, 240, 255)
        Note right of Host: Phase 4: Close, Verify & Prepare Bank Swap
        Host->>BL: [AA 55][00 01][37][CRC32]
        Note over BL: Guard: bytes_rx == total_size<br/>State 5: TRANSFER_COMPLETE
        BL-->>Host: [AA 55][00 01][77][CRC32]

        Host->>BL: [AA 55][00 08][31 01 FF 01 + Expected CRC32][CRC32]
        BL->>HW: drv_crc_compute(0x08088800, Size)
        HW-->>BL: Hardware CRC-32
        alt CRC Match
            BL->>HW: Write Metadata (@0x08088000) & sync bootloader (@0x08080000)
            Note over BL: State 6: READY_TO_RESET (zero copy)
            BL-->>Host: [AA 55][00 04][71 01 FF 01][CRC32]
        else CRC Mismatch
            Note over BL: State 2: PROGRAMMING_SESSION
            BL-->>Host: [AA 55][00 03][7F 31 72][CRC32]
        end
    end

    rect rgb(255, 235, 235)
        Note right of Host: Phase 5: Atomic BFB2 Bank Swap & Reset
        Host->>BL: [AA 55][00 02][11 01][CRC32]
        BL-->>Host: [AA 55][00 02][51 01][CRC32]
        BL->>HW: drv_uart_disable() + flash_if_swap_banks() (toggle BFB2 + OBL_LAUNCH)
        Note over HW: Hardware reset -> ST ROM swaps banks -> New bank boots @ 0x08000000 -> App @ 0x08008800
    end
```
