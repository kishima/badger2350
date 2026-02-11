cmake_minimum_required(VERSION 3.13)

# Set build type to reduce firmware size
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE MinSizeRel)
endif()

# Set platform to RP2350 before including SDK
set(PICO_PLATFORM rp2350-arm-s CACHE STRING "Pico platform")
set(PICO_BOARD pimoroni_badger2350 CACHE STRING "Pico board")

# Include the Pico SDK
# Use official Pico SDK (set via environment variable or default path)
if(NOT DEFINED PICO_SDK_PATH)
    set(PICO_SDK_PATH "${CMAKE_CURRENT_LIST_DIR}/../pico-sdk" CACHE PATH "Path to the Pico SDK")
endif()

# Use local board definition
set(PICO_BOARD_HEADER_DIRS "${CMAKE_CURRENT_LIST_DIR}/board" CACHE PATH "Board headers")

include(${PICO_SDK_PATH}/external/pico_sdk_import.cmake)

# Project name
project(badger2350_standalone C CXX ASM)

# Set C/C++ standards
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

# Initialize the Pico SDK
pico_sdk_init()

# Add executable
add_executable(badger2350_standalone
    src/main.c
    src/psram.c
    src/ssd1680.c
    src/panic.c
)

# Include directories
target_include_directories(badger2350_standalone PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}/src
)

# Link libraries
target_link_libraries(badger2350_standalone
    pico_stdlib
    hardware_spi
    hardware_gpio
    hardware_clocks
    hardware_sync
)

# Enable both USB and UART serial output
pico_enable_stdio_usb(badger2350_standalone 1)
pico_enable_stdio_uart(badger2350_standalone 1)

# Create map/bin/hex/uf2 files
pico_add_extra_outputs(badger2350_standalone)

# Add custom board definition for Badger 2350
target_compile_definitions(badger2350_standalone PRIVATE
    PICO_BOARD="pimoroni_badger2350"
    PICO_RP2350A=1
    PICO_FLASH_SIZE_BYTES=16777216
)
