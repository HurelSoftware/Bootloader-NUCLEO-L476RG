cmake_minimum_required(VERSION 3.20)
project(stm32_bootloader C ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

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

# Création de la cible ELF avec ses fichiers sources directs
add_executable(${PROJECT_NAME}.elf
    cmsis/device/src/system_stm32l4xx.c
    cmsis/device/src/startup_stm32l476xx.s
    src/main.c
)

# Définition de la cible matérielle ST
target_compile_definitions(${PROJECT_NAME}.elf PRIVATE
    STM32L476xx
)

# Chemins d'inclusion CMSIS et en-têtes du projet
target_include_directories(${PROJECT_NAME}.elf PRIVATE
    cmsis/core
    cmsis/device/include
    include
)

# Flags du linker
target_link_options(${PROJECT_NAME}.elf PRIVATE
    -mcpu=cortex-m4
    -mthumb
    -mfpu=fpv4-sp-d16
    -mfloat-abi=hard
    -T${CMAKE_SOURCE_DIR}/linker/stm32l476rg_bootloader.ld
    -Wl,--gc-sections
    -Wl,-Map=${PROJECT_NAME}.map
    --specs=nano.specs
)

# Génération automatique des binaires .bin, .hex et affichage de la taille
add_custom_command(TARGET ${PROJECT_NAME}.elf POST_BUILD
    COMMAND ${CMAKE_SIZE} ${PROJECT_NAME}.elf
    COMMAND ${CMAKE_OBJCOPY} -O binary ${PROJECT_NAME}.elf ${PROJECT_NAME}.bin
    COMMAND ${CMAKE_OBJCOPY} -O ihex ${PROJECT_NAME}.elf ${PROJECT_NAME}.hex
)