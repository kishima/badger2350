#pragma once

#include <cstdint>
#include <cstddef>
#include <initializer_list>

#include "pico/stdlib.h"
#include "hardware/spi.h"
#include "hardware/gpio.h"

class SSD1680Driver {
public:
    static constexpr int WIDTH  = 264;
    static constexpr int HEIGHT = 176;

    SSD1680Driver() = default;
    ~SSD1680Driver() = default;

    void init();
    void init_with_buffer(uint32_t *fb);
    void clear();
    void set_pixel(int x, int y, uint8_t value);
    void draw_bitmap(int x, int y, int w, int h, const uint32_t *rows, uint8_t color);
    void draw_text(int x, int y, const char *text, uint8_t color, int font_size, bool bold = false);
    void draw_image(int x, int y, int w, int h, const uint8_t *data);
    void draw_image_scaled(int x, int y, int src_w, int src_h, const uint8_t *data, int dst_w, int dst_h);
    void update();
    void busy_wait();
    bool set_update_speed(int speed);

private:
    spi_inst_t *spi = spi0;

    static constexpr uint CS    = 17;
    static constexpr uint DC    = 20;
    static constexpr uint SCK   = 18;
    static constexpr uint MOSI  = 19;
    static constexpr uint BUSY  = 16;
    static constexpr uint RESET = 21;

    uint8_t lut_repeat_count = 1;
    bool inverted = true;
    bool blocking = true;

    void setup();
    void reset();
    void write_luts();
    bool is_busy();

    void command(uint8_t reg);
    void command(uint8_t reg, size_t len, const uint8_t *data);
    void command(uint8_t reg, std::initializer_list<uint8_t> values);
    void data(size_t len, const uint8_t *data);
    void data(std::initializer_list<uint8_t> values);
};
