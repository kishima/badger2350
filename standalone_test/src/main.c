/*
 * Badger 2350 Standalone Test
 * PSRAM + E-Paper Display Demo
 *
 * This demo initializes PSRAM and the SSD1680 e-paper display,
 * then draws various patterns using PSRAM as framebuffer storage.
 */

#include <stdio.h>
#include <string.h>
#include "pico/stdlib.h"
#include "hardware_init.h"
#include "psram.h"
#include "ssd1680.h"

// Badger 2350 pin definitions
#define PSRAM_CS_PIN    8

#define DISPLAY_CS      17
#define DISPLAY_DC      20
#define DISPLAY_SCK     18
#define DISPLAY_MOSI    19
#define DISPLAY_BUSY    16
#define DISPLAY_RESET   21

// Helper function to set a pixel in the framebuffer
static void set_pixel(uint8_t *framebuffer, int x, int y, bool black) {
    if (x < 0 || x >= SSD1680_WIDTH || y < 0 || y >= SSD1680_HEIGHT) {
        return;
    }

    // Calculate byte and bit position
    // Note: Display uses rotated coordinates
    int byte_index = (y + x * SSD1680_HEIGHT) / 8;
    int bit_offset = 7 - (y & 0b111);

    if (black) {
        framebuffer[byte_index] &= ~(1 << bit_offset);  // 0 = black
    } else {
        framebuffer[byte_index] |= (1 << bit_offset);   // 1 = white
    }
}

// Draw a rectangle
static void draw_rect(uint8_t *framebuffer, int x, int y, int w, int h, bool filled, bool black) {
    if (filled) {
        for (int py = y; py < y + h; py++) {
            for (int px = x; px < x + w; px++) {
                set_pixel(framebuffer, px, py, black);
            }
        }
    } else {
        // Top and bottom edges
        for (int px = x; px < x + w; px++) {
            set_pixel(framebuffer, px, y, black);
            set_pixel(framebuffer, px, y + h - 1, black);
        }
        // Left and right edges
        for (int py = y; py < y + h; py++) {
            set_pixel(framebuffer, x, py, black);
            set_pixel(framebuffer, x + w - 1, py, black);
        }
    }
}

// Draw a checkerboard pattern
static void draw_checkerboard(uint8_t *framebuffer, int cell_size) {
    for (int y = 0; y < SSD1680_HEIGHT; y++) {
        for (int x = 0; x < SSD1680_WIDTH; x++) {
            bool black = ((x / cell_size) + (y / cell_size)) % 2 == 0;
            set_pixel(framebuffer, x, y, black);
        }
    }
}

// Draw diagonal stripes
static void draw_stripes(uint8_t *framebuffer, int spacing) {
    for (int y = 0; y < SSD1680_HEIGHT; y++) {
        for (int x = 0; x < SSD1680_WIDTH; x++) {
            bool black = ((x + y) / spacing) % 2 == 0;
            set_pixel(framebuffer, x, y, black);
        }
    }
}

