// PSRAM driver for Badger 2350 (APS6404L, 8MB, GPIO 8)
// Based on SparkFun sparkfun-pico sfe_psram.c (MIT License)
// Copyright (c) 2024 SparkFun Electronics

#include "psram.h"
#include "hardware/address_mapped.h"
#include "hardware/clocks.h"
#include "hardware/gpio.h"
#include "hardware/regs/addressmap.h"
#include "hardware/structs/qmi.h"
#include "hardware/structs/xip_ctrl.h"
#include "hardware/sync.h"
#include <stdio.h>

// Timing constants (femtoseconds for integer math)
#define SEC_TO_FS 1000000000000000ll

// max select pulse width = 8us, in units of 64 clock cycles
static const uint32_t PSRAM_MAX_SELECT_FS64 = 125000000;
// min deselect pulse width = 50ns
static const uint32_t PSRAM_MIN_DESELECT_FS = 50000000;
// max SCK freq at 3.3V
static const uint32_t PSRAM_MAX_SCK_HZ = 109000000;

// PSRAM SPI commands
#define PSRAM_CMD_QUAD_END     0xF5
#define PSRAM_CMD_QUAD_ENABLE  0x35
#define PSRAM_CMD_READ_ID      0x9F
#define PSRAM_CMD_RSTEN        0x66
#define PSRAM_CMD_RST          0x99
#define PSRAM_CMD_QUAD_READ    0xEB
#define PSRAM_CMD_QUAD_WRITE   0x38
#define PSRAM_CMD_NOOP         0xFF

#define PSRAM_KGD_ID           0x5D

// Detected PSRAM size (0 if not initialized)
static size_t psram_size_bytes = 0;

static size_t __no_inline_not_in_flash_func(get_psram_size)(void) {
    size_t psram_size = 0;
    uint32_t intr_stash = save_and_disable_interrupts();

    qmi_hw->direct_csr = 30 << QMI_DIRECT_CSR_CLKDIV_LSB | QMI_DIRECT_CSR_EN_BITS;

    while ((qmi_hw->direct_csr & QMI_DIRECT_CSR_BUSY_BITS) != 0) {}

    // Exit QPI quad mode
    qmi_hw->direct_csr |= QMI_DIRECT_CSR_ASSERT_CS1N_BITS;
    qmi_hw->direct_tx =
        QMI_DIRECT_TX_OE_BITS | QMI_DIRECT_TX_IWIDTH_VALUE_Q << QMI_DIRECT_TX_IWIDTH_LSB | PSRAM_CMD_QUAD_END;
    while ((qmi_hw->direct_csr & QMI_DIRECT_CSR_BUSY_BITS) != 0) {}
    (void)qmi_hw->direct_rx;
    qmi_hw->direct_csr &= ~(QMI_DIRECT_CSR_ASSERT_CS1N_BITS);

    // Read PSRAM ID
    qmi_hw->direct_csr |= QMI_DIRECT_CSR_ASSERT_CS1N_BITS;
    uint8_t kgd = 0;
    uint8_t eid = 0;
    for (size_t i = 0; i < 7; i++) {
        qmi_hw->direct_tx = (i == 0 ? PSRAM_CMD_READ_ID : PSRAM_CMD_NOOP);
        while ((qmi_hw->direct_csr & QMI_DIRECT_CSR_TXEMPTY_BITS) == 0) {}
        while ((qmi_hw->direct_csr & QMI_DIRECT_CSR_BUSY_BITS) != 0) {}
        if (i == 5)
            kgd = qmi_hw->direct_rx;
        else if (i == 6)
            eid = qmi_hw->direct_rx;
        else
            (void)qmi_hw->direct_rx;
    }

    qmi_hw->direct_csr &= ~(QMI_DIRECT_CSR_ASSERT_CS1N_BITS | QMI_DIRECT_CSR_EN_BITS);

    if (kgd == PSRAM_KGD_ID) {
        psram_size = 1024 * 1024;
        uint8_t size_id = eid >> 5;
        if (eid == 0x26 || size_id == 2)
            psram_size *= 8;
        else if (size_id == 0)
            psram_size *= 2;
        else if (size_id == 1)
            psram_size *= 4;
    }

    restore_interrupts(intr_stash);
    return psram_size;
}

static void __no_inline_not_in_flash_func(set_psram_timing)(void) {
    uint32_t sysHz = (uint32_t)clock_get_hz(clk_sys);
    volatile uint8_t clockDivider = (sysHz + PSRAM_MAX_SCK_HZ - 1) / PSRAM_MAX_SCK_HZ;

    uint32_t intr_stash = save_and_disable_interrupts();

    uint32_t fsPerCycle = SEC_TO_FS / sysHz;
    volatile uint8_t maxSelect = PSRAM_MAX_SELECT_FS64 / fsPerCycle;
    volatile uint8_t minDeselect = (PSRAM_MIN_DESELECT_FS + fsPerCycle - 1) / fsPerCycle;

    qmi_hw->m[1].timing =
        QMI_M1_TIMING_PAGEBREAK_VALUE_1024 << QMI_M1_TIMING_PAGEBREAK_LSB |
        3 << QMI_M1_TIMING_SELECT_HOLD_LSB |
        1 << QMI_M1_TIMING_COOLDOWN_LSB |
        1 << QMI_M1_TIMING_RXDELAY_LSB |
        maxSelect << QMI_M1_TIMING_MAX_SELECT_LSB |
        minDeselect << QMI_M1_TIMING_MIN_DESELECT_LSB |
        clockDivider << QMI_M1_TIMING_CLKDIV_LSB;

    restore_interrupts(intr_stash);
}

