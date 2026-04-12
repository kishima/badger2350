puts "Hello from PicoRuby on Badger 2350!"

# Rear white LEDs on
4.times do |pin|
  gpio_init_out(pin)
  gpio_write(pin, 1)
end

display = BadgerDisplay.new
puts "BadgerDisplay initialized (#{display.width}x#{display.height})"
display.set_update_speed(2)

$page = 0
$page_changed = true
PAGE_MAX = 3

def draw_page0(display)
  display.clear

  # Icon image (left side, scaled to 100x100)
  display.draw_image("icon", 4, 4, 100, 100)

  # Header text (right of image)
  display.draw_text(112, 8, "HELLO", 0, 16)
  display.draw_text(112, 24, "MY NAME IS", 0, 16)

  # Name (large, bold)
  display.draw_text(112, 50, "HOGEHOGE", 0, 32, 1)

  # Divider line
  264.times do |x|
    display.set_pixel(x, 108, 0)
  end

  # Info lines
  display.draw_text(8, 116, "Badger 2350 e-paper Badge", 0, 16)
  display.draw_text(8, 136, "4-gray | PSRAM | FemtoRuby", 0, 16)
  display.draw_text(8, 156, "UP/DOWN to switch pages", 0, 16)

  # Border
  w = display.width
  h = display.height
  w.times do |x|
    display.set_pixel(x, 0, 0)
    display.set_pixel(x, h - 1, 0)
  end
  h.times do |y|
    display.set_pixel(0, y, 0)
    display.set_pixel(w - 1, y, 0)
  end

  display.update
end

def draw_page1(display)
  display.clear

  # Image centered (display is 264x176)
  display.draw_image("landscape", (display.width - display.height) / 2, 0, display.height, display.height)

  display.update
end

def draw_page2(display)
  display.clear

  # Image scaled to full screen
  display.draw_image("landscape", 0, 0, display.width, display.height)

  display.update
end

def draw_page3(display)
  display.clear

  # Image scaled to full screen
  display.draw_image("landscape", 0, 0, display.width, display.height)

  display.update
end

# Initial draw
draw_page0(display)
puts "Page 0 displayed"

# Turn off rear LEDs
4.times do |pin|
  gpio_write(pin, 0)
end

while true
  if $page_changed
    $page_changed = false
    if $page == 0
      draw_page0(display)
    elsif $page == 1
      draw_page1(display)
    elsif $page == 2
      draw_page2(display)
    else
      draw_page3(display)
    end
    puts "Page #{$page} displayed"
  end
  sleep_ms 100
end
