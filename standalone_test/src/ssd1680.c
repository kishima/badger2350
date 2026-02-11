/*
 * SSD1680 E-Paper Display Driver
 * Standalone C version for Badger 2350
 */

#include "ssd1680.h"
#include <string.h>

// RAM address configuration
#define X_START    0x00
#define X_END      0x15  // (176 / 8) - 1
#define Y_START_H  0x01  // (264 >> 8)
#define Y_START_L  0x07  // (264 & 0xff) - 1
#define Y_END_H    0x00
#define Y_END_L    0x00

// Internal functions
static void ssd1680_setup(ssd1680_t *display);

bool ssd1680_is_busy(ssd1680_t *display) {
    return gpio_get(display->pin_busy);
}

void ssd1680_busy_wait(ssd1680_t *display) {
    while (ssd1680_is_busy(display)) {
        tight_loop_contents();
    }
}

void ssd1680_reset(ssd1680_t *display) {
    gpio_put(display->pin_reset, 0);
    sleep_ms(10);
    gpio_put(display->pin_reset, 1);
    sleep_ms(10);
    ssd1680_busy_wait(display);
}

void ssd1680_command(ssd1680_t *display, uint8_t cmd, const uint8_t *data, size_t len) {
    gpio_put(display->pin_cs, 0);

    gpio_put(display->pin_dc, 0);  // Command mode
    spi_write_blocking(display->spi, &cmd, 1);

    if (len > 0 && data != NULL) {
        gpio_put(display->pin_dc, 1);  // Data mode
        spi_write_blocking(display->spi, data, len);
    }

    gpio_put(display->pin_cs, 1);
}

void ssd1680_data(ssd1680_t *display, const uint8_t *data, size_t len) {
    gpio_put(display->pin_cs, 0);
    gpio_put(display->pin_dc, 1);  // Data mode
    spi_write_blocking(display->spi, data, len);
    gpio_put(display->pin_cs, 1);
}

void ssd1680_write_luts(ssd1680_t *display) {
    // LUT data for VS L0-L4
    uint8_t lut_vs[] = {
        0x40, 0x68, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // VS L0
        0xA0, 0x65, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // VS L1
        0xA8, 0x65, 0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // VS L2
        0xAA, 0x65, 0x50, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // VS L3
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // VS L4
    };
    ssd1680_command(display, SSD1680_WLR, lut_vs, sizeof(lut_vs));

    // Phase data (Groups 0-11 + config)
    uint8_t phase_data[] = {
        // Group0
        0x02, 0x00, 0x00, 0x05, 0x0A, 0x00, display->lut_repeat_count,
        // Group1
        0x19, 0x19, 0x00, 0x02, 0x00, 0x00, display->lut_repeat_count,
        // Group2
        0x05, 0x0A, 0x00, 0x00, 0x00, 0x00, display->lut_repeat_count,
        // Groups 3-11 (unused)
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // Group3
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // Group4
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // Group5
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // Group6
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // Group7
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // Group8
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // Group9
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // Group10
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // Group11
        // Config
        0x44, 0x42, 0x22, 0x22, 0x23, 0x32, 0x00, 0x00, 0x00
    };
    ssd1680_data(display, phase_data, sizeof(phase_data));

    // Additional configuration
    uint8_t eopt = 0x22;
    ssd1680_command(display, SSD1680_EOPT, &eopt, 1);

    uint8_t gdvc = 0x17;
    ssd1680_command(display, SSD1680_GDVC, &gdvc, 1);

    uint8_t sdvc[] = {0x41, 0xAE, 0x32};
    ssd1680_command(display, SSD1680_SDVC, sdvc, 3);

    uint8_t wvcom = 0x28;
    ssd1680_command(display, SSD1680_WVCOM, &wvcom, 1);

    ssd1680_busy_wait(display);
}

static void ssd1680_setup(ssd1680_t *display) {
    ssd1680_reset(display);

    // Software reset
    ssd1680_command(display, SSD1680_SWR, NULL, 0);
    ssd1680_busy_wait(display);

    // Set gate driver output
    uint8_t doc_data[] = {Y_START_L, Y_START_H, 0};
    ssd1680_command(display, SSD1680_DOC, doc_data, 3);

    // Data entry mode: X+ Y-
    uint8_t dem_data = 0b001;
    ssd1680_command(display, SSD1680_DEM, &dem_data, 1);

    // Set RAM X/Y ranges
    uint8_t srx_data[] = {X_START, X_END};
    ssd1680_command(display, SSD1680_SRX, srx_data, 2);

    uint8_t sry_data[] = {Y_START_L, Y_START_H, Y_END_L, Y_END_H};
    ssd1680_command(display, SSD1680_SRY, sry_data, 4);

    ssd1680_busy_wait(display);
}

void ssd1680_init(ssd1680_t *display) {
    // Initialize SPI
    spi_init(display->spi, 12000000);  // 12MHz

    // Configure GPIO pins
    gpio_set_function(display->pin_dc, GPIO_FUNC_SIO);
    gpio_set_dir(display->pin_dc, GPIO_OUT);

    gpio_set_function(display->pin_cs, GPIO_FUNC_SIO);
    gpio_set_dir(display->pin_cs, GPIO_OUT);
    gpio_put(display->pin_cs, 1);

    gpio_set_function(display->pin_reset, GPIO_FUNC_SIO);
    gpio_set_dir(display->pin_reset, GPIO_OUT);
    gpio_put(display->pin_reset, 1);

    gpio_set_function(display->pin_busy, GPIO_FUNC_SIO);
    gpio_set_dir(display->pin_busy, GPIO_IN);

    gpio_set_function(display->pin_sck, GPIO_FUNC_SPI);
    gpio_set_function(display->pin_mosi, GPIO_FUNC_SPI);

    // Setup and configure display
    ssd1680_setup(display);
    ssd1680_write_luts(display);
}

void ssd1680_update(ssd1680_t *display, const uint8_t *framebuffer) {
    if (display->blocking) {
        ssd1680_busy_wait(display);
    }

    // Set RAM address counters
    uint8_t srxc = X_START;
    ssd1680_command(display, SSD1680_SRXC, &srxc, 1);

    uint8_t sryc[] = {Y_START_L, Y_START_H};
    ssd1680_command(display, SSD1680_SRYC, sryc, 2);

    // Write framebuffer to display RAM
    ssd1680_command(display, SSD1680_WRAM_BW, NULL, 0);
    ssd1680_data(display, framebuffer, SSD1680_BUFFER_SIZE);

    // Trigger display update
    ssd1680_command(display, SSD1680_BTST, NULL, 0);

    uint8_t duc2 = 0xC7;
    ssd1680_command(display, SSD1680_DUC2, &duc2, 1);

    ssd1680_busy_wait(display);

    ssd1680_command(display, SSD1680_ADUS, NULL, 0);

    if (display->blocking) {
        ssd1680_busy_wait(display);
    }
}

void ssd1680_clear(ssd1680_t *display) {
    uint8_t buffer[SSD1680_BUFFER_SIZE];
    memset(buffer, 0xFF, sizeof(buffer));  // 0xFF = white
    ssd1680_update(display, buffer);
}

void ssd1680_set_update_speed(ssd1680_t *display, uint8_t speed) {
    // 0=fast, 3=slow (ghost-free)
    display->lut_repeat_count = 3 - (speed & 3);
    ssd1680_write_luts(display);
}

void ssd1680_power_off(ssd1680_t *display) {
    ssd1680_busy_wait(display);
    // Power off command if needed
}
