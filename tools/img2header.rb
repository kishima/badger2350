#!/usr/bin/env ruby
# Convert an image file to a C header for Badger 2350 e-paper display.
#
# Usage:
#   ruby img2header.rb input.png output.h [--name varname] [--width W] [--height H]
#
# Requires: mini_magick gem (uses ImageMagick/GraphicsMagick CLI)
#   gem install mini_magick
#
# Output: C header with uint8_t array (1 byte per pixel, 4-level grayscale).
# Grayscale levels: 0 (black), 85 (dark gray), 170 (light gray), 255 (white).

require 'optparse'

begin
  require 'mini_magick'
rescue LoadError
  $stderr.puts "Error: mini_magick gem required. Install with: gem install mini_magick"
  exit 1
end

options = { name: 'badge_image', width: nil, height: nil }
parser = OptionParser.new do |opts|
  opts.banner = "Usage: #{$0} input.png output.h [options]"
  opts.on("--name NAME", "C variable name (default: badge_image)") { |v| options[:name] = v }
  opts.on("--width W", Integer, "Max width") { |v| options[:width] = v }
  opts.on("--height H", Integer, "Max height") { |v| options[:height] = v }
end
parser.parse!

if ARGV.size < 2
  puts parser.help
  exit 1
end

input_path = ARGV[0]
output_path = ARGV[1]
var_name = options[:name]

# Load and convert to grayscale
img = MiniMagick::Image.open(input_path)
img.colorspace("Gray")

# Resize if needed (maintain aspect ratio)
if options[:width] && options[:height]
  img.resize("#{options[:width]}x#{options[:height]}>")
end

w = img.width
h = img.height

# Extract grayscale pixels via RGB and average
rgb = img.get_pixels  # returns array of rows of [r,g,b]
raw = rgb.flatten.each_slice(3).map { |r, g, b| (r + g + b) / 3 }

# Quantize to 4 levels
pixels = raw.map do |v|
  if v < 64
    0       # black
  elsif v < 128
    85      # dark gray
  elsif v < 192
    170     # light gray
  else
    255     # white
  end
end

# Write C header
File.open(output_path, "w") do |f|
  f.puts "/* Generated from #{File.basename(input_path)} (#{w}x#{h}, 4-level grayscale) */"
  f.puts "#include <stdint.h>"
  f.puts
  f.puts "#define #{var_name.upcase}_WIDTH  #{w}"
  f.puts "#define #{var_name.upcase}_HEIGHT #{h}"
  f.puts
  f.puts "const uint8_t #{var_name}[#{w * h}] = {"

  h.times do |row|
    line = (0...w).map { |col| "0x%02x" % pixels[row * w + col] }.join(",")
    f.puts "  #{line}, // row #{row}"
  end

  f.puts "};"
end

puts "Converted: #{input_path} -> #{output_path} (#{w}x#{h}, #{pixels.size} bytes)"
