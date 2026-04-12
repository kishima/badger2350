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
void ssd1680_update(void);
void ssd1680_busy_wait(void);
int  ssd1680_set_update_speed(int speed);
int  ssd1680_get_width(void);
int  ssd1680_get_height(void);

#ifdef __cplusplus
}
#endif

#endif
