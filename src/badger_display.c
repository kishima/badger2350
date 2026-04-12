#include <mrubyc.h>
#include "badger_display.h"
#include "ssd1680_c_api.h"

// PSRAM framebuffer pointer (set by mrbc_badger_display_init)
static void *s_psram_fb = NULL;

/*
 * BadgerDisplay.new
 */
static void
c_new(mrbc_vm *vm, mrbc_value *v, int argc)
{
  mrbc_value instance = mrbc_instance_new(vm, v[0].cls, 0);
  if (s_psram_fb) {
    BadgerDisplay_init_with_psram(s_psram_fb);
  } else {
    BadgerDisplay_init();
  }
  SET_RETURN(instance);
}

/*
 * BadgerDisplay#clear
 */
static void
c_clear(mrbc_vm *vm, mrbc_value *v, int argc)
{
  BadgerDisplay_clear();
  SET_NIL_RETURN();
}

/*
 * BadgerDisplay#set_pixel(x, y, value)
 */
static void
c_set_pixel(mrbc_vm *vm, mrbc_value *v, int argc)
{
  int x = GET_INT_ARG(1);
  int y = GET_INT_ARG(2);
  int val = GET_INT_ARG(3);
  BadgerDisplay_set_pixel(x, y, (unsigned char)val);
  SET_NIL_RETURN();
}

/*
 * BadgerDisplay#draw_bitmap(x, y, w, h, data, color)
 */
static void
c_draw_bitmap(mrbc_vm *vm, mrbc_value *v, int argc)
{
  int x = GET_INT_ARG(1);
  int y = GET_INT_ARG(2);
  int w = GET_INT_ARG(3);
  int h = GET_INT_ARG(4);
  mrbc_value data = v[5];
  int color = GET_INT_ARG(6);

  if (data.tt != MRBC_TT_ARRAY) {
    SET_NIL_RETURN();
    return;
  }

  int len = mrbc_array_size(&data);
  unsigned int rows[64];
  if (len > 64) len = 64;
  for (int i = 0; i < len; i++) {
    mrbc_value item = mrbc_array_get(&data, i);
    rows[i] = (unsigned int)item.i;
  }

  BadgerDisplay_draw_bitmap(x, y, w, h, rows, (unsigned char)color);
  SET_NIL_RETURN();
}

/*
 * BadgerDisplay#draw_text(x, y, text, color, font_size)
 */
static void
c_draw_text(mrbc_vm *vm, mrbc_value *v, int argc)
{
  int x = GET_INT_ARG(1);
  int y = GET_INT_ARG(2);
  const char *text = (const char *)GET_STRING_ARG(3);
  int color = GET_INT_ARG(4);
  int font_size = (argc >= 5) ? GET_INT_ARG(5) : 16;
  int bold = (argc >= 6) ? GET_INT_ARG(6) : 0;
  BadgerDisplay_draw_text(x, y, text, (unsigned char)color, font_size, bold);
  SET_NIL_RETURN();
}

/*
 * BadgerDisplay#draw_image(name, x, y [, dest_w, dest_h])
 *   name: String (asset name, e.g. "icon")
 *   x, y: position
 *   dest_w, dest_h: optional scaling dimensions
 */
static void
c_draw_image(mrbc_vm *vm, mrbc_value *v, int argc)
{
  const char *name = (const char *)GET_STRING_ARG(1);
  int x = GET_INT_ARG(2);
  int y = GET_INT_ARG(3);
  int dw = (argc >= 4) ? GET_INT_ARG(4) : 0;
  int dh = (argc >= 5) ? GET_INT_ARG(5) : 0;
  ssd1680_find_and_draw_image(name, x, y, dw, dh);
  SET_NIL_RETURN();
}

/*
 * BadgerDisplay#update
 */
static void
c_update(mrbc_vm *vm, mrbc_value *v, int argc)
{
  BadgerDisplay_update();
  SET_NIL_RETURN();
}

/*
 * BadgerDisplay#set_update_speed(speed)
 */
static void
c_set_update_speed(mrbc_vm *vm, mrbc_value *v, int argc)
{
  int speed = GET_INT_ARG(1);
  BadgerDisplay_set_update_speed(speed);
  SET_NIL_RETURN();
}

/*
 * BadgerDisplay#width
 */
static void
c_width(mrbc_vm *vm, mrbc_value *v, int argc)
{
  SET_INT_RETURN(BadgerDisplay_get_width());
}

/*
 * BadgerDisplay#height
 */
static void
c_height(mrbc_vm *vm, mrbc_value *v, int argc)
{
  SET_INT_RETURN(BadgerDisplay_get_height());
}

void
mrbc_badger_display_init(mrbc_vm *vm, void *psram_fb)
{
  s_psram_fb = psram_fb;

  mrbc_class *cls = mrbc_define_class(vm, "BadgerDisplay", mrbc_class_object);

  mrbc_define_method(vm, cls, "new", c_new);
  mrbc_define_method(vm, cls, "clear", c_clear);
  mrbc_define_method(vm, cls, "set_pixel", c_set_pixel);
  mrbc_define_method(vm, cls, "draw_bitmap", c_draw_bitmap);
  mrbc_define_method(vm, cls, "draw_text", c_draw_text);
  mrbc_define_method(vm, cls, "draw_image", c_draw_image);
  mrbc_define_method(vm, cls, "update", c_update);
  mrbc_define_method(vm, cls, "set_update_speed", c_set_update_speed);
  mrbc_define_method(vm, cls, "width", c_width);
  mrbc_define_method(vm, cls, "height", c_height);
}
