puts "Hello from PicoRuby on Badger 2350!"

# Rear white LEDs on
4.times do |pin|
  gpio_init_out(pin)
  sleep_ms 500
  gpio_write(pin, 1)
end
puts "Rear LEDs ON"

display = BadgerDisplay.new
puts "BadgerDisplay initialized (#{display.width}x#{display.height})"

# Set fast update speed (0=SLOW, 1=NORMAL, 2=FAST, 3=TURBO)
display.set_update_speed(2)

w = display.width
h = display.height
loop_count = 0

while true
  puts "=== Demo loop #{loop_count} ==="

  # Demo 1: Clear screen
  puts "Demo 1: Clear screen"
  display.clear
  display.update
  sleep 2

  # Demo 2: Border rectangle
  puts "Demo 2: Border"
  w.times do |x|
    display.set_pixel(x, 0, 0)
    display.set_pixel(x, h - 1, 0)
  end
  h.times do |y|
    display.set_pixel(0, y, 0)
    display.set_pixel(w - 1, y, 0)
  end
  display.update
  sleep 3

  # Demo 3: Horizontal gradient
  puts "Demo 3: Gradient"
  display.clear
  h.times do |y|
    w.times do |x|
      v = (x * 255) / (w - 1)
      display.set_pixel(x, y, v)
    end
  end
  display.update
  sleep 3

  # Demo 4: Checkerboard pattern
  puts "Demo 4: Checkerboard"
  display.clear
  h.times do |y|
    w.times do |x|
      if (x / 8 + y / 8) % 2 == 0
        display.set_pixel(x, y, 0)
      else
        display.set_pixel(x, y, 255)
      end
    end
  end
  display.update
  sleep 3

  # Demo 5: Centered cross
  puts "Demo 5: Cross"
  display.clear
  cx = w / 2
  cy = h / 2
  w.times do |x|
    display.set_pixel(x, cy, 0)
  end
  h.times do |y|
    display.set_pixel(cx, y, 0)
  end
  display.update
  sleep 3

  loop_count += 1
end
