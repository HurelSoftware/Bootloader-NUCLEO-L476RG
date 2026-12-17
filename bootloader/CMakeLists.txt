add_preprocessed_linker_script(bootloader_ld_gen
    ${CMAKE_SOURCE_DIR}/linker/stm32l476rg_bootloader.ld.S
    BOOTLOADER_LD
)

add_executable(bootloader.elf
    ${CMAKE_SOURCE_DIR}/cmsis/device/src/startup_stm32l476xx.s
    src/main.c
    src/uds_server.c
    src/jump_stub.s
    ${CMAKE_SOURCE_DIR}/cmsis/device/src/system_stm32l4xx.c
)

add_dependencies(bootloader.elf bootloader_ld_gen)

target_include_directories(bootloader.elf PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_definitions(bootloader.elf PRIVATE
    USER_VECT_TAB_ADDRESS
    VECT_TAB_OFFSET=0x00000000U
)
target_link_libraries(bootloader.elf PRIVATE cmsis_headers)
target_link_libraries(bootloader.elf PRIVATE drv_common) 

target_link_options(bootloader.elf PRIVATE -mcpu=cortex-m4 
    -mthumb 
    -mfpu=fpv4-sp-d16 
    -mfloat-abi=hard 
    -T${BOOTLOADER_LD}
    -Wl,--gc-sections
    -Wl,-Map=bootloader.map 
    --specs=nano.specs 
)
set_target_properties(bootloader.elf PROPERTIES
    LINK_DEPENDS ${BOOTLOADER_LD}
)

add_custom_command(TARGET bootloader.elf POST_BUILD 
    COMMAND ${CMAKE_SIZE} bootloader.elf 
    COMMAND ${CMAKE_OBJCOPY} -O binary bootloader.elf bootloader.bin 
)