cmake_minimum_required(VERSION 3.20)
project(stm32_bootloader C ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Configuration des flags Cortex-M4 avec FPU Hard-Float
add_compile_options(
    -mcpu=cortex-m4
    -mthumb
    -mfpu=fpv4-sp-d16
    -mfloat-abi=hard
    -fdata-sections
    -ffunction-sections
    -Wall
    -Wextra
)

add_library(cmsis_headers INTERFACE)
target_include_directories(cmsis_headers INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/cmsis/core
    ${CMAKE_CURRENT_SOURCE_DIR}/cmsis/device/include
)
target_compile_definitions(cmsis_headers INTERFACE
    STM32L476xx
)

function(add_preprocessed_linker_script TARGET_NAME TEMPLATE_PATH OUT_LD_VAR)
    get_filename_component(_ld_name "${TEMPLATE_PATH}" NAME_WE)
    set(_generated_ld "${CMAKE_CURRENT_BINARY_DIR}/${_ld_name}.ld")

    add_custom_command(
        OUTPUT "${_generated_ld}"
        COMMAND ${CMAKE_C_COMPILER} -E -P -x c -D__LINKER__
                -I${CMAKE_SOURCE_DIR}/shared/include
                "${TEMPLATE_PATH}" -o "${_generated_ld}"
        DEPENDS "${TEMPLATE_PATH}" "${CMAKE_SOURCE_DIR}/shared/include/memory_map.h"
        COMMENT "Preprocessing linker script ${_ld_name}.ld"
        VERBATIM
    )

    add_custom_target(${TARGET_NAME} DEPENDS "${_generated_ld}")
    set(${OUT_LD_VAR} "${_generated_ld}" PARENT_SCOPE)
endfunction()

add_subdirectory(shared) 
add_subdirectory(bootloader) 
add_subdirectory(app)