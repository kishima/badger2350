# Input task - button monitoring
# Runs concurrently with main_task via mrubyc scheduler
#
# === Button API ===
#   button_pressed?(pin)    # => true/false (active low)
#   BTN_A=7, BTN_B=9, BTN_C=10, BTN_UP=11, BTN_DOWN=6
#
# === GPIO API ===
#   gpio_init_out(pin)      # ピンを出力モードで初期化
#   gpio_write(pin, val)    # 出力 (0 or 1)
#   gpio_init_in(pin, 1)    # 入力モード初期化 (第2引数1でpull-up)
#   gpio_read(pin)          # => 0 or 1
#
# === Power API ===
#   vbus_connected?         # => true (USB接続時)
#   power_sleep             # スリープ (Aボタンで復帰=リブート)
#   power_sleep(pin)        # 指定ボタンで復帰
#   shipping_mode           # 完全電源オフ (リセットのみ復帰)
#
# === Rear LEDs (GPIO 0-3) ===
#   gpio_init_out(0); gpio_write(0, 1)  # LED0 点灯
#   gpio_write(0, 0)                    # LED0 消灯

BTN_A    = 7
BTN_B    = 9
BTN_C    = 10
BTN_UP   = 11
BTN_DOWN = 6

puts "[input] task started"

while true
  if button_pressed?(BTN_A)
    puts "[input] A pressed - entering shipping mode"
    sleep_ms 200
    shipping_mode
  end

  if button_pressed?(BTN_B)
    puts "[input] B pressed"
    sleep_ms 200
  end

  if button_pressed?(BTN_C)
    puts "[input] C pressed"
    sleep_ms 200
  end

  if button_pressed?(BTN_UP)
    $page = ($page - 1) % (PAGE_MAX + 1)
    $page_changed = true
    puts "[input] UP - page #{$page}"
    sleep_ms 300
  end

  if button_pressed?(BTN_DOWN)
    $page = ($page + 1) % (PAGE_MAX + 1)
    $page_changed = true
    puts "[input] DOWN - page #{$page}"
    sleep_ms 300
  end

  sleep_ms 50
end