static size_t __no_inline_not_in_flash_func(setup_psram)(uint32_t cs_pin) {
    gpio_set_function(cs_pin, GPIO_FUNC_XIP_CS1);

    size_t psram_size = get_psram_size();
    if (psram_size == 0)
        return 0;

    uint32_t intr_stash = save_and_disable_interrupts();

    // Enable direct mode and send reset + quad enable
    qmi_hw->direct_csr = 30 << QMI_DIRECT_CSR_CLKDIV_LSB | QMI_DIRECT_CSR_EN_BITS;
    while ((qmi_hw->direct_csr & QMI_DIRECT_CSR_BUSY_BITS) != 0) {}

    for (uint8_t i = 0; i < 3; i++) {
        qmi_hw->direct_csr |= QMI_DIRECT_CSR_ASSERT_CS1N_BITS;
        if (i == 0)
            qmi_hw->direct_tx = PSRAM_CMD_RSTEN;
        else if (i == 1)
            qmi_hw->direct_tx = PSRAM_CMD_RST;
        else
            qmi_hw->direct_tx = PSRAM_CMD_QUAD_ENABLE;

        while ((qmi_hw->direct_csr & QMI_DIRECT_CSR_BUSY_BITS) != 0) {}
        qmi_hw->direct_csr &= ~(QMI_DIRECT_CSR_ASSERT_CS1N_BITS);
        for (size_t j = 0; j < 20; j++)
            asm("nop");
        (void)qmi_hw->direct_rx;
    }

    qmi_hw->direct_csr &= ~(QMI_DIRECT_CSR_ASSERT_CS1N_BITS | QMI_DIRECT_CSR_EN_BITS);

    restore_interrupts(intr_stash);
    set_psram_timing();
    intr_stash = save_and_disable_interrupts();

    // Configure QMI for quad-mode XIP access
    qmi_hw->m[1].rfmt =
        QMI_M1_RFMT_PREFIX_WIDTH_VALUE_Q << QMI_M1_RFMT_PREFIX_WIDTH_LSB |
        QMI_M1_RFMT_ADDR_WIDTH_VALUE_Q << QMI_M1_RFMT_ADDR_WIDTH_LSB |
        QMI_M1_RFMT_SUFFIX_WIDTH_VALUE_Q << QMI_M1_RFMT_SUFFIX_WIDTH_LSB |
        QMI_M1_RFMT_DUMMY_WIDTH_VALUE_Q << QMI_M1_RFMT_DUMMY_WIDTH_LSB |
        QMI_M1_RFMT_DUMMY_LEN_VALUE_24 << QMI_M1_RFMT_DUMMY_LEN_LSB |
        QMI_M1_RFMT_DATA_WIDTH_VALUE_Q << QMI_M1_RFMT_DATA_WIDTH_LSB |
        QMI_M1_RFMT_PREFIX_LEN_VALUE_8 << QMI_M1_RFMT_PREFIX_LEN_LSB |
        QMI_M1_RFMT_SUFFIX_LEN_VALUE_NONE << QMI_M1_RFMT_SUFFIX_LEN_LSB;

    qmi_hw->m[1].rcmd = PSRAM_CMD_QUAD_READ << QMI_M1_RCMD_PREFIX_LSB | 0 << QMI_M1_RCMD_SUFFIX_LSB;

    qmi_hw->m[1].wfmt =
        QMI_M1_WFMT_PREFIX_WIDTH_VALUE_Q << QMI_M1_WFMT_PREFIX_WIDTH_LSB |
        QMI_M1_WFMT_ADDR_WIDTH_VALUE_Q << QMI_M1_WFMT_ADDR_WIDTH_LSB |
        QMI_M1_WFMT_SUFFIX_WIDTH_VALUE_Q << QMI_M1_WFMT_SUFFIX_WIDTH_LSB |
        QMI_M1_WFMT_DUMMY_WIDTH_VALUE_Q << QMI_M1_WFMT_DUMMY_WIDTH_LSB |
        QMI_M1_WFMT_DUMMY_LEN_VALUE_NONE << QMI_M1_WFMT_DUMMY_LEN_LSB |
        QMI_M1_WFMT_DATA_WIDTH_VALUE_Q << QMI_M1_WFMT_DATA_WIDTH_LSB |
        QMI_M1_WFMT_PREFIX_LEN_VALUE_8 << QMI_M1_WFMT_PREFIX_LEN_LSB |
        QMI_M1_WFMT_SUFFIX_LEN_VALUE_NONE << QMI_M1_WFMT_SUFFIX_LEN_LSB;

    qmi_hw->m[1].wcmd = PSRAM_CMD_QUAD_WRITE << QMI_M1_WCMD_PREFIX_LSB | 0 << QMI_M1_WCMD_SUFFIX_LSB;

    // Enable writes to PSRAM via XIP
    xip_ctrl_hw->ctrl |= XIP_CTRL_WRITABLE_M1_BITS;

    restore_interrupts(intr_stash);
    return psram_size;
}

// --- Public API ---

size_t psram_init(uint32_t cs_pin) {
    psram_size_bytes = setup_psram(cs_pin);
    return psram_size_bytes;
}

void psram_update_timing(void) {
    set_psram_timing();
}

void *psram_get_base(void) {
    // PSRAM is mapped at XIP_BASE + flash_size (16MB)
    // On Badger 2350: flash = 16MB at 0x10000000, PSRAM starts at 0x11000000
    return (void *)(XIP_BASE + 0x1000000);
}
