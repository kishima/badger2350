/*
 * USB CDC Logger Implementation
 */

#include "usb_logger.h"
#include <stdio.h>
#include <string.h>
#include "pico/stdlib.h"
#include "pico/time.h"
#include "tusb.h"

#define USB_LOG_BUFFER_SIZE 256

static bool usb_initialized = false;

/**
 * Initialize USB CDC logger
 */
void usb_logger_init(void) {
    // stdio_init_all() already initializes TinyUSB
    // This is just a marker that we're ready to use logging
    usb_initialized = true;
}

/**
 * Check if USB CDC is ready
 */
bool usb_logger_ready(void) {
    if (!usb_initialized) {
        return false;
    }

    // Check if TinyUSB is initialized and CDC is connected
    return tud_cdc_connected();
}

/**
 * Wait for USB CDC to be ready
 */
bool usb_logger_wait_ready(uint32_t timeout_ms) {
    absolute_time_t timeout_time;

    if (timeout_ms == 0) {
        // Wait forever
        while (!usb_logger_ready()) {
            tud_task(); // Process USB events
            sleep_ms(10);
        }
        return true;
    } else {
        // Wait with timeout
        timeout_time = make_timeout_time_ms(timeout_ms);

        while (!usb_logger_ready()) {
            if (time_reached(timeout_time)) {
                return false; // Timeout
            }
            tud_task(); // Process USB events
            sleep_ms(10);
        }
        return true;
    }
}

/**
 * Print formatted message to USB CDC
 */
void usb_log(const char *format, ...) {
    if (!usb_logger_ready()) {
        return;
    }

    char buffer[USB_LOG_BUFFER_SIZE];
    va_list args;

    va_start(args, format);
    int len = vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);

    if (len > 0 && len < (int)sizeof(buffer)) {
        // Write to CDC
        tud_cdc_write(buffer, len);
        tud_cdc_write_flush();
    }
}

/**
 * Print formatted message with log level
 */
void usb_log_level(const char *level, const char *format, ...) {
    if (!usb_logger_ready()) {
        return;
    }

    char buffer[USB_LOG_BUFFER_SIZE];
    char message[USB_LOG_BUFFER_SIZE - 32]; // Reserve space for prefix
    va_list args;

    // Format the message
    va_start(args, format);
    vsnprintf(message, sizeof(message), format, args);
    va_end(args);

    // Get timestamp (milliseconds since boot)
    uint64_t time_ms = to_ms_since_boot(get_absolute_time());

    // Create log line with timestamp and level
    int len = snprintf(buffer, sizeof(buffer), "[%10llu] [%s] %s\r\n",
                      time_ms, level, message);

    if (len > 0 && len < (int)sizeof(buffer)) {
        tud_cdc_write(buffer, len);
        tud_cdc_write_flush();
    }
}

/**
 * Print raw data to USB CDC
 */
void usb_log_write(const uint8_t *data, size_t len) {
    if (!usb_logger_ready() || data == NULL || len == 0) {
        return;
    }

    tud_cdc_write(data, len);
    tud_cdc_write_flush();
}

/**
 * Flush USB CDC buffers
 */
void usb_logger_flush(void) {
    if (usb_logger_ready()) {
        tud_cdc_write_flush();
    }
}

/**
 * USB task handler
 */
void usb_logger_task(void) {
    tud_task(); // Process TinyUSB events
}
