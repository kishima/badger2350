#include "ssd1680_driver.h"
#include "ssd1680_c_api.h"

static SSD1680Driver driver;

extern "C" {

void ssd1680_init(void) {
    driver.init();
}

void ssd1680_init_with_psram(void *psram_base) {
    driver.init_with_buffer((uint32_t *)psram_base);
}

void ssd1680_clear(void) {
    driver.clear();
}

void ssd1680_set_pixel(int x, int y, unsigned char value) {
    driver.set_pixel(x, y, value);
}

void ssd1680_draw_bitmap(int x, int y, int w, int h, const unsigned int *rows, unsigned char color) {
    driver.draw_bitmap(x, y, w, h, (const uint32_t *)rows, color);
}

void ssd1680_draw_text(int x, int y, const char *text, unsigned char color, int font_size) {
    driver.draw_text(x, y, text, color, font_size);
}

void ssd1680_update(void) {
    driver.update();
}

void ssd1680_busy_wait(void) {
    driver.busy_wait();
}

int ssd1680_set_update_speed(int speed) {
    return driver.set_update_speed(speed) ? 1 : 0;
}

int ssd1680_get_width(void) {
    return SSD1680Driver::WIDTH;
}

int ssd1680_get_height(void) {
    return SSD1680Driver::HEIGHT;
}

}
