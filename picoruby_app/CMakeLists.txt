cmake_minimum_required(VERSION 3.13)

set(PICORUBY_ROOT ${CMAKE_SOURCE_DIR}/../lib/picoruby)
set(R2P2_CONFIG "badger2350")
set(PICORBC ${PICORUBY_ROOT}/build/host/bin/picorbc)
set(SSD1680_DIR ${CMAKE_SOURCE_DIR}/../drivers/ssd1680)
set(PSRAM_DIR ${CMAKE_SOURCE_DIR}/../drivers/psram)

set(PICO_BOARD pimoroni_badger2350)
set(PICO_BOARD_HEADER_DIRS ${CMAKE_SOURCE_DIR}/../board)
set(PICO_PLATFORM rp2350)

include(../pico_sdk_import.cmake)

project(badger_picoruby C CXX ASM)
pico_sdk_init()

# Compile Ruby to C bytecode
add_custom_target(mrbdir ALL
  COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_BINARY_DIR}/mrb
)
add_custom_target(main_task
  COMMAND ${PICORBC} -Bmain_task -o${CMAKE_BINARY_DIR}/mrb/main_task.c ${CMAKE_SOURCE_DIR}/main_task.rb
  DEPENDS ${CMAKE_SOURCE_DIR}/main_task.rb
)
add_custom_target(input_task
  COMMAND ${PICORBC} -Binput_task -o${CMAKE_BINARY_DIR}/mrb/input_task.c ${CMAKE_SOURCE_DIR}/input_task.rb
  DEPENDS ${CMAKE_SOURCE_DIR}/input_task.rb
)

add_executable(badger_picoruby
  main.c
  hal_stub.c
  ${SSD1680_DIR}/ssd1680_driver.cpp
  ${SSD1680_DIR}/ssd1680_c_api.cpp
  ${PSRAM_DIR}/psram.c
  ${CMAKE_SOURCE_DIR}/../src/badger_display.c
  ${CMAKE_SOURCE_DIR}/../src/badger_port.c
)
add_dependencies(badger_picoruby mrbdir main_task input_task)

target_link_directories(badger_picoruby PRIVATE
  ${PICORUBY_ROOT}/build/${R2P2_CONFIG}/lib
)

target_link_libraries(badger_picoruby
  pico_stdlib
  hardware_spi
  hardware_gpio
  hardware_powman
  mruby
)

target_include_directories(badger_picoruby PRIVATE
  ${CMAKE_SOURCE_DIR}
  ${CMAKE_BINARY_DIR}/mrb
  ${SSD1680_DIR}
  ${SSD1680_DIR}/gen
  ${PSRAM_DIR}
  ${CMAKE_SOURCE_DIR}/../include
  ${PICORUBY_ROOT}/include
  ${PICORUBY_ROOT}/build/${R2P2_CONFIG}/include
  ${PICORUBY_ROOT}/mrbgems/picoruby-mrubyc/lib/mrubyc/src
  ${PICORUBY_ROOT}/mrbgems/mruby-compiler2/include
  ${PICORUBY_ROOT}/mrbgems/mruby-compiler2/lib/prism/include
  ${PICORUBY_ROOT}/mrbgems/picoruby-mruby/lib/mruby/include
  ${PICORUBY_ROOT}/mrbgems/picoruby-machine/include
)

add_compile_definitions(
  PICORB_VM_MRUBYC=1
  MRB_INT64=1
  PICO_RP2350=1
  NDEBUG=1
)

pico_enable_stdio_usb(badger_picoruby 1)
pico_enable_stdio_uart(badger_picoruby 0)

pico_add_extra_outputs(badger_picoruby)
