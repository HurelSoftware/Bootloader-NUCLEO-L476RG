add_library(core_exceptions OBJECT
    src/core_exceptions.c
)
target_include_directories(core_exceptions PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(core_exceptions PRIVATE cmsis_headers)

add_library(drv_common STATIC
    src/drv_clk.c
    src/drv_crc.c
    src/drv_flash.c
    src/drv_pwm.c
    src/drv_timer.c
    src/drv_uart.c
)

# Rend les en-têtes automatiquement accessibles à ceux qui lient la lib
target_include_directories(drv_common PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

target_link_libraries(drv_common PUBLIC cmsis_headers)
target_sources(drv_common INTERFACE $<TARGET_OBJECTS:core_exceptions>)
