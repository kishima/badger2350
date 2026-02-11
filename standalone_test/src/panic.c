/*
 * Panic handler for standalone build
 */

#include "pico/stdlib.h"
#include <stdio.h>

void __printflike(1, 0) __attribute__((noreturn)) mp_pico_panic(const char *fmt, ...) {
    // Simple panic handler
    printf("PANIC: %s\n", fmt);
    while (1) {
        tight_loop_contents();
    }
}
