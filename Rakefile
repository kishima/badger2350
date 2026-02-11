# Badger 2350 Build Rakefile

desc "Build Docker image"
task :docker_build do
  sh "docker compose build"
end

desc "Start interactive shell in container"
task :shell do
  sh "docker compose run --rm badger-build /bin/bash"
end

desc "Prepare build environment (first-time setup)"
task :prepare do
  sh <<~SH
    docker compose run --rm badger-build /bin/bash -c '
      mkdir -p build && cd build
      source ../ci/micropython.sh
      ci_prepare_all
    '
  SH
end

desc "Configure CMake"
task :configure do
  sh <<~SH
    docker compose run --rm badger-build /bin/bash -c '
      cd build
      source ../ci/micropython.sh
      ci_cmake_configure
    '
  SH
end

desc "Build firmware"
task :build do
  sh <<~SH
    docker compose run --rm badger-build /bin/bash -c '
      cd build
      source ../ci/micropython.sh
      ci_cmake_build
    '
  SH
  puts "\nBuild complete!"
  puts "  - build/badger.uf2"
  puts "  - build/badger-with-filesystem.uf2"
end

desc "Full build (prepare + configure + build)"
task :all => [:prepare, :configure, :build]

desc "Clean build directory"
task :clean do
  sh "docker compose run --rm badger-build rm -rf build/build-badger"
end

desc "Remove all build artifacts"
task :clobber do
  sh "docker compose run --rm badger-build rm -rf build"
end

task :default => :build
