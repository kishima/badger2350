#!/bin/bash
set -e

export TERM=${TERM:="xterm-256color"}
export HOME="${HOME:-/tmp}"

CI_PROJECT_ROOT=/project
CI_BUILD_ROOT=/build
PICORUBY_ROOT="$CI_PROJECT_ROOT/lib/picoruby"
R2P2_GEM_DIR="$PICORUBY_ROOT/mrbgems/picoruby-r2p2"
R2P2_CONFIG="r2p2-picoruby-pico2_w"
MRUBY_BUILD_PATH="$PICORUBY_ROOT/build/$R2P2_CONFIG"
BUILD_DIR="$CI_BUILD_ROOT/badger-picoruby"

export PICO_SDK_PATH="$R2P2_GEM_DIR/lib/pico-sdk"
export PICO_EXTRAS_PATH="$R2P2_GEM_DIR/lib/pico-extras"

# Stage 1: Build PicoRuby using R2P2's proven build config
echo "==> Stage 1: Building PicoRuby (libmruby.a) via R2P2 config..."
cd "$PICORUBY_ROOT"
if [ ! -f "$MRUBY_BUILD_PATH/lib/libmruby.a" ]; then
    MRUBY_CONFIG="$R2P2_CONFIG" PICORB_BOARD=pico2_w rake
else
    echo "    libmruby.a already exists, skipping."
fi
cd "$CI_PROJECT_ROOT"

PICORBC="$PICORUBY_ROOT/build/host/bin/picorbc"

# Stage 2: Build Badger firmware with CMake
echo "==> Stage 2: Building Badger firmware..."
cmake -S "$CI_PROJECT_ROOT" -B "$BUILD_DIR" \
    -DPICORUBY_ROOT="$PICORUBY_ROOT" \
    -DR2P2_GEM_DIR="$R2P2_GEM_DIR" \
    -DEXTRA_LIBRARY_PATH="$MRUBY_BUILD_PATH/lib" \
    -DEXTRA_INCLUDE_DIR="$MRUBY_BUILD_PATH/include" \
    -DMRUBY_CONFIG="$R2P2_CONFIG" \
    -DPICORB_VM_MRUBYC=1 \
    -DPICO_BOARD=pimoroni_badger2350 \
    -DPICO_BOARD_HEADER_DIRS="$CI_PROJECT_ROOT/board" \
    -DPICO_PLATFORM=rp2350 \
    -DPICO_CYW43_SUPPORTED=1 \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_C_COMPILER_LAUNCHER=ccache \
    -DCMAKE_CXX_COMPILER_LAUNCHER=ccache

ccache --zero-stats || true
cmake --build "$BUILD_DIR" -j "$(nproc)"
ccache --show-stats || true

# Copy output
OUTPUT_DIR="$CI_PROJECT_ROOT/output"
mkdir -p "$OUTPUT_DIR"

UF2_FILE=$(find "$BUILD_DIR" -maxdepth 1 -name "*.uf2" | head -1)
if [ -n "$UF2_FILE" ]; then
    cp "$UF2_FILE" "$OUTPUT_DIR/badger-picoruby.uf2"
    echo "==> Output: $OUTPUT_DIR/badger-picoruby.uf2"
fi

echo "==> Build complete!"
