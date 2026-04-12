#include <stdio.h>
#include <string.h>
#include "pico/stdlib.h"
#include "hardware/irq.h"

extern void mrbc_tick(void);

static struct repeating_timer hal_timer;

static bool hal_timer_cb(struct repeating_timer *t) {
    mrbc_tick();
    return true;
}

void hal_init(void) {
    add_repeating_timer_ms(1, hal_timer_cb, NULL, &hal_timer);
}

void hal_enable_irq(void) {
    irq_set_enabled(0, true);
}

void hal_disable_irq(void) {
    irq_set_enabled(0, false);
}

void hal_idle_cpu(void) {
    __asm volatile("wfi");
}

int hal_write(int fd, const void *buf, int nbytes) {
    const uint8_t *p = buf;
    for (int i = 0; i < nbytes; i++) {
        putchar(p[i]);
    }
    return nbytes;
}

int hal_flush(int fd) {
    fflush(stdout);
    return 0;
}

void hal_abort(const char *s) {
    if (s) hal_write(1, s, strlen(s));
    while (1) { __asm volatile("wfi"); }
}

int hal_getchar(void) {
    return getchar_timeout_us(0);
}
