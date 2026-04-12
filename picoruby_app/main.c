#include "pico/stdlib.h"
#include <stdio.h>
#include <string.h>
#include <mrubyc.h>
#include "hal.h"
#include "badger_display.h"
#include "hardware/powman.h"
#include "hardware/structs/usb.h"
#include "hardware/clocks.h"
#include "hardware/pll.h"
#include "hardware/vreg.h"
#include "hardware/resets.h"
#include "psram.h"

#include "main_task.c"
#include "input_task.c"

extern void mrbc_badger_display_init(mrbc_vm *vm, void *psram_fb);

#define HEAP_SIZE (200 * 1024)
static uint8_t heap_pool[HEAP_SIZE] __attribute__((aligned(8)));

static void c_puts(mrbc_vm *vm, mrbc_value *v, int argc) {
    if (argc >= 1 && v[1].tt == MRBC_TT_STRING) {
        printf("%s\n", (const char *)mrbc_string_cstr(&v[1]));
    } else if (argc >= 1 && v[1].tt == MRBC_TT_INTEGER) {
        printf("%lld\n", (long long)v[1].i);
    } else {
        printf("\n");
    }
    SET_NIL_RETURN();
}

static void c_gpio_init_out(mrbc_vm *vm, mrbc_value *v, int argc) {
    int pin = GET_INT_ARG(1);
    gpio_init(pin);
    gpio_set_dir(pin, GPIO_OUT);
    SET_NIL_RETURN();
}

static void c_gpio_write(mrbc_vm *vm, mrbc_value *v, int argc) {
    int pin = GET_INT_ARG(1);
    int val = GET_INT_ARG(2);
    gpio_put(pin, val != 0);
    SET_NIL_RETURN();
}

static void c_gpio_init_in(mrbc_vm *vm, mrbc_value *v, int argc) {
    int pin = GET_INT_ARG(1);
    int pull_up = (argc >= 2) ? GET_INT_ARG(2) : 0;
    gpio_init(pin);
    gpio_set_dir(pin, GPIO_IN);
    if (pull_up) gpio_pull_up(pin);
    SET_NIL_RETURN();
}

static void c_gpio_read(mrbc_vm *vm, mrbc_value *v, int argc) {
    int pin = GET_INT_ARG(1);
    SET_INT_RETURN(gpio_get(pin) ? 1 : 0);
}

// Button pins (active low with pull-up)
#define BTN_A     7
#define BTN_B     9
#define BTN_C    10
#define BTN_UP   11
#define BTN_DOWN  6

static const int button_pins[] = {BTN_A, BTN_B, BTN_C, BTN_UP, BTN_DOWN};

static void board_init_buttons(void) {
    for (int i = 0; i < 5; i++) {
        gpio_init(button_pins[i]);
        gpio_set_dir(button_pins[i], GPIO_IN);
        gpio_pull_up(button_pins[i]);
    }
}

// button_pressed?(pin) -> true if pressed (active low)
static void c_button_pressed(mrbc_vm *vm, mrbc_value *v, int argc) {
    int pin = GET_INT_ARG(1);
    SET_BOOL_RETURN(!gpio_get(pin));
}

// Power/status pins
#define VBUS_DETECT    12
#define SW_POWER_EN    27

static void board_init_power(void) {
    // Enable power supply (required for display and peripherals)
    gpio_init(SW_POWER_EN);
    gpio_set_dir(SW_POWER_EN, GPIO_OUT);
    gpio_put(SW_POWER_EN, 1);

    gpio_init(VBUS_DETECT);
    gpio_set_dir(VBUS_DETECT, GPIO_IN);
}

// vbus_connected? -> true if USB power present
static void c_vbus_connected(mrbc_vm *vm, mrbc_value *v, int argc) {
    SET_BOOL_RETURN(gpio_get(VBUS_DETECT));
}

// --- Power management (powman) ---

static void powman_prepare_off(void) {
    set_sys_clock_48mhz();

    reset_block_mask(RESETS_RESET_USBCTRL_BITS);
    unreset_block_mask_wait_blocking(RESETS_RESET_USBCTRL_BITS);
    usb_hw->muxing = USB_USB_MUXING_TO_PHY_BITS | USB_USB_MUXING_SOFTCON_BITS;
    usb_hw->main_ctrl = USB_MAIN_CTRL_CONTROLLER_EN_BITS;
    usb_hw->phy_direct = USB_USBPHY_DIRECT_TX_PD_BITS | USB_USBPHY_DIRECT_RX_PD_BITS |
                         USB_USBPHY_DIRECT_DM_PULLDN_EN_BITS | USB_USBPHY_DIRECT_DP_PULLDN_EN_BITS;

    powman_set_debug_power_request_ignored(true);
    powman_timer_start();
    powman_timer_set_ms(0);
}

