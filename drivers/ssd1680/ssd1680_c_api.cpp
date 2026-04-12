#include "ssd1680_driver.h"
#include "ssd1680_c_api.h"
#include "image_registry.h"
#include <string.h>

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

void ssd1680_draw_text(int x, int y, const char *text, unsigned char color, int font_size, int bold) {
    driver.draw_text(x, y, text, color, font_size, bold != 0);
}

void ssd1680_draw_image(int x, int y, int w, int h, const unsigned char *data) {
    driver.draw_image(x, y, w, h, data);
}

void ssd1680_draw_image_scaled(int x, int y, int src_w, int src_h, const unsigned char *data, int dst_w, int dst_h) {
    driver.draw_image_scaled(x, y, src_w, src_h, data, dst_w, dst_h);
}

int ssd1680_find_and_draw_image(const char *name, int x, int y, int dst_w, int dst_h) {
    for (int i = 0; image_registry[i].name != NULL; i++) {
        if (strcmp(image_registry[i].name, name) == 0) {
            const badger_image_t *img = &image_registry[i];
            if (dst_w > 0 && dst_h > 0) {
                driver.draw_image_scaled(x, y, img->w, img->h, img->data, dst_w, dst_h);
            } else {
                driver.draw_image(x, y, img->w, img->h, img->data);
            }
            return 1;
        }
    }
    return 0;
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
