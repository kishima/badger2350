#!/usr/bin/env ruby
# Scan assets/ directory and generate C headers + image registry for firmware.
#
# Usage: ruby build_assets.rb <assets_dir> <output_dir>
#
# For each *.png / *.jpg in assets_dir:
#   - Generates gen/img_{name}.h via img2header.rb
#   - Generates gen/image_registry.h with lookup table

require 'fileutils'

SCRIPT_DIR = File.dirname(__FILE__)
IMG2HEADER = File.join(SCRIPT_DIR, "img2header.rb")

assets_dir = ARGV[0] || File.expand_path("../assets", SCRIPT_DIR)
output_dir = ARGV[1] || File.expand_path("../drivers/ssd1680/gen", SCRIPT_DIR)

FileUtils.mkdir_p(output_dir)

# Find all image files
images = Dir.glob(File.join(assets_dir, "*.{png,jpg,jpeg,bmp}")).sort

if images.empty?
  puts "No images found in #{assets_dir}"
  exit 0
end

entries = []

# Max image dimensions (fit within display 264x176, save flash)
MAX_W = 264
MAX_H = 176

images.each do |path|
  basename = File.basename(path, File.extname(path))
  # Sanitize name for C identifier: replace non-alnum with _
  c_name = "img_" + basename.gsub(/[^a-zA-Z0-9]/, "_").downcase
  header = File.join(output_dir, "#{c_name}.h")

  puts "Converting: #{File.basename(path)} -> #{c_name}.h"
  system("ruby", IMG2HEADER, path, header,
         "--name", c_name, "--width", MAX_W.to_s, "--height", MAX_H.to_s)

  entries << {
    ruby_name: basename.gsub(/[^a-zA-Z0-9]/, "_").downcase,
    c_name: c_name,
    width_def: c_name.upcase + "_WIDTH",
    height_def: c_name.upcase + "_HEIGHT",
  }
end

# Generate image_registry.h
registry_path = File.join(output_dir, "image_registry.h")
File.open(registry_path, "w") do |f|
  f.puts "/* Auto-generated image registry - do not edit */"
  f.puts "#ifndef IMAGE_REGISTRY_H_"
  f.puts "#define IMAGE_REGISTRY_H_"
  f.puts
  f.puts '#include <stdint.h>'
  f.puts '#include <stddef.h>'
  f.puts

  entries.each do |e|
    f.puts "#include \"#{e[:c_name]}.h\""
  end

  f.puts
  f.puts "typedef struct {"
  f.puts "  const char *name;"
  f.puts "  const uint8_t *data;"
  f.puts "  int w;"
  f.puts "  int h;"
  f.puts "} badger_image_t;"
  f.puts
  f.puts "static const badger_image_t image_registry[] = {"

  entries.each do |e|
    f.puts "    {\"#{e[:ruby_name]}\", #{e[:c_name]}, #{e[:width_def]}, #{e[:height_def]}},"
  end

  f.puts "    {NULL, NULL, 0, 0}"
  f.puts "};"
  f.puts
  f.puts "#endif"
end

puts "Generated: #{registry_path} (#{entries.size} images)"
