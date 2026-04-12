#include "badger_display.h"
#include "ssd1680_c_api.h"

void BadgerDisplay_init(void) {
    ssd1680_init();
}

void BadgerDisplay_init_with_psram(void *psram_base) {
    ssd1680_init_with_psram(psram_base);
}

void BadgerDisplay_clear(void) {
    ssd1680_clear();
}

void BadgerDisplay_set_pixel(int x, int y, unsigned char value) {
    ssd1680_set_pixel(x, y, value);
}

void BadgerDisplay_update(void) {
    ssd1680_update();
}

void BadgerDisplay_busy_wait(void) {
    ssd1680_busy_wait();
}

int BadgerDisplay_set_update_speed(int speed) {
    return ssd1680_set_update_speed(speed);
}

int BadgerDisplay_get_width(void) {
    return ssd1680_get_width();
}

int BadgerDisplay_get_height(void) {
    return ssd1680_get_height();
}
