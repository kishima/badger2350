#include "pico/stdlib.h"
#include <stdio.h>
#include <string.h>
#include <mrubyc.h>
#include "hal.h"
#include "badger_display.h"

#include "main_task.c"

extern void mrbc_badger_display_init(mrbc_vm *vm);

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

int main() {
    stdio_init_all();
    sleep_ms(2000);

    printf("=== PicoRuby + Badger 2350 ===\n");

    mrbc_init(heap_pool, HEAP_SIZE);
    printf("[1] mrbc_init done\n");

    mrbc_tcb *tcb_main = mrbc_create_task(main_task, 0);
    if (!tcb_main) {
        printf("ERROR: mrbc_create_task(main) failed\n");
        while(1) sleep_ms(1000);
    }
    mrbc_set_task_name(tcb_main, "main_task");
    printf("[2] task created\n");

    mrbc_vm *vm = &tcb_main->vm;
    mrbc_define_method(vm, mrbc_class_object, "puts", c_puts);
    mrbc_define_method(vm, mrbc_class_object, "gpio_init_out", c_gpio_init_out);
    mrbc_define_method(vm, mrbc_class_object, "gpio_write", c_gpio_write);
    mrbc_define_method(vm, mrbc_class_object, "gpio_init_in", c_gpio_init_in);
    mrbc_define_method(vm, mrbc_class_object, "gpio_read", c_gpio_read);
    mrbc_define_method(vm, mrbc_class_object, "button_pressed?", c_button_pressed);
    mrbc_define_method(vm, mrbc_class_object, "vbus_connected?", c_vbus_connected);

    board_init_buttons();
    board_init_power();

    mrbc_badger_display_init(vm);
    printf("[3] mrbc_badger_display_init done\n");

    printf("[4] mrbc_run starting...\n");
    mrbc_run();

    while (true) {
        printf("idle\n");
        sleep_ms(1000);
    }
    return 0;
}
