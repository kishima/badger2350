#include "ssd1680_driver.h"

#include <cstdlib>
#include <cmath>
#include <cstring>

// Terminus bitmap font tables (ASCII 0x20-0x7F, 1 byte per row)
#include "terminus_8x16.h"
#include "terminus_16x32.h"

// RAM address constants
enum RAM_FLAGS {
    X_START   = 0x00,
    X_END     = 0x15,  // (176 / 8) - 1
    Y_START_H = 0x01,  // (264 >> 8)
    Y_START_L = 0x07,  // (264 & 0xff) - 1
    Y_END_H   = 0x00,
    Y_END_L   = 0x00,
};

// SSD1680 registers
enum reg {
    DOC      = 0x01,
    GDVC     = 0x03,
    SDVC     = 0x04,
    BTST     = 0x0C,
    DSM      = 0x10,
    DEM      = 0x11,
    SWR      = 0x12,
    ADUS     = 0x20,
    DUC1     = 0x21,
    DUC2     = 0x22,
    WRAM_BW  = 0x24,
    WRAM_R   = 0x26,
    READ_RAM = 0x27,
    WVCOM    = 0x2C,
    WLR      = 0x32,
    BWCTRL   = 0x3C,
    EOPT     = 0x3F,
    READ_RAM_OPT = 0x41,
    SRX      = 0x44,
    SRY      = 0x45,
    SRXC     = 0x4E,
    SRYC     = 0x4F,
};

// Framebuffer pointer: set to PSRAM or SRAM by init functions
static uint32_t *framebuffer = NULL;

static uint8_t __attribute__((section(".uninitialized_data")))
    backbuffer[(SSD1680Driver::WIDTH * SSD1680Driver::HEIGHT) / 8];

static void init_spi_and_display(spi_inst_t *spi, uint CS, uint DC, uint SCK, uint MOSI, uint BUSY, uint RESET) {
    spi_init(spi, 12'000'000);

    gpio_set_function(DC, GPIO_FUNC_SIO);
    gpio_set_dir(DC, GPIO_OUT);

    gpio_set_function(CS, GPIO_FUNC_SIO);
    gpio_set_dir(CS, GPIO_OUT);
    gpio_put(CS, 1);

    gpio_set_function(RESET, GPIO_FUNC_SIO);
    gpio_set_dir(RESET, GPIO_OUT);
    gpio_put(RESET, 1);

    gpio_set_function(BUSY, GPIO_FUNC_SIO);
    gpio_set_dir(BUSY, GPIO_IN);

    gpio_set_function(SCK,  GPIO_FUNC_SPI);
    gpio_set_function(MOSI, GPIO_FUNC_SPI);
}

void SSD1680Driver::init() {
    // Fallback: allocate framebuffer in SRAM (186KB - use only if PSRAM unavailable)
    framebuffer = (uint32_t *)malloc(WIDTH * HEIGHT * sizeof(uint32_t));
    init_spi_and_display(spi, CS, DC, SCK, MOSI, BUSY, RESET);
    setup();
    write_luts();
    clear();
}

void SSD1680Driver::init_with_buffer(uint32_t *fb) {
    framebuffer = fb;
    init_spi_and_display(spi, CS, DC, SCK, MOSI, BUSY, RESET);
    setup();
    write_luts();
    clear();
}

void SSD1680Driver::clear() {
    memset(framebuffer, 0xFF, WIDTH * HEIGHT * sizeof(uint32_t));
}

void SSD1680Driver::set_pixel(int x, int y, uint8_t value) {
    if (x < 0 || x >= WIDTH || y < 0 || y >= HEIGHT) return;
    uint32_t v = value;
    framebuffer[x + y * WIDTH] = (v << 16) | (v << 8) | v;
}

