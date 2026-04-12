IMAGE_NAME = "badger2350-builder"
BUILD_DIR  = File.expand_path("build", __dir__)
PROJECT_DIR = File.expand_path(__dir__)
CCACHE_VOL = "badger-ccache"

desc "Build the Docker image"
task :image do
  sh "docker build -t #{IMAGE_NAME} #{PROJECT_DIR}"
end

desc "Build the PicoRuby firmware (alias for picoruby)"
task build: :picoruby

desc "Clean all build directories"
task :clean do
  [BUILD_DIR, PICORUBY_APP_BUILD_DIR, File.join(PROJECT_DIR, "lib", "picoruby", "build")].each do |dir|
    if Dir.exist?(dir)
      FileUtils.rm_rf(dir)
      puts "Cleaned: #{dir}"
    end
  end
end

desc "Clean and rebuild from scratch"
task rebuild: [:clean, :build]

PICORUBY_APP_DIR = File.join(PROJECT_DIR, "picoruby_app")
PICORUBY_APP_BUILD_DIR = File.join(PICORUBY_APP_DIR, "build")
PICO_SDK_PATH = "/project/lib/picoruby/mrbgems/picoruby-r2p2/lib/pico-sdk"

desc "Build PicoRuby app (CDC + e-paper)"
task :picoruby do
  ensure_image
  # Sync build config into submodule
  FileUtils.cp(
    File.join(PICORUBY_APP_DIR, "badger2350.rb"),
    File.join(PROJECT_DIR, "lib", "picoruby", "build_config", "badger2350.rb")
  )
  sh docker_run_picoruby_app
  uf2 = File.join(PICORUBY_APP_BUILD_DIR, "badger_picoruby.uf2")
  if File.exist?(uf2)
    puts "==> Built UF2 Complete: #{uf2}"
  end
end

desc "Open a shell in the build container"
task :shell do
  ensure_image
  FileUtils.mkdir_p(BUILD_DIR)
  ensure_ccache_volume
  sh docker_run("/bin/bash")
end

def ensure_ccache_volume
  uid = Process.uid
  gid = Process.gid
  system("docker run --rm --entrypoint chown -v #{CCACHE_VOL}:/ccache #{IMAGE_NAME} #{uid}:#{gid} /ccache")
end

def ensure_image
  unless system("docker image inspect #{IMAGE_NAME} > /dev/null 2>&1")
    puts "Image '#{IMAGE_NAME}' not found. Building..."
    Rake::Task[:image].invoke
  end
end

def docker_run(entrypoint = nil)
  uid = Process.uid
  gid = Process.gid

  cmd = ["docker", "run", "--rm"]
  cmd += ["--user", "#{uid}:#{gid}"]
  cmd += ["-v", "#{PROJECT_DIR}:/project"]
  cmd += ["-v", "#{BUILD_DIR}:/build"]
  cmd += ["-v", "#{CCACHE_VOL}:/ccache"]
  cmd += ["-e", "CCACHE_DIR=/ccache"]
  cmd += ["-e", "HOME=/tmp"]
  if entrypoint
    cmd += ["--entrypoint", entrypoint, "-it"]
  end
  cmd << IMAGE_NAME
  cmd.join(" ")
end

def docker_run_picoruby_app
  uid = Process.uid
  gid = Process.gid

  mruby_config = "badger2350"
  libmruby = "/project/lib/picoruby/build/#{mruby_config}/lib/libmruby.a"

  build_cmd = <<~SH.gsub("\n", " ")
    if [ ! -f #{libmruby} ]; then
      echo '==> Building PicoRuby (libmruby.a + picorbc)...';
      cd /project/lib/picoruby && MRUBY_CONFIG=#{mruby_config} rake;
      cd /project;
    else
      echo '==> libmruby.a exists, skipping.';
    fi &&
    cmake -S /project/picoruby_app -B /project/picoruby_app/build &&
    cmake --build /project/picoruby_app/build
  SH

  cmd = ["docker", "run", "--rm"]
  cmd += ["--user", "#{uid}:#{gid}"]
  cmd += ["-v", "#{PROJECT_DIR}:/project"]
  cmd += ["-e", "HOME=/tmp"]
  cmd += ["-e", "PICO_SDK_PATH=#{PICO_SDK_PATH}"]
  cmd += ["--entrypoint", "bash"]
  cmd << IMAGE_NAME
  cmd += ["-c", %Q("#{build_cmd}")]
  cmd.join(" ")
end
