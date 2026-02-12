/*
 * Hardware Initialization for Badger 2350
 * Based on MicroPython boot sequence (build/micropython/ports/rp2/main.c)
 *
 * This provides the same hardware initialization as MicroPython
 * for standalone C/C++ applications.
 */

#ifndef HARDWARE_INIT_H
#define HARDWARE_INIT_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// System clock frequency in kHz
#ifndef SYS_CLK_KHZ
#define SYS_CLK_KHZ 48000
#endif

// Hardware initialization configuration
typedef struct {
    // Core initialization
    bool init_clocks;          // Set system clock to 48MHz
    bool init_flash_timing;    // Configure flash timing
    bool init_psram;           // Initialize PSRAM
    uint32_t psram_cs_pin;     // PSRAM chip select pin (typically 8)

    // Peripheral initialization
    bool init_gpio;            // Initialize GPIO subsystem
    bool init_pio;             // Initialize PIO blocks
    bool init_dma;             // Initialize DMA channels

    // Communication initialization
    bool init_uart;            // Initialize UART for debug
    bool init_i2c;             // Initialize I2C
    bool init_spi;             // Initialize SPI

    // Advanced features
    bool init_rtc;             // Initialize RTC (AON timer)
    bool init_wifi_bt;         // Initialize CYW43 WiFi/Bluetooth
    bool init_lwip;            // Initialize lwIP network stack

    // Debug output
    bool enable_stdio;         // Enable stdio (USB/UART)
} hardware_init_config_t;

// Default configuration (safe defaults)
#define HARDWARE_INIT_CONFIG_DEFAULT { \
    .init_clocks = true, \
    .init_flash_timing = true, \
    .init_psram = true, \
    .psram_cs_pin = 8, \
    .init_gpio = true, \
    .init_pio = true, \
    .init_dma = true, \
    .init_uart = true, \
    .init_i2c = false, \
    .init_spi = false, \
    .init_rtc = true, \
    .init_wifi_bt = false, \
    .init_lwip = false, \
    .enable_stdio = true, \
}

// Minimal configuration (only essentials)
#define HARDWARE_INIT_CONFIG_MINIMAL { \
    .init_clocks = true, \
    .init_flash_timing = true, \
    .init_psram = false, \
    .psram_cs_pin = 0, \
    .init_gpio = false, \
    .init_pio = false, \
    .init_dma = false, \
    .init_uart = false, \
    .init_i2c = false, \
    .init_spi = false, \
    .init_rtc = false, \
    .init_wifi_bt = false, \
    .init_lwip = false, \
    .enable_stdio = true, \
}

// Initialization results
typedef struct {
    bool success;              // Overall success
    size_t psram_size;         // PSRAM size in bytes (0 if not initialized)
    uint32_t cpu_freq_khz;     // Actual CPU frequency in kHz
} hardware_init_result_t;

/**
 * Initialize hardware with custom configuration
 *
 * @param config Pointer to configuration structure
 * @return Initialization result
 */
hardware_init_result_t hardware_init(const hardware_init_config_t *config);

/**
 * Initialize hardware with default configuration
 * Equivalent to MicroPython's main.c initialization
 *
 * @return Initialization result
 */
hardware_init_result_t hardware_init_default(void);

/**
 * Initialize hardware with minimal configuration
 * Only clock and flash timing
 *
 * @return Initialization result
 */
hardware_init_result_t hardware_init_minimal(void);

/**
 * Deinitialize hardware (for soft reset)
 */
void hardware_deinit(void);

/**
 * Get PSRAM base address
 * Only valid if PSRAM was initialized
 */
void* hardware_get_psram_base(void);

/**
 * Get PSRAM size
 * Returns 0 if PSRAM not initialized
 */
size_t hardware_get_psram_size(void);

/**
 * Get CPU frequency in kHz
 */
uint32_t hardware_get_cpu_freq_khz(void);

/**
 * Print hardware initialization summary
 */
void hardware_print_info(const hardware_init_result_t *result);

#ifdef __cplusplus
}
#endif

#endif // HARDWARE_INIT_H
