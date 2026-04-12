#ifndef PSRAM_H_
#define PSRAM_H_

#include <stdint.h>
#include <stdlib.h>

#ifdef __cplusplus
extern "C" {
#endif

// Initialize PSRAM on the given CS pin (GPIO 8 for Badger 2350)
// Returns the size of detected PSRAM in bytes, or 0 if not found
size_t psram_init(uint32_t cs_pin);

// Update PSRAM timing after system clock change
void psram_update_timing(void);

// Get the base address of PSRAM in XIP address space
void *psram_get_base(void);

#ifdef __cplusplus
}
#endif

#endif
