# Badger 2350 Standalone Test

A standalone C implementation demonstrating PSRAM and E-Paper display usage on the Pimoroni Badger 2350, completely independent from MicroPython and pimoroni-pico libraries.

## Features

- **PSRAM Driver**: Full C implementation of RP2350 PSRAM initialization and access
- **SSD1680 E-Paper Driver**: Complete C driver for the 264×176 monochrome display
- **Pattern Drawing**: Demonstrates various drawing functions (rectangles, checkerboard, stripes)
- **Zero Dependencies**: Only requires the official Pico SDK

## Hardware Requirements

- Pimoroni Badger 2350
- USB cable for programming and serial output

## Pin Configuration

### PSRAM
- CS: GPIO 8

### E-Paper Display (SSD1680)
- CS: GPIO 17
- DC: GPIO 20
- SCK: GPIO 18
- MOSI: GPIO 19
- BUSY: GPIO 16
- RESET: GPIO 21

## Building

### Prerequisites

**Official Pico SDK (Required)**

This project uses the official Raspberry Pi Pico SDK. The SDK is already set up in the parent directory if you cloned the entire repository.

**Option 1: Use the included SDK** (if you cloned the full badger2350 repository)
```bash
# SDK is already at ../pico-sdk (relative to standalone_test/)
# No additional setup needed
```

**Option 2: Use your own Pico SDK**
```bash
# Clone the official SDK
git clone https://github.com/raspberrypi/pico-sdk.git ~/pico-sdk
cd ~/pico-sdk
git submodule update --init

# Set environment variable
export PICO_SDK_PATH=~/pico-sdk
```

### Build Instructions

**Using Docker (Recommended)**
```bash
cd standalone_test
docker compose run --rm badger-build /bin/bash -c '
  cd /workspace/standalone_test/build
  cmake ..
  make -j$(nproc)
'
```

**Native Build**
```bash
cd standalone_test
mkdir build
cd build
cmake ..
make -j$(nproc)
```

The output file will be: `badger2350_standalone.uf2` (approximately 55KB)

## Flashing

1. Hold the BOOTSEL button on the Badger 2350
2. Connect via USB
3. Copy the UF2 file:
   ```bash
   cp badger2350_standalone.uf2 /media/$USER/RPI-RP2/
   ```

## Running

Connect to the device via serial at 115200 baud to see debug output:

```bash
screen /dev/ttyACM0 115200
# or
minicom -D /dev/ttyACM0 -b 115200
```

The demo will:
1. Initialize and test PSRAM (8MB)
2. Test 500KB memory allocation and verification
3. Initialize the E-Paper display
4. Show several demo patterns:
   - Clear screen (white)
   - Fill screen (black)
   - Checkerboard pattern
   - Diagonal stripes
   - Rectangles and nested shapes

**Note**: USB CDC (serial) support is provided by TinyUSB, which is included in the official Pico SDK. The firmware will appear as `/dev/ttyACM0` (Linux) or a COM port (Windows) when connected via USB.

## Code Structure

```
standalone_test/
├── CMakeLists.txt          # Build configuration
├── pico_sdk_import.cmake   # Pico SDK import
├── README.md               # This file
├── board/
│   └── pimoroni_badger2350.h  # Board-specific pin definitions
└── src/
    ├── main.c              # Main demo application (includes 500KB PSRAM test)
    ├── psram.c             # PSRAM driver implementation
    ├── psram.h             # PSRAM driver header
    ├── ssd1680.c           # E-Paper driver implementation
    ├── ssd1680.h           # E-Paper driver header
    └── panic.c             # Panic handler for standalone build
```

## Memory Usage

- **PSRAM**: 8MB at 0x11000000
  - 500KB test buffer at +1MB offset (0x11100000)
  - Framebuffer allocated after test buffer (~0x1117D000)
- **Framebuffer**: 5,808 bytes (264×176 pixels, 1 bit per pixel)
- **Internal SRAM**: ~512KB (mostly available for application use)
- **Flash**: ~32KB (firmware including TinyUSB for USB CDC support)

## Adapting for Your Project

### Using PSRAM

```c
#include "psram.h"

// Initialize PSRAM
size_t psram_size = psram_init(8);  // CS pin 8

// Access PSRAM directly
uint8_t *data = (uint8_t *)PSRAM_BASE;
data[0] = 0x42;
```

### Using the E-Paper Display

```c
#include "ssd1680.h"

// Configure display
ssd1680_t display = {
    .spi = spi0,
    .pin_cs = 17,
    .pin_dc = 20,
    // ... (see main.c for full config)
};

// Initialize
ssd1680_init(&display);

// Create framebuffer
uint8_t framebuffer[SSD1680_BUFFER_SIZE];
memset(framebuffer, 0xFF, sizeof(framebuffer));  // White

// Update display
ssd1680_update(&display, framebuffer);
```

## License

MIT License - Extracted from MicroPython and pimoroni-pico projects.

## Credits

- Original PSRAM driver: MicroPython project (Phil Howard, Mike Bell, Kirk D. Benell)
- Original SSD1680 driver: Pimoroni pimoroni-pico library
- Standalone C adaptation: This project
