/*
 * Badger 2350 USB CDC Logger Demo
 * Demonstrates USB CDC logging to PC
 */

#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware_init.h"
#include "usb_logger.h"
#include "psram.h"

#define PSRAM_CS_PIN 8

int main() {
    // Hardware initialization
    hardware_init_config_t hw_config = HARDWARE_INIT_CONFIG_DEFAULT;
    hw_config.psram_cs_pin = PSRAM_CS_PIN;
    hardware_init_result_t hw_result = hardware_init(&hw_config);

    // Initialize USB CDC logger
    usb_logger_init();

    // Wait for USB CDC connection (10 second timeout)
    usb_logger_wait_ready(10000);

    // Send startup messages
    usb_log("\n\n");
    usb_log("========================================\n");
    usb_log(" Badger 2350 USB CDC Logger Demo\n");
    usb_log("========================================\n\n");

    usb_log_info("System initialized");
    usb_log_info("CPU Frequency: %u kHz", hw_result.cpu_freq_khz);

    if (hw_result.psram_size > 0) {
        usb_log_info("PSRAM: %u MB detected",
                    (unsigned int)(hw_result.psram_size / (1024 * 1024)));
    } else {
        usb_log_warn("PSRAM not detected!");
    }

    // Test logging with different levels
    usb_log_debug("This is a DEBUG message");
    usb_log_info("This is an INFO message");
    usb_log_warn("This is a WARNING message");
    usb_log_error("This is an ERROR message (for demonstration)");

    // Main loop with periodic logging
    uint32_t counter = 0;
    while (1) {
        usb_logger_task(); // Process USB events

        if (counter % 1000 == 0) {
            usb_log_info("Loop iteration: %u", counter);
        }

        counter++;
        sleep_ms(100);
    }

    return 0;
}