void SSD1680Driver::draw_bitmap(int x, int y, int w, int h, const uint32_t *rows, uint8_t color) {
    uint32_t c32 = ((uint32_t)color << 16) | ((uint32_t)color << 8) | color;
    uint32_t bg = 0x00FFFFFF; // white background
    for (int row = 0; row < h; row++) {
        int py = y + row;
        if (py < 0 || py >= HEIGHT) continue;
        uint32_t bits = rows[row];
        for (int col = 0; col < w; col++) {
            int px = x + col;
            if (px < 0 || px >= WIDTH) continue;
            // MSB = leftmost pixel
            if (bits & (1u << (31 - col))) {
                framebuffer[px + py * WIDTH] = c32;
            }
        }
    }
}

void SSD1680Driver::draw_text(int x, int y, const char *text, uint8_t color, int font_size, bool bold) {
    const uint8_t *font;
    int char_w, char_h, bytes_per_char;

    if (font_size == 32) {
        font = terminus_16x32;
        char_w = 16; char_h = 32;
        bytes_per_char = char_h * 2; // 16 bits wide = 2 bytes per row
    } else {
        // Default: 8x16
        font = terminus_8x16;
        char_w = 8; char_h = 16;
        bytes_per_char = char_h; // 8 bits wide = 1 byte per row
    }

    uint32_t c32 = ((uint32_t)color << 16) | ((uint32_t)color << 8) | color;
    int cx = x;

    while (*text) {
        uint8_t ch = (uint8_t)*text++;
        if (ch < 0x20 || ch > 0x7F) ch = '?';
        int idx = ch - 0x20;
        const uint8_t *glyph = font + idx * bytes_per_char;

        for (int row = 0; row < char_h; row++) {
            int py = y + row;
            if (py < 0 || py >= HEIGHT) continue;

            uint16_t bits;
            if (char_w == 16) {
                bits = ((uint16_t)glyph[row * 2] << 8) | glyph[row * 2 + 1];
            } else {
                bits = (uint16_t)glyph[row] << 8;
            }

            for (int col = 0; col < char_w; col++) {
                int px = cx + col;
                if (bits & (0x8000 >> col)) {
                    if (px >= 0 && px < WIDTH)
                        framebuffer[px + py * WIDTH] = c32;
                    if (bold && px + 1 >= 0 && px + 1 < WIDTH)
                        framebuffer[(px + 1) + py * WIDTH] = c32;
                }
            }
        }
        cx += char_w;
    }
}

// Draw 8bpp grayscale image (1 byte per pixel, 0=black 255=white)
void SSD1680Driver::draw_image(int x, int y, int w, int h, const uint8_t *data) {
    for (int row = 0; row < h; row++) {
        int py = y + row;
        if (py < 0 || py >= HEIGHT) continue;
        for (int col = 0; col < w; col++) {
            int px = x + col;
            if (px < 0 || px >= WIDTH) continue;
            uint8_t v = data[row * w + col];
            uint32_t v32 = ((uint32_t)v << 16) | ((uint32_t)v << 8) | v;
            framebuffer[px + py * WIDTH] = v32;
        }
    }
}

// Nearest-neighbor scaling
void SSD1680Driver::draw_image_scaled(int x, int y, int src_w, int src_h, const uint8_t *data, int dst_w, int dst_h) {
    for (int dy = 0; dy < dst_h; dy++) {
        int py = y + dy;
        if (py < 0 || py >= HEIGHT) continue;
        int sy = dy * src_h / dst_h;
        for (int dx = 0; dx < dst_w; dx++) {
            int px = x + dx;
            if (px < 0 || px >= WIDTH) continue;
            int sx = dx * src_w / dst_w;
            uint8_t v = data[sy * src_w + sx];
            uint32_t v32 = ((uint32_t)v << 16) | ((uint32_t)v << 8) | v;
            framebuffer[px + py * WIDTH] = v32;
        }
    }
}

bool SSD1680Driver::is_busy() {
    return gpio_get(BUSY);
}

void SSD1680Driver::busy_wait() {
    while (is_busy()) {
        tight_loop_contents();
    }
}

void SSD1680Driver::reset() {
    gpio_put(RESET, 0); sleep_ms(10);
    gpio_put(RESET, 1); sleep_ms(10);
    busy_wait();
}

bool SSD1680Driver::set_update_speed(int speed) {
    lut_repeat_count = (uint8_t)(3 - (speed & 3));
    write_luts();
    return true;
}

