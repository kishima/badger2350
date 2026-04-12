puts "Hello from PicoRuby on Badger 2350!"

# Rear white LEDs on
4.times do |pin|
  gpio_init_out(pin)
  gpio_write(pin, 1)
end

display = BadgerDisplay.new
puts "BadgerDisplay initialized (#{display.width}x#{display.height})"
display.set_update_speed(2)

# --- Name Badge Demo ---
puts "Drawing name badge..."

display.clear

# Header bar (black background)
w = display.width
20.times do |y|
  w.times do |x|
    display.set_pixel(x, y, 0)
  end
end

# Header text (white on black)
display.draw_text(8, 2, "HELLO MY NAME IS", 255, 16)

# Name (large)
display.draw_text(20, 40, "PicoRuby", 0, 32)

# Divider line
w.times do |x|
  display.set_pixel(x, 80, 0)
end

# Info lines
display.draw_text(8, 90, "Badger 2350 Badge Demo", 0, 16)
display.draw_text(8, 110, "e-paper 264x176 4-gray", 0, 16)
display.draw_text(8, 135, "Powered by mruby/c VM", 0, 16)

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
puts "Badge displayed!"

# Turn off rear LEDs
4.times do |pin|
  gpio_write(pin, 0)
end

while true
  sleep 10
end