static int powman_enter_off(void) {
    powman_power_state off_state = POWMAN_POWER_STATE_NONE;
    powman_power_state on_state = POWMAN_POWER_STATE_NONE;
    on_state = powman_power_state_with_domain_on(on_state, POWMAN_POWER_DOMAIN_SWITCHED_CORE);
    on_state = powman_power_state_with_domain_on(on_state, POWMAN_POWER_DOMAIN_XIP_CACHE);

    if (!powman_configure_wakeup_state(off_state, on_state)) {
        return -1;
    }

    powman_hw->boot[0] = 0;
    powman_hw->boot[1] = 0;
    powman_hw->boot[2] = 0;
    powman_hw->boot[3] = 0;

    powman_set_power_state(off_state);
    while (true) __asm volatile("wfi");
}

// shipping_mode - complete power off, wake only by reset
static void c_shipping_mode(mrbc_vm *vm, mrbc_value *v, int argc) {
    printf("Entering shipping mode...\n");

    gpio_put(SW_POWER_EN, false);

    // Turn off rear LEDs
    for (int i = 0; i <= 3; i++) gpio_put(i, false);

    powman_prepare_off();
    powman_enter_off();
}

// power_sleep - sleep until button press, wake = reboot
static void c_power_sleep(mrbc_vm *vm, mrbc_value *v, int argc) {
    int wake_pin = (argc >= 1) ? GET_INT_ARG(1) : BTN_A;
    printf("Sleeping... wake on GPIO %d\n", wake_pin);

    gpio_put(SW_POWER_EN, false);

    // Turn off rear LEDs
    for (int i = 0; i <= 3; i++) gpio_put(i, false);

    powman_prepare_off();

    gpio_init(wake_pin);
    gpio_set_dir(wake_pin, GPIO_IN);
    gpio_set_pulls(wake_pin, true, false);
    powman_enable_gpio_wakeup(0, wake_pin, false, false);

    powman_enter_off();
}

// PSRAM state (accessible from badger_display.c)
static void *psram_framebuffer = NULL;

int main() {
    stdio_init_all();
    sleep_ms(2000);

    printf("=== PicoRuby + Badger 2350 ===\n");

    // Show SRAM usage
    extern char __StackLimit, __bss_end__;
    uint32_t sram_used = (uint32_t)&__bss_end__;
    uint32_t sram_total = 520 * 1024;
    uint32_t stack_limit = (uint32_t)&__StackLimit;
    printf("SRAM: used ~%u KB, stack_limit=0x%08x, free ~%u KB / %u KB\n",
           (unsigned)(sram_used - 0x20000000) / 1024,
           (unsigned)stack_limit,
           (unsigned)(sram_total - (sram_used - 0x20000000)) / 1024,
           (unsigned)sram_total / 1024);

    // Initialize PSRAM (GPIO 8 = BW_PSRAM_CS)
    size_t psram_size = psram_init(8);
    if (psram_size > 0) {
        printf("PSRAM detected: %u bytes (%u KB)\n", (unsigned)psram_size, (unsigned)psram_size / 1024);
        psram_framebuffer = psram_get_base();
    } else {
        printf("PSRAM not detected, using SRAM framebuffer\n");
    }

    mrbc_init(heap_pool, HEAP_SIZE);
    printf("[1] mrbc_init done\n");

    mrbc_tcb *tcb_main = mrbc_create_task(main_task, 0);
    if (!tcb_main) {
        printf("ERROR: mrbc_create_task(main) failed\n");
        while(1) sleep_ms(1000);
    }
    mrbc_set_task_name(tcb_main, "main_task");

    mrbc_tcb *tcb_input = mrbc_create_task(input_task, 0);
    if (!tcb_input) {
        printf("ERROR: mrbc_create_task(input) failed\n");
        while(1) sleep_ms(1000);
    }
    mrbc_set_task_name(tcb_input, "input_task");
    printf("[2] tasks created (main + input)\n");

    mrbc_vm *vm = &tcb_main->vm;
    mrbc_define_method(vm, mrbc_class_object, "puts", c_puts);
    mrbc_define_method(vm, mrbc_class_object, "gpio_init_out", c_gpio_init_out);
    mrbc_define_method(vm, mrbc_class_object, "gpio_write", c_gpio_write);
    mrbc_define_method(vm, mrbc_class_object, "gpio_init_in", c_gpio_init_in);
    mrbc_define_method(vm, mrbc_class_object, "gpio_read", c_gpio_read);
    mrbc_define_method(vm, mrbc_class_object, "button_pressed?", c_button_pressed);
    mrbc_define_method(vm, mrbc_class_object, "vbus_connected?", c_vbus_connected);
    mrbc_define_method(vm, mrbc_class_object, "shipping_mode", c_shipping_mode);
    mrbc_define_method(vm, mrbc_class_object, "power_sleep", c_power_sleep);

    board_init_buttons();
    board_init_power();

    mrbc_badger_display_init(vm, psram_framebuffer);
    printf("[3] mrbc_badger_display_init done\n");

    printf("[4] mrbc_run starting...\n");
    mrbc_run();

    while (true) {
        printf("idle\n");
        sleep_ms(1000);
    }
    return 0;
}
