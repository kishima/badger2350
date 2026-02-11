/*
 * SSD1680 E-Paper Display Driver
 * Standalone C version for Badger 2350
 */

#ifndef SSD1680_H
#define SSD1680_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "pico/stdlib.h"
#include "hardware/spi.h"
#include "hardware/gpio.h"

// Display dimensions
#define SSD1680_WIDTH  264
#define SSD1680_HEIGHT 176

// Framebuffer size in bytes (1 bit per pixel)
#define SSD1680_BUFFER_SIZE ((SSD1680_WIDTH * SSD1680_HEIGHT) / 8)

// SSD1680 registers
typedef enum {
    SSD1680_DOC      = 0x01,  // Set Gate Driver Output
    SSD1680_GDVC     = 0x03,  // Gate level voltage control
    SSD1680_SDVC     = 0x04,  // Source driving voltage control
    SSD1680_BTST     = 0x0C,  // Booster soft start
    SSD1680_DSM      = 0x10,  // Deep sleep mode
    SSD1680_DEM      = 0x11,  // Data entry mode
    SSD1680_SWR      = 0x12,  // SW RESET
    SSD1680_ADUS     = 0x20,  // Activate display update
    SSD1680_DUC1     = 0x21,  // Display update control 1
    SSD1680_DUC2     = 0x22,  // Display update control 2
    SSD1680_WRAM_BW  = 0x24,  // Write RAM (Black White)
    SSD1680_WRAM_R   = 0x26,  // Write RAM (Red/Gray)
    SSD1680_WVCOM    = 0x2C,  // Write VCOM reg
    SSD1680_WLR      = 0x32,  // Write LUT register
    SSD1680_BWCTRL   = 0x3C,  // Border waveform control
    SSD1680_EOPT     = 0x3F,  // Option for LUT end
    SSD1680_SRX      = 0x44,  // Set RAM x start/end pos
    SSD1680_SRY      = 0x45,  // Set RAM y start/end pos
    SSD1680_SRXC     = 0x4E,  // Set RAM x counter
    SSD1680_SRYC     = 0x4F,  // Set RAM y counter
} ssd1680_register_t;

// Display configuration
typedef struct {
    spi_inst_t *spi;
    uint pin_cs;
    uint pin_dc;
    uint pin_sck;
    uint pin_mosi;
    uint pin_busy;
    uint pin_reset;
    uint8_t lut_repeat_count;  // 0=fast, 3=slow (ghost-free)
    bool blocking;
} ssd1680_t;

// Initialize display
void ssd1680_init(ssd1680_t *display);

// Reset display
void ssd1680_reset(ssd1680_t *display);

// Check if display is busy
bool ssd1680_is_busy(ssd1680_t *display);

// Wait for display to become ready
void ssd1680_busy_wait(ssd1680_t *display);

// Send command to display
void ssd1680_command(ssd1680_t *display, uint8_t cmd, const uint8_t *data, size_t len);

// Send data to display
void ssd1680_data(ssd1680_t *display, const uint8_t *data, size_t len);

// Write LUT (Look-Up Table)
void ssd1680_write_luts(ssd1680_t *display);

// Update display with framebuffer
void ssd1680_update(ssd1680_t *display, const uint8_t *framebuffer);

// Clear display (all white)
void ssd1680_clear(ssd1680_t *display);

// Set update speed (0=fast, 3=slow/ghost-free)
void ssd1680_set_update_speed(ssd1680_t *display, uint8_t speed);

// Power off display
void ssd1680_power_off(ssd1680_t *display);

#endif // SSD1680_H