int main() {
    // === MicroPython-style Hardware Initialization ===
    // Initialize hardware using the same sequence as MicroPython
    hardware_init_config_t hw_config = HARDWARE_INIT_CONFIG_DEFAULT;
    hw_config.psram_cs_pin = PSRAM_CS_PIN;

    hardware_init_result_t hw_result = hardware_init(&hw_config);

    // Wait for USB serial to be ready
    sleep_ms(2000);

    printf("\n");
    printf("========================================\n");
    printf(" Badger 2350 Standalone Test\n");
    printf(" PSRAM + E-Paper Display Demo\n");
    printf(" (MicroPython-style initialization)\n");
    printf("========================================\n\n");

    // Print hardware initialization summary
    hardware_print_info(&hw_result);

    if (!hw_result.success) {
        printf("ERROR: Hardware initialization failed!\n");
        while (1) {
            tight_loop_contents();
        }
    }

    size_t psram_size = hw_result.psram_size;

    if (psram_size == 0) {
        printf("ERROR: PSRAM not detected!\n");
        while (1) {
            tight_loop_contents();
        }
    }

    // Test PSRAM with read/write (small test)
    printf("Testing PSRAM read/write (1KB)...\n");
    volatile uint8_t *psram = (volatile uint8_t *)PSRAM_BASE;

    // Write test pattern
    for (int i = 0; i < 1024; i++) {
        psram[i] = (uint8_t)(i & 0xFF);
    }

    // Verify
    bool psram_ok = true;
    for (int i = 0; i < 1024; i++) {
        if (psram[i] != (uint8_t)(i & 0xFF)) {
            psram_ok = false;
            break;
        }
    }

    if (psram_ok) {
        printf("PSRAM small test passed!\n\n");
    } else {
        printf("ERROR: PSRAM test failed!\n");
        while (1) {
            tight_loop_contents();
        }
    }

    // Test 500KB allocation in PSRAM
    printf("Allocating and testing 500KB in PSRAM...\n");
    #define TEST_SIZE_KB 500
    #define TEST_SIZE_BYTES (TEST_SIZE_KB * 1024)

    uint8_t *large_buffer = (uint8_t *)(PSRAM_BASE + 0x100000);  // Start at +1MB offset
    printf("  Address: 0x%08X - 0x%08X\n",
           (unsigned int)large_buffer,
           (unsigned int)(large_buffer + TEST_SIZE_BYTES - 1));

    // Fill with pattern
    printf("  Filling %dKB with test pattern...\n", TEST_SIZE_KB);
    for (uint32_t i = 0; i < TEST_SIZE_BYTES; i++) {
        large_buffer[i] = (uint8_t)(i & 0xFF);
    }
    printf("  Write complete.\n");

    // Verify all data
    printf("  Verifying %dKB...\n", TEST_SIZE_KB);
    bool large_test_ok = true;
    uint32_t error_count = 0;
    uint32_t first_error_offset = 0;

    for (uint32_t i = 0; i < TEST_SIZE_BYTES; i++) {
        if (large_buffer[i] != (uint8_t)(i & 0xFF)) {
            if (error_count == 0) {
                first_error_offset = i;
            }
            error_count++;
            large_test_ok = false;
        }
    }

    if (large_test_ok) {
        printf("  SUCCESS: All %dKB (%u bytes) verified correctly!\n",
               TEST_SIZE_KB, TEST_SIZE_BYTES);
        printf("  PSRAM is fully functional.\n\n");
    } else {
        printf("  ERROR: Found %u byte(s) with incorrect data\n", error_count);
        printf("  First error at offset: 0x%08X\n", first_error_offset);
        printf("  Expected: 0x%02X, Got: 0x%02X\n",
               (unsigned int)(first_error_offset & 0xFF),
               (unsigned int)large_buffer[first_error_offset]);
        while (1) {
            tight_loop_contents();
        }
    }

    // Initialize E-Paper display
    printf("Initializing SSD1680 E-Paper display...\n");
    ssd1680_t display = {
        .spi = spi0,
        .pin_cs = DISPLAY_CS,
        .pin_dc = DISPLAY_DC,
        .pin_sck = DISPLAY_SCK,
        .pin_mosi = DISPLAY_MOSI,
        .pin_busy = DISPLAY_BUSY,
        .pin_reset = DISPLAY_RESET,
        .lut_repeat_count = 1,  // Balanced speed
        .blocking = true
    };

    ssd1680_init(&display);
    printf("Display initialized (%dx%d pixels)\n\n", SSD1680_WIDTH, SSD1680_HEIGHT);

    // Allocate framebuffer in PSRAM (after the 500KB test area)
    uint8_t *framebuffer = (uint8_t *)(PSRAM_BASE + 0x100000 + TEST_SIZE_BYTES);  // After test buffer
    printf("Framebuffer allocated in PSRAM at 0x%08X (%u bytes)\n",
           (unsigned int)framebuffer,
           SSD1680_BUFFER_SIZE);
    printf("(500KB test buffer: 0x%08X - 0x%08X)\n\n",
           (unsigned int)(PSRAM_BASE + 0x100000),
           (unsigned int)(PSRAM_BASE + 0x100000 + TEST_SIZE_BYTES - 1));

    // Demo 1: Clear screen (white)
    printf("Demo 1: Clearing screen to white...\n");
    memset(framebuffer, 0xFF, SSD1680_BUFFER_SIZE);
    ssd1680_update(&display, framebuffer);
    printf("Done. Waiting 3 seconds...\n\n");
    sleep_ms(3000);

    // Demo 2: Fill screen (black)
    printf("Demo 2: Filling screen with black...\n");
    memset(framebuffer, 0x00, SSD1680_BUFFER_SIZE);
    ssd1680_update(&display, framebuffer);
    printf("Done. Waiting 3 seconds...\n\n");
    sleep_ms(3000);

    // Demo 3: Checkerboard pattern
    printf("Demo 3: Drawing checkerboard pattern...\n");
    memset(framebuffer, 0xFF, SSD1680_BUFFER_SIZE);
    draw_checkerboard(framebuffer, 16);
    ssd1680_update(&display, framebuffer);
    printf("Done. Waiting 3 seconds...\n\n");
    sleep_ms(3000);

    // Demo 4: Diagonal stripes
    printf("Demo 4: Drawing diagonal stripes...\n");
    memset(framebuffer, 0xFF, SSD1680_BUFFER_SIZE);
    draw_stripes(framebuffer, 20);
    ssd1680_update(&display, framebuffer);
    printf("Done. Waiting 3 seconds...\n\n");
    sleep_ms(3000);

    // Demo 5: Rectangles
    printf("Demo 5: Drawing rectangles...\n");
    memset(framebuffer, 0xFF, SSD1680_BUFFER_SIZE);

    // Draw filled rectangles
    draw_rect(framebuffer, 10, 10, 80, 60, true, true);
    draw_rect(framebuffer, 100, 10, 80, 60, true, false);

    // Draw outlined rectangles
    draw_rect(framebuffer, 10, 80, 80, 60, false, true);
    draw_rect(framebuffer, 100, 80, 80, 60, false, true);

    // Draw some nested rectangles
    for (int i = 0; i < 5; i++) {
        draw_rect(framebuffer, 190 + i*8, 10 + i*8, 60 - i*16, 60 - i*16, false, true);
    }

    ssd1680_update(&display, framebuffer);
    printf("Done. Waiting 3 seconds...\n\n");
    sleep_ms(3000);

    // Demo 6: Final clear
    printf("Demo 6: Final clear to white...\n");
    memset(framebuffer, 0xFF, SSD1680_BUFFER_SIZE);
    ssd1680_update(&display, framebuffer);
    printf("Done.\n\n");

    printf("========================================\n");
    printf(" All demos completed successfully!\n");
    printf(" PSRAM: %u MB available\n", (unsigned int)(psram_size / (1024 * 1024)));
    printf(" Display: %dx%d pixels\n", SSD1680_WIDTH, SSD1680_HEIGHT);
    printf("========================================\n");

    // Main loop
    while (1) {
        tight_loop_contents();
    }

    return 0;
}
