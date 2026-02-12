/*
 * USB CDC Logger for Badger 2350
 * Provides logging functionality over USB CDC (Serial)
 */

#ifndef USB_LOGGER_H
#define USB_LOGGER_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <stdarg.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Initialize USB CDC logger
 * Must be called before using usb_log_*() functions
 */
void usb_logger_init(void);

/**
 * Check if USB CDC is connected and ready
 * @return true if CDC is ready to send data
 */
bool usb_logger_ready(void);

/**
 * Wait for USB CDC to be ready
 * @param timeout_ms Maximum time to wait in milliseconds (0 = wait forever)
 * @return true if CDC became ready, false if timeout
 */
bool usb_logger_wait_ready(uint32_t timeout_ms);

/**
 * Print formatted message to USB CDC
 * @param format printf-style format string
 */
void usb_log(const char *format, ...);

/**
 * Print formatted message with log level
 * @param level Log level string (e.g., "INFO", "ERROR", "DEBUG")
 * @param format printf-style format string
 */
void usb_log_level(const char *level, const char *format, ...);

/**
 * Convenience macros for common log levels
 */
#define usb_log_info(fmt, ...)    usb_log_level("INFO ", fmt, ##__VA_ARGS__)
#define usb_log_warn(fmt, ...)    usb_log_level("WARN ", fmt, ##__VA_ARGS__)
#define usb_log_error(fmt, ...)   usb_log_level("ERROR", fmt, ##__VA_ARGS__)
#define usb_log_debug(fmt, ...)   usb_log_level("DEBUG", fmt, ##__VA_ARGS__)

/**
 * Print raw data to USB CDC
 * @param data Pointer to data
 * @param len Length of data in bytes
 */
void usb_log_write(const uint8_t *data, size_t len);

/**
 * Flush USB CDC buffers
 * Forces pending data to be sent
 */
void usb_logger_flush(void);

/**
 * Task function to handle USB events
 * Should be called periodically (e.g., in main loop)
 */
void usb_logger_task(void);

#ifdef __cplusplus
}
#endif

#endif // USB_LOGGER_H