void SSD1680Driver::write_luts() {
    command(WLR, {
        0x40, 0x68, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0xA0, 0x65, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0xA8, 0x65, 0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0xAA, 0x65, 0x50, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    });

    data({0x02, 0x00, 0x00, 0x05, 0x0A, 0x00}); data(1, &this->lut_repeat_count);
    data({0x19, 0x19, 0x00, 0x02, 0x00, 0x00}); data(1, &this->lut_repeat_count);
    data({0x05, 0x0A, 0x00, 0x00, 0x00, 0x00}); data(1, &this->lut_repeat_count);

    data({
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x44, 0x42, 0x22, 0x22, 0x23, 0x32, 0x00, 0x00, 0x00
    });

    command(EOPT, {0x22});
    command(GDVC, {0x17});
    command(SDVC, {0x41, 0xAE, 0x32});
    command(WVCOM, {0x28});

    busy_wait();
}

void SSD1680Driver::setup() {
    reset();

    command(SWR);
    busy_wait();

    command(DOC, {Y_START_L, Y_START_H, 0});
    command(DEM, {0b001}); // x+ y-
    command(SRX, {X_START, X_END});
    command(SRY, {Y_START_L, Y_START_H, Y_END_L, Y_END_H});

    busy_wait();
}

void SSD1680Driver::update() {
    if (blocking) {
        busy_wait();
    }

    command(SRXC, {X_START});
    command(SRYC, {Y_START_L, Y_START_H});

    command(WRAM_R);
    memset(backbuffer, 0, sizeof(backbuffer));
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            uint bo_d = 7 - (y & 0b111);
            uint32_t fb_src = framebuffer[x + y * WIDTH];
            uint8_t src = ((fb_src & 0x00ff0000) >> 16) |
                          ((fb_src & 0x0000ff00) >> 8)  |
                          ((fb_src & 0x000000ff));
            src = ~(src >> 7) & 0b1;
            backbuffer[(y + x * HEIGHT) / 8] |= (src << bo_d);
        }
    }
    data(sizeof(backbuffer), (const uint8_t *)backbuffer);

    command(SRXC, {X_START});
    command(SRYC, {Y_START_L, Y_START_H});

    command(WRAM_BW);
    memset(backbuffer, 0, sizeof(backbuffer));
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            uint bo_d = 7 - (y & 0b111);
            uint32_t fb_src = framebuffer[x + y * WIDTH];
            uint8_t src = ((fb_src & 0x00ff0000) >> 16) |
                          ((fb_src & 0x0000ff00) >> 8)  |
                          ((fb_src & 0x000000ff));
            src = ~(src >> 6) & 0b1;
            backbuffer[(y + x * HEIGHT) / 8] |= (src << bo_d);
        }
    }
    data(sizeof(backbuffer), (const uint8_t *)backbuffer);

    command(BTST);
    command(DUC2, {0xC7});

    busy_wait();
    command(ADUS);

    if (blocking) {
        busy_wait();
    }
}

// --- Low-level SPI commands ---

void SSD1680Driver::command(uint8_t reg) {
    command(reg, 0, nullptr);
}

void SSD1680Driver::command(uint8_t reg, size_t len, const uint8_t *data) {
    gpio_put(CS, 0);

    gpio_put(DC, 0); // command mode
    spi_write_blocking(spi, &reg, 1);

    if (len > 0) {
        gpio_put(DC, 1); // data mode
        spi_write_blocking(spi, data, len);
    }

    gpio_put(CS, 1);
}

void SSD1680Driver::command(uint8_t reg, std::initializer_list<uint8_t> values) {
    command(reg, values.size(), values.begin());
}

void SSD1680Driver::data(size_t len, const uint8_t *data) {
    gpio_put(CS, 0);
    gpio_put(DC, 1); // data mode
    spi_write_blocking(spi, data, len);
    gpio_put(CS, 1);
}

void SSD1680Driver::data(std::initializer_list<uint8_t> values) {
    data(values.size(), values.begin());
}
