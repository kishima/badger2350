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

# Build the PicoRuby app (converts assets + builds firmware)
rake picoruby
```

`badger_picoruby.uf2` will be generated in `picoruby_app/build/`.

## Flashing

1. Hold the BOOT button and press RESET to enter USB boot mode
2. Copy `badger_picoruby.uf2` to the USB drive that appears

## Rake Tasks

| Command | Description |
|---------|-------------|
| `rake picoruby` | Convert assets + build firmware (main build command) |
| `rake assets` | Convert images in `assets/` to C headers |
| `rake image` | Build the Docker image |
| `rake clean` | Delete all build directories |
| `rake shell` | Open a shell inside the build container |

## Adding Images

Place image files (PNG, JPEG, etc.) in the `assets/` directory. They are automatically:

1. Converted to 4-level grayscale C headers (via `tools/build_assets.rb`)
2. Registered in an image registry for name-based lookup
3. Resized to fit within 264x176 if larger

```ruby
# Use in Ruby by asset filename (without extension)
display.draw_image("icon", 4, 4)              # original size
display.draw_image("icon", 4, 4, 100, 100)    # scaled to 100x100
```

## Task Architecture

Two Ruby tasks run concurrently via mrubyc VM cooperative multitasking.

| File | Role |
|------|------|
| `main_task.rb` | Display (page rendering, image/text drawing) |
| `input_task.rb` | Input (button monitoring, page switching, power control) |

To add a new task, add a `picorbc` compile target in `CMakeLists.txt` and call `mrbc_create_task()` in `main.c`.

## Ruby API

### BadgerDisplay (E-Paper 264x176, 4-level grayscale)

```ruby
display = BadgerDisplay.new
display.set_pixel(x, y, v)                     # Set pixel (v: 0=black, 255=white)
display.clear                                   # Clear framebuffer (all white)
display.update                                  # Push framebuffer to e-paper
display.set_update_speed(n)                     # 0=SLOW, 1=NORMAL, 2=FAST, 3=TURBO
display.width                                   # => 264
display.height                                  # => 176
```

### Text Rendering (Terminus bitmap font)

```ruby
display.draw_text(x, y, "Hello", 0, 16)        # 8x16 font, black
display.draw_text(x, y, "Hello", 0, 32)        # 16x32 font, black
display.draw_text(x, y, "Bold!", 0, 16, 1)     # 8x16 font, bold
display.draw_text(x, y, "Title", 255, 32)       # 16x32 font, white
```

### Image Drawing

```ruby
display.draw_image("icon", x, y)               # original size
display.draw_image("icon", x, y, w, h)         # scaled (nearest neighbor)
```

### Buttons

Five user buttons (active low, pull-up initialized). Ready to use without setup.

```ruby
BTN_A    = 7
BTN_B    = 9
BTN_C    = 10
BTN_UP   = 11
BTN_DOWN = 6

button_pressed?(BTN_A)                          # => true/false
```

### GPIO

```ruby
gpio_init_out(pin)                              # Initialize pin as output
gpio_write(pin, 1)                              # HIGH
gpio_write(pin, 0)                              # LOW
gpio_init_in(pin, 1)                            # Input with pull-up
gpio_read(pin)                                  # => 0 or 1
```

Rear white LEDs: GPIO 0-3

### Power Management

```ruby
vbus_connected?                                 # => true when USB power is connected
power_sleep                                     # Sleep (wake on A button = reboot)
power_sleep(9)                                  # Wake on specified button (GPIO pin)
shipping_mode                                   # Full power off (wake only by reset)
```

### Utilities

```ruby
puts "message"                                  # Print to CDC (USB serial)
sleep 2                                         # Sleep in seconds
sleep_ms 100                                    # Sleep in milliseconds
```

## Hardware Features

- **PSRAM**: 8MB PSRAM (APS6404L) auto-detected and used for framebuffer
- **Display**: SSD1680 e-paper controller, 264x176, 4-level grayscale, SPI interface
- **Buttons**: A, B, C, UP, DOWN (5 buttons)
- **LEDs**: 4 rear white LEDs (GPIO 0-3)

## Directory Structure

```
picoruby_app/          PicoRuby application
  main.c               Entry point (VM startup, PSRAM init, C bindings)
  main_task.rb         Display task (page rendering)
  input_task.rb        Input task (button monitoring, page switching)
  hal_stub.c           HAL implementation (timer, IRQ, I/O)
  badger2350.rb        PicoRuby build configuration
  CMakeLists.txt       CMake build definition
assets/                Image assets (PNG, JPEG) - auto-converted at build time
tools/                 Build tools
  build_assets.rb      Scan assets/ and generate C headers + registry
  img2header.rb        Convert single image to C header
drivers/ssd1680/       E-paper display driver (SPI, SSD1680)
  gen/                 Auto-generated image headers (gitignored)
  terminus_*.h         Bitmap font tables
drivers/psram/         PSRAM driver (QMI, APS6404L)
src/                   Ruby bindings, display wrapper
include/               C header files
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

### SparkFun PSRAM Driver

- PSRAM initialization based on SparkFun sparkfun-pico
- Copyright (c) 2024 SparkFun Electronics
- License: MIT
- https://github.com/sparkfun/sparkfun-pico

### Terminus Font

- Terminus Font v4.49.1
- Copyright (c) Dimitar Toshkov Zhekov
- License: OFL-1.1
