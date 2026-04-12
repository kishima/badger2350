#ifndef BADGER_DISPLAY_H_
#define BADGER_DISPLAY_H_

#ifdef __cplusplus
extern "C" {
#endif

void BadgerDisplay_init(void);
void BadgerDisplay_init_with_psram(void *psram_base);
void BadgerDisplay_clear(void);
void BadgerDisplay_set_pixel(int x, int y, unsigned char value);
void BadgerDisplay_draw_bitmap(int x, int y, int w, int h, const unsigned int *rows, unsigned char color);
void BadgerDisplay_draw_text(int x, int y, const char *text, unsigned char color, int font_size, int bold);
void BadgerDisplay_draw_image(int x, int y, int w, int h, const unsigned char *data);
void BadgerDisplay_update(void);
void BadgerDisplay_busy_wait(void);
int  BadgerDisplay_set_update_speed(int speed);
int  BadgerDisplay_get_width(void);
int  BadgerDisplay_get_height(void);

#ifdef __cplusplus
}
#endif

#endif
