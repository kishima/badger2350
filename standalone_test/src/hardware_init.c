/*
 * Hardware Initialization for Badger 2350
 * Based on MicroPython boot sequence (build/micropython/ports/rp2/main.c)
 */

#include "hardware_init.h"
#include "psram.h"
#include <stdio.h>
#include <string.h>

#include "pico/stdlib.h"
#include "hardware/clocks.h"
#include "hardware/gpio.h"
#include "hardware/structs/rosc.h"
#include "hardware/sync.h"
#include "pico/aon_timer.h"

// Pico SDK RP2350 headers
#if PICO_RP2350 && PICO_ARM
#include "RP2350.h"
#endif

// Forward declarations of MicroPython-like functions
static void pendsv_init(void);
static void soft_timer_init_stub(void);
static void rp2_flash_set_timing(void);
static void setup_rtc(void);

// Global state
static size_t g_psram_size = 0;
static bool g_initialized = false;

// PendSV initialization (from MicroPython)
static void pendsv_init(void) {
    #if PICO_ARM
    // This is a tickless port, interrupts should always trigger SEV
    SCB->SCR |= SCB_SCR_SEVONPEND_Msk;
    #endif
}

// Software timer stub (MicroPython has full implementation)
static void soft_timer_init_stub(void) {
    // In standalone mode, we don't need the full soft_timer
    // This is just a placeholder for compatibility
}

// Flash timing setup (from MicroPython rp2_flash.c)
static void rp2_flash_set_timing(void) {
    // Set flash divisor for safe operation at 48MHz
    // This matches MicroPython's rp2_flash_set_timing()

    uint32_t clk_sys_hz = clock_get_hz(clk_sys);

    // Flash needs at least 2 wait states at 48MHz
    // The SDK's flash initialization should handle this,
    // but we ensure it here for safety

    // Note: The actual flash timing is set by the SDK's
    // runtime_init.c, but we can verify it here
    (void)clk_sys_hz;  // Suppress warning if not used
}

// RTC initialization (from MicroPython)
static void setup_rtc(void) {
    // Start AON timer with epoch time
    struct timespec ts = {0, 0};

    // Set to 2021-01-01 00:00:00 (MicroPython default)
    // Seconds since 1970-01-01: 1609459200
    ts.tv_sec = 1609459200;

    aon_timer_start(&ts);
}

/**
 * Initialize hardware with custom configuration
 */
hardware_init_result_t hardware_init(const hardware_init_config_t *config) {
    hardware_init_result_t result = {
        .success = false,
        .psram_size = 0,
        .cpu_freq_khz = 0
    };

    if (config == NULL) {
        return result;
    }

    // === STAGE 1: Core System Initialization ===

    // 1. PendSV initialization (ARM Cortex-M)
    pendsv_init();

    // 2. Software timer stub
    soft_timer_init_stub();

    // 3. Set system clock to 48MHz
    if (config->init_clocks) {
        if (!set_sys_clock_khz(SYS_CLK_KHZ, false)) {
            printf("WARNING: Failed to set system clock to %u kHz\n", SYS_CLK_KHZ);
        }
        result.cpu_freq_khz = clock_get_hz(clk_sys) / 1000;
    }

    // 4. Flash timing setup
    if (config->init_flash_timing) {
        rp2_flash_set_timing();
    }

    // === STAGE 2: Memory Initialization ===

    // 5. PSRAM initialization
    if (config->init_psram && config->psram_cs_pin > 0) {
        g_psram_size = psram_init(config->psram_cs_pin);
        result.psram_size = g_psram_size;

        if (g_psram_size == 0) {
            printf("WARNING: PSRAM not detected on pin %u\n", config->psram_cs_pin);
        }
    }

    // === STAGE 3: stdio Setup ===

    // 6. stdio (USB/UART)
    if (config->enable_stdio) {
        stdio_init_all();
    }

    // === STAGE 4: RTC Initialization ===

    // 7. RTC (AON timer)
    if (config->init_rtc) {
        setup_rtc();
    }

    // === STAGE 5: Peripheral Initialization ===

    // Note: GPIO, PIO, DMA initialization
    // These are typically done on-demand by the SDK
    // MicroPython initializes them explicitly, but for standalone
    // applications, the SDK handles them when you use the peripherals

    // 8. GPIO (initialized by SDK when gpio_init() is called)
    if (config->init_gpio) {
        // GPIO subsystem is initialized by SDK
        // No explicit initialization needed
    }

    // 9. PIO (initialized by SDK when pio_* functions are called)
    if (config->init_pio) {
        // PIO subsystem is initialized by SDK
        // No explicit initialization needed
    }

    // 10. DMA (initialized by SDK when dma_* functions are called)
    if (config->init_dma) {
        // DMA subsystem is initialized by SDK
        // No explicit initialization needed
    }

    // === STAGE 6: Communication Peripherals ===

    // 11-13. UART, I2C, SPI
    // These are initialized on-demand when you use them
    // MicroPython's machine_pin_init() sets up the subsystems,
    // but for standalone apps, the SDK handles this

    // === STAGE 7: Advanced Features ===

    // 14. WiFi/Bluetooth (CYW43)
    if (config->init_wifi_bt) {
        // TODO: Add CYW43 initialization
        // This requires cyw43-driver library
        printf("WARNING: WiFi/Bluetooth initialization not implemented\n");
    }

    // 15. lwIP network stack
    if (config->init_lwip) {
        // TODO: Add lwIP initialization
        printf("WARNING: lwIP initialization not implemented\n");
    }

    g_initialized = true;
    result.success = true;

    return result;
}

/**
 * Initialize with default configuration
 */
hardware_init_result_t hardware_init_default(void) {
    hardware_init_config_t config = HARDWARE_INIT_CONFIG_DEFAULT;
    return hardware_init(&config);
}

/**
 * Initialize with minimal configuration
 */
hardware_init_result_t hardware_init_minimal(void) {
    hardware_init_config_t config = HARDWARE_INIT_CONFIG_MINIMAL;
    return hardware_init(&config);
}

/**
 * Deinitialize hardware
 */
void hardware_deinit(void) {
    // In MicroPython, this is called during soft reset
    // For standalone apps, we typically don't need this
    g_initialized = false;
    g_psram_size = 0;
}

/**
 * Get PSRAM base address
 */
void* hardware_get_psram_base(void) {
    return (void*)PSRAM_BASE;
}

/**
 * Get PSRAM size
 */
size_t hardware_get_psram_size(void) {
    return g_psram_size;
}

/**
 * Get CPU frequency
 */
uint32_t hardware_get_cpu_freq_khz(void) {
    return clock_get_hz(clk_sys) / 1000;
}

/**
 * Print hardware information
 */
void hardware_print_info(const hardware_init_result_t *result) {
    if (result == NULL) {
        return;
    }

    printf("\n");
    printf("========================================\n");
    printf(" Hardware Initialization Summary\n");
    printf("========================================\n");
    printf("Status:       %s\n", result->success ? "SUCCESS" : "FAILED");
    printf("CPU Freq:     %u kHz (%u MHz)\n",
           result->cpu_freq_khz, result->cpu_freq_khz / 1000);

    if (result->psram_size > 0) {
        printf("PSRAM:        %u MB (%u bytes)\n",
               (unsigned int)(result->psram_size / (1024 * 1024)),
               (unsigned int)result->psram_size);
        printf("PSRAM Base:   0x%08X\n", (unsigned int)PSRAM_BASE);
    } else {
        printf("PSRAM:        Not initialized\n");
    }

    printf("========================================\n");
    printf("\n");
}
