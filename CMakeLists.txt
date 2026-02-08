cmake_minimum_required(VERSION 3.13)

include(pico_sdk_import.cmake)

project(pico_tinyml_lux C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

pico_sdk_init()

add_executable(pico_tinyml_lux
    main.c
    bh1750.c
)

target_include_directories(pico_tinyml_lux PRIVATE .)

target_link_libraries(pico_tinyml_lux
    pico_stdlib
    hardware_i2c
)

pico_enable_stdio_usb(pico_tinyml_lux 1)
pico_enable_stdio_uart(pico_tinyml_lux 0)

pico_add_extra_outputs(pico_tinyml_lux)
