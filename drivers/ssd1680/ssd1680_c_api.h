#ifndef SSD1680_C_API_H
#define SSD1680_C_API_H

#ifdef __cplusplus
extern "C" {
#endif

#define SSD1680_WIDTH  264
#define SSD1680_HEIGHT 176

void ssd1680_init(void);
void ssd1680_init_with_psram(void *psram_base);
void ssd1680_clear(void);
void ssd1680_set_pixel(int x, int y, unsigned char value);
void ssd1680_draw_bitmap(int x, int y, int w, int h, const unsigned int *rows, unsigned char color);
void ssd1680_draw_text(int x, int y, const char *text, unsigned char color, int font_size, int bold);
void ssd1680_draw_image(int x, int y, int w, int h, const unsigned char *data);
void ssd1680_draw_image_scaled(int x, int y, int src_w, int src_h, const unsigned char *data, int dst_w, int dst_h);
int  ssd1680_find_and_draw_image(const char *name, int x, int y, int dst_w, int dst_h);
void ssd1680_update(void);
void ssd1680_busy_wait(void);
int  ssd1680_set_update_speed(int speed);
int  ssd1680_get_width(void);
int  ssd1680_get_height(void);

#ifdef __cplusplus
}
#endif

#endif
