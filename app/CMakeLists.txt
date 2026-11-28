add_preprocessed_linker_script(app_ld_gen
    ${CMAKE_SOURCE_DIR}/linker/stm32l476rg_app.ld.S
    APP_LD
)

set(APP_COMMON_SOURCES
    ${CMAKE_SOURCE_DIR}/cmsis/device/src/startup_stm32l476xx.s
    src/main.c
    ${CMAKE_SOURCE_DIR}/cmsis/device/src/system_stm32l4xx.c
)

set(APP_LINK_OPTIONS 
    -mcpu=cortex-m4 
    -mthumb 
    -mfpu=fpv4-sp-d16 
    -mfloat-abi=hard
    -T${APP_LD}
    -Wl,--gc-sections
    --specs=nano.specs 
)

# ------------------------------------------------------------- 
# APP 1 
# -------------------------------------------------------------

add_executable(app_v1.elf ${APP_COMMON_SOURCES}) 
add_dependencies(app_v1.elf app_ld_gen)
target_link_libraries(app_v1.elf PRIVATE cmsis_headers drv_common) 
target_link_options(app_v1.elf PRIVATE ${APP_LINK_OPTIONS} -Wl,-Map=app_v1.map)
set_target_properties(app_v1.elf PROPERTIES
    LINK_DEPENDS ${APP_LD}
)

target_compile_options(app_v1.elf PRIVATE
    $<$<COMPILE_LANGUAGE:C>:SHELL:-include memory_map.h>
)
target_compile_definitions(app_v1.elf PRIVATE 
    APP_VERSION_STR="1.0.0" 
    BLINK_DELAY_MS=500 
    USER_VECT_TAB_ADDRESS 
    VECT_TAB_OFFSET=FLASH_APP_VTOR_OFFSET
) 

add_custom_command(TARGET app_v1.elf POST_BUILD 
    COMMAND ${CMAKE_SIZE} app_v1.elf 
    COMMAND ${CMAKE_OBJCOPY} -O binary app_v1.elf app_v1.bin 
)

# ------------------------------------------------------------- 
# APP 2 
# -------------------------------------------------------------

add_executable(app_v2.elf ${APP_COMMON_SOURCES})
add_dependencies(app_v2.elf app_ld_gen)
target_link_libraries(app_v2.elf PRIVATE cmsis_headers drv_common)
target_link_options(app_v2.elf PRIVATE ${APP_LINK_OPTIONS} -Wl,-Map=app_v2.map)
set_target_properties(app_v2.elf PROPERTIES
    LINK_DEPENDS ${APP_LD}
)

target_compile_options(app_v2.elf PRIVATE
    $<$<COMPILE_LANGUAGE:C>:SHELL:-include memory_map.h>
)
target_compile_definitions(app_v2.elf PRIVATE
    APP_VERSION_STR="2.0.0"
    BLINK_DELAY_MS=100
    USER_VECT_TAB_ADDRESS
    VECT_TAB_OFFSET=FLASH_APP_VTOR_OFFSET
)

add_custom_command(TARGET app_v2.elf POST_BUILD 
    COMMAND ${CMAKE_SIZE} app_v2.elf 
    COMMAND ${CMAKE_OBJCOPY} -O binary app_v2.elf app_v2.bin 
)
