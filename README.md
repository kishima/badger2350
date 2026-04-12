# Badger2350 PicoRuby

Firmware to control the Pimoroni Badger 2350 e-paper display using PicoRuby (v3.4.2).

Note: The latest PicoRuby repository has been renamed to FemtoRuby.

## Prerequisites

- Docker
- Rake

Tested on Ubuntu 22.04 on WSL2.

## Quick Start

```bash
# Clone the repository (including submodules)
git clone --branch picoruby-app --recurse-submodules git@github.com:kishima/badger2350.git
cd badger2350

# Build the Docker image (first time only)
rake image

# Build the PicoRuby app
rake picoruby
```

`badger_picoruby.uf2` will be generated in `picoruby_app/build/`.

## Flashing

1. Hold the BOOT button and press RESET to enter USB boot mode
2. Copy `badger_picoruby.uf2` to the USB drive that appears

## Rake Tasks

| Command | Description |
|---------|-------------|
| `rake build` | Build PicoRuby app (PicoRuby core + firmware) |
| `rake clean` | Delete all build directories |
| `rake image` | Build the Docker image |
| `rake shell` | Open a shell inside the build container |

## Developing Ruby Apps

Write your Ruby code in `picoruby_app/main_task.rb`. This file is compiled to bytecode at build time and embedded into the firmware.

```bash
# Edit main_task.rb
vi picoruby_app/main_task.rb

# Build & flash
rake picoruby
```

## Task Architecture

Two Ruby tasks run concurrently via mrubyc VM cooperative multitasking.

| File | Role |
|------|------|
| `main_task.rb` | Display (e-paper drawing demos) |
| `input_task.rb` | Input (button monitoring, power control) |

To add a new task, add a `picorbc` compile target in `CMakeLists.txt` and call `mrbc_create_task()` in `main.c`.

## Ruby API

### BadgerDisplay (E-Paper 264x176, 4-level grayscale)

```ruby
display = BadgerDisplay.new
display.set_pixel(x, y, v)     # Set pixel value (v: 0=black, 255=white)
display.clear                   # Clear framebuffer (all white)
display.update                  # Push framebuffer to e-paper display
display.set_update_speed(n)     # 0=SLOW, 1=NORMAL, 2=FAST, 3=TURBO
display.width                   # => 264
display.height                  # => 176
```

### Buttons

Five user buttons (active low, pull-up initialized). Ready to use without setup.

```ruby
BTN_A    = 7
BTN_B    = 9
BTN_C    = 10
BTN_UP   = 11
BTN_DOWN = 6

button_pressed?(BTN_A)          # => true/false
```

### GPIO

```ruby
# Output
gpio_init_out(pin)              # Initialize pin as output
gpio_write(pin, 1)              # HIGH
gpio_write(pin, 0)              # LOW

# Input
gpio_init_in(pin, 1)            # Initialize as input (2nd arg 1 = pull-up)
gpio_read(pin)                  # => 0 or 1
```

Rear white LEDs: GPIO 0-3

```ruby
4.times do |pin|
  gpio_init_out(pin)
  gpio_write(pin, 1)            # Turn on
end
```

### Power Management

```ruby
vbus_connected?                 # => true when USB power is connected
power_sleep                     # Sleep (wake on A button = reboot)
power_sleep(9)                  # Wake on specified button (GPIO pin)
shipping_mode                   # Full power off (wake only by reset)
```

### Utilities

```ruby
puts "message"                  # Print to CDC (USB serial)
sleep 2                         # Sleep in seconds
sleep_ms 100                    # Sleep in milliseconds
```

## Directory Structure

```
picoruby_app/          PicoRuby application
  main.c               Entry point (VM startup, C bindings)
  main_task.rb         Display task (e-paper drawing demos)
  input_task.rb        Input task (button monitoring, power control)
  hal_stub.c           HAL implementation (timer, IRQ, I/O)
  badger2350.rb        PicoRuby build configuration
  CMakeLists.txt       CMake build definition
drivers/ssd1680/       E-paper display driver (SPI, SSD1680)
src/                   Ruby bindings, display wrapper
board/                 Board definition header
lib/picoruby/          PicoRuby (submodule, v3.4.2)
```

## License

This project uses the following open source software.

### PicoRuby

- Copyright (c) 2020 HASUMI Hitoshi
- License: MIT
- https://github.com/picoruby/picoruby

### Raspberry Pi Pico SDK

- Copyright (c) 2020 Raspberry Pi (Trading) Ltd.
- License: BSD-3-Clause
- https://github.com/raspberrypi/pico-sdk

### Pimoroni SSD1680 Driver

- E-paper display driver is based on Pimoroni's code
- Copyright (c) Pimoroni Ltd.
- License: MIT
- https://github.com/pimoroni
