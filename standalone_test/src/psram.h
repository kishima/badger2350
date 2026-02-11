/*
 * PSRAM Driver for RP2350
 * Standalone C version extracted from MicroPython
 */

#ifndef PSRAM_H
#define PSRAM_H

#include <stdint.h>
#include <stddef.h>
#include "pico/stdlib.h"

// PSRAM base address in XIP memory map
#define PSRAM_BASE 0x11000000

/**
 * Initialize PSRAM and detect size
 * @param cs_pin GPIO pin number for PSRAM chip select (Badger 2350: pin 8)
 * @return Detected PSRAM size in bytes, or 0 if not detected
 */
size_t psram_init(uint cs_pin);

#endif // PSRAM_H
