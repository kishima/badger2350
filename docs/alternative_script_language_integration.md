# 別のスクリプト言語を起動する方法

このドキュメントでは、MicroPythonの代わりに別のスクリプト言語（例：Lua、JavaScript、mruby など）をBadger 2350で起動する方法について説明します。

## 目次
- [基本戦略](#基本戦略)
- [ハードウェア初期化の再利用](#ハードウェア初期化の再利用)
- [実装アプローチ](#実装アプローチ)
- [具体例：Luaの統合](#具体例luaの統合)
- [ビルドシステムの変更](#ビルドシステムの変更)

---

## 基本戦略

別のスクリプト言語を起動する場合、以下の2つの要素を分離して考えることが重要です：

1. **ハードウェア初期化コード** - 必ず実行が必要
2. **スクリプト言語実行環境** - 置き換え可能

### アーキテクチャ概念図

```
ハードウェアパワーオン
    ↓
┌─────────────────────────────────────────────────┐
│ 共通ハードウェア初期化レイヤー                     │
│ (必須 - すべての言語で共通)                        │
├─────────────────────────────────────────────────┤
│ ・システムクロック設定                             │
│ ・PSRAM初期化                                     │
│ ・フラッシュ設定                                   │
│ ・UART/シリアル初期化                             │
│ ・WiFi/Bluetoothチップ初期化                      │
│ ・GPIO、PIO、DMA初期化                            │
│ ・ファイルシステム初期化                           │
└─────────────────────────────────────────────────┘
    ↓
┌─────────────────────────────────────────────────┐
│ スクリプト言語選択レイヤー                         │
│ (切り替え可能)                                     │
├─────────────────────────────────────────────────┤
│  ┌─────────┐  ┌─────────┐  ┌─────────┐        │
│  │MicroPython│  │  Lua    │  │JavaScript│       │
│  │   VM     │  │   VM    │  │   VM     │        │
│  └─────────┘  └─────────┘  └─────────┘         │
└─────────────────────────────────────────────────┘
    ↓
┌─────────────────────────────────────────────────┐
│ スクリプト実行                                     │
├─────────────────────────────────────────────────┤
│ ・boot.{py|lua|js}                               │
│ ・main.{py|lua|js}                               │
│ ・REPL                                            │
└─────────────────────────────────────────────────┘
```

---

## ハードウェア初期化の再利用

現在の[main.c](../build/micropython/ports/rp2/main.c)からハードウェア初期化部分を抽出し、共通レイヤーとして再利用します。

### 必須の初期化処理（main.c:85-182より）

以下の初期化処理は**どのスクリプト言語を使用する場合でも必須**です：

```c
// 共通ハードウェア初期化関数の例
void hardware_init(void) {
    // 1. 割り込みとタイマー
    pendsv_init();
    soft_timer_init();

    // 2. システムクロック（48MHz）
    set_sys_clock_khz(SYS_CLK_KHZ, false);

    // 3. ボード固有の早期初期化
    #ifdef MICROPY_BOARD_STARTUP
    MICROPY_BOARD_STARTUP();
    #endif

    // 4. フラッシュタイミング設定
    rp2_flash_set_timing();

    // 5. PSRAM初期化（重要！）
    #if defined(MICROPY_HW_ENABLE_PSRAM) && MICROPY_HW_ENABLE_PSRAM
    uint32_t psram_size = psram_init(MICROPY_HW_PSRAM_CS_PIN);
    #endif

    // 6. UART/シリアル通信
    #if defined(MICROPY_HW_ENABLE_UART_REPL)
    setup_default_uart();
    mp_uart_init();  // または汎用UART初期化関数
    #endif

    // 7. RTC初期化
    aon_timer_start();
    mp_hal_time_ns_set_from_rtc();

    // 8. GPIO初期化
    machine_pin_init();  // または汎用GPIO初期化関数

    // 9. PIO初期化
    rp2_pio_init();

    // 10. DMA初期化
    rp2_dma_init();

    // 11. WiFi/Bluetooth初期化
    #if defined(MICROPY_PY_NETWORK_CYW43) || defined(MICROPY_PY_BLUETOOTH_CYW43)
    cyw43_init(&cyw43_state);
    cyw43_irq_init();
    #endif

    // 12. ネットワークスタック初期化
    #if defined(MICROPY_PY_LWIP)
    lwip_init();
    mdns_resp_init();
    #endif

    // 13. ボード固有の後期初期化
    #ifdef MICROPY_BOARD_EARLY_INIT
    MICROPY_BOARD_EARLY_INIT();
    #endif
}
```

---

## 実装アプローチ

### アプローチ1: 完全置き換え（推奨）

MicroPython VMを完全に別の言語VMに置き換える方法。

#### ディレクトリ構造

```
kishima_badger2350/
├── common/
│   ├── hardware_init.c      ← 共通HW初期化コード
│   ├── hardware_init.h
│   ├── filesystem_init.c    ← ファイルシステム初期化
│   └── repl_uart.c          ← UART/REPL共通コード
├── micropython/             ← 既存MicroPythonポート
│   └── main.c
├── lua/                     ← 新しいLuaポート
│   ├── main.c               ← Lua用メイン関数
│   ├── lua_binding.c        ← HWバインディング
│   └── CMakeLists.txt
├── javascript/              ← 新しいJavaScriptポート
│   ├── main.c
│   └── ...
└── CMakeLists.txt           ← 言語選択ビルドオプション
```

#### 新しいmain.c の構造

```c
// lua/main.c の例

#include "common/hardware_init.h"
#include "lua.h"
#include "lualib.h"
#include "lauxlib.h"

int main(void) {
    // ========================================
    // ステージ1: 共通ハードウェア初期化
    // ========================================
    hardware_init();

    // ========================================
    // ステージ2: Lua VM 初期化
    // ========================================
    lua_State *L = luaL_newstate();
    luaL_openlibs(L);

    // ========================================
    // ステージ3: ハードウェアバインディング登録
    // ========================================
    // GPIO, PIO, DMA, WiFi などをLuaから使えるように
    register_gpio_bindings(L);
    register_pio_bindings(L);
    register_dma_bindings(L);
    register_wifi_bindings(L);
    register_bluetooth_bindings(L);

    // ========================================
    // ステージ4: ファイルシステム初期化
    // ========================================
    filesystem_init();

    // ========================================
    // ステージ5: ブートスクリプト実行
    // ========================================
    for(;;) {  // ソフトリセットループ
        // boot.lua 実行
        if (file_exists("/boot.lua")) {
            luaL_dofile(L, "/boot.lua");
        }

        // main.lua 実行
        if (file_exists("/main.lua")) {
            luaL_dofile(L, "/main.lua");
        }

        // ========================================
        // ステージ6: REPL実行
        // ========================================
        lua_repl(L);

        // ソフトリセット処理
        lua_close(L);
        hardware_deinit();

        // 再起動
    }

    return 0;
}
```

---

### アプローチ2: ハイブリッド方式

MicroPythonとLuaを共存させる方法（高度）。

```c
int main(void) {
    hardware_init();

    // ビルド時設定またはフラッシュ内の設定ファイルで言語選択
    ScriptLanguage lang = read_language_config();

    switch(lang) {
        case LANG_PYTHON:
            run_micropython();
            break;
        case LANG_LUA:
            run_lua();
            break;
        case LANG_JAVASCRIPT:
            run_javascript();
            break;
    }

    return 0;
}
```

---

## 具体例：Luaの統合

### 1. 必要なファイル

#### common/hardware_init.h
```c
#ifndef HARDWARE_INIT_H
#define HARDWARE_INIT_H

#include <stdint.h>

// ハードウェア初期化
void hardware_init(void);
void hardware_deinit(void);

// 個別初期化関数
void init_clocks(void);
void init_psram(void);
void init_uart(void);
void init_gpio(void);
void init_pio(void);
void init_dma(void);
void init_wifi_bt(void);
void init_filesystem(void);

// ハードウェア情報取得
uint32_t get_psram_size(void);
uint32_t get_flash_size(void);
uint32_t get_cpu_freq(void);

#endif // HARDWARE_INIT_H
```

#### common/hardware_init.c
```c
#include "hardware_init.h"
#include "hardware/clocks.h"
#include "pico/stdlib.h"
// ... 他の必要なインクルード

void hardware_init(void) {
    init_clocks();
    init_psram();
    init_uart();
    init_gpio();
    init_pio();
    init_dma();
    init_wifi_bt();
    init_filesystem();
}

void init_clocks(void) {
    set_sys_clock_khz(48000, false);
}

void init_psram(void) {
    #if defined(MICROPY_HW_ENABLE_PSRAM)
    psram_init(MICROPY_HW_PSRAM_CS_PIN);
    #endif
}

// ... 他の初期化関数の実装
```

### 2. Luaバインディング例

#### lua/lua_gpio.c
```c
#include "lua.h"
#include "lauxlib.h"
#include "hardware/gpio.h"

// GPIO.init(pin, mode)
static int l_gpio_init(lua_State *L) {
    int pin = luaL_checkinteger(L, 1);
    int mode = luaL_checkinteger(L, 2);

    gpio_init(pin);
    if (mode == 0) {
        gpio_set_dir(pin, GPIO_IN);
    } else {
        gpio_set_dir(pin, GPIO_OUT);
    }

    return 0;
}

// GPIO.set(pin, value)
static int l_gpio_set(lua_State *L) {
    int pin = luaL_checkinteger(L, 1);
    int value = luaL_checkinteger(L, 2);

    gpio_put(pin, value);

    return 0;
}

// GPIO.get(pin)
static int l_gpio_get(lua_State *L) {
    int pin = luaL_checkinteger(L, 1);

    int value = gpio_get(pin);
    lua_pushinteger(L, value);

    return 1;
}

// モジュール登録
static const luaL_Reg gpio_funcs[] = {
    {"init", l_gpio_init},
    {"set", l_gpio_set},
    {"get", l_gpio_get},
    {NULL, NULL}
};

int luaopen_gpio(lua_State *L) {
    luaL_newlib(L, gpio_funcs);
    return 1;
}

void register_gpio_bindings(lua_State *L) {
    luaL_requiref(L, "GPIO", luaopen_gpio, 1);
    lua_pop(L, 1);
}
```

### 3. Luaスクリプト例

#### main.lua
```lua
-- Lua版 main.py
local GPIO = require("GPIO")
local WiFi = require("WiFi")

-- LED点滅
local LED_PIN = 25

GPIO.init(LED_PIN, 1)  -- OUTPUT

while true do
    GPIO.set(LED_PIN, 1)
    sleep(500)
    GPIO.set(LED_PIN, 0)
    sleep(500)
end
```

---

## ビルドシステムの変更

### CMakeLists.txt

```cmake
cmake_minimum_required(VERSION 3.13)

# 言語選択オプション
set(SCRIPT_LANGUAGE "micropython" CACHE STRING "Script language: micropython, lua, javascript")

# 共通ハードウェア初期化
add_library(hardware_common
    common/hardware_init.c
    common/filesystem_init.c
    common/repl_uart.c
)

# 言語別ビルド
if(SCRIPT_LANGUAGE STREQUAL "micropython")
    add_subdirectory(micropython)

elseif(SCRIPT_LANGUAGE STREQUAL "lua")
    # Lua VM ライブラリ
    add_subdirectory(external/lua)

    # Lua ポート
    add_executable(badger2350_lua
        lua/main.c
        lua/lua_gpio.c
        lua/lua_pio.c
        lua/lua_wifi.c
        lua/lua_repl.c
    )

    target_link_libraries(badger2350_lua
        hardware_common
        lua_vm
        pico_stdlib
        hardware_gpio
        hardware_pio
        hardware_dma
    )

elseif(SCRIPT_LANGUAGE STREQUAL "javascript")
    # JavaScript エンジン（例：JerryScript）
    add_subdirectory(external/jerryscript)

    add_executable(badger2350_js
        javascript/main.c
        javascript/js_bindings.c
    )

    target_link_libraries(badger2350_js
        hardware_common
        jerryscript
        pico_stdlib
    )
endif()
```

### ビルドコマンド

```bash
# MicroPython版（デフォルト）
mkdir build && cd build
cmake .. -DSCRIPT_LANGUAGE=micropython
make

# Lua版
mkdir build-lua && cd build-lua
cmake .. -DSCRIPT_LANGUAGE=lua
make

# JavaScript版
mkdir build-js && cd build-js
cmake .. -DSCRIPT_LANGUAGE=javascript
make
```

---

## 推奨される言語候補

### 1. Lua
**利点:**
- 非常に軽量（VM ~200KB）
- 組み込み向けに設計されている
- C統合が簡単
- 実績が豊富（ゲーム開発、組み込み）

**ライブラリ:**
- [eLua](http://www.eluaproject.net/) - 組み込み向けLua

### 2. JavaScript (JerryScript)
**利点:**
- Web開発者に馴染みがある
- 非同期処理が得意
- 豊富なライブラリエコシステム

**ライブラリ:**
- [JerryScript](https://jerryscript.net/) - 軽量JavaScript VM
- [Espruino](https://www.espruino.com/) - 組み込みJavaScript

### 3. mruby
**利点:**
- Ruby構文が使える
- 軽量（VM ~400KB）
- オブジェクト指向

**ライブラリ:**
- [mruby](https://mruby.org/) - 軽量Ruby VM

### 4. WASM (WebAssembly)
**利点:**
- 多言語対応（C/C++/Rust等からコンパイル）
- サンドボックス実行
- パフォーマンスが高い

**ライブラリ:**
- [WASM3](https://github.com/wasm3/wasm3) - 軽量WASMインタプリタ
- [wasm-micro-runtime](https://github.com/bytecodealliance/wasm-micro-runtime)

---

## メモリ考慮事項

### PSRAM活用

Badger 2350は**PSRAM**を搭載しているため、スクリプト言語のヒープとしてPSRAMを使用すべきです。

```c
// Lua VM用ヒープ割り当て例
extern uint32_t __psram_start;
extern uint32_t __psram_end;

void* lua_allocator(void *ud, void *ptr, size_t osize, size_t nsize) {
    // PSRAM領域からメモリ割り当て
    if (nsize == 0) {
        free(ptr);
        return NULL;
    }
    return realloc(ptr, nsize);
}

lua_State *L = lua_newstate(lua_allocator, NULL);
```

### メモリレイアウト

```
┌─────────────────────────────────────┐
│ RP2350 内部RAM (520KB)               │
├─────────────────────────────────────┤
│ ・ハードウェアドライバ                │
│ ・スタック                            │
│ ・共通バッファ                        │
└─────────────────────────────────────┘

┌─────────────────────────────────────┐
│ PSRAM (サイズは実装依存)              │
├─────────────────────────────────────┤
│ ・スクリプト言語VMヒープ              │
│ ・ユーザースクリプトコード            │
│ ・動的メモリ割り当て                  │
└─────────────────────────────────────┘

┌─────────────────────────────────────┐
│ フラッシュ (16MB)                     │
├─────────────────────────────────────┤
│ ・ブートローダー                      │
│ ・VM実行ファイル                      │
│ ・凍結モジュール                      │
│ ・ファイルシステム                    │
└─────────────────────────────────────┘
```

---

## まとめ

別のスクリプト言語を起動する際の推奨手順：

1. **共通ハードウェア初期化レイヤーを作成**
   - `common/hardware_init.c` にHW初期化を抽出
   - すべての言語で再利用可能に

2. **新しい言語ポートディレクトリを作成**
   - 例: `lua/`, `javascript/`
   - 専用の`main.c`を実装

3. **ハードウェアバインディングを実装**
   - GPIO, PIO, DMA, WiFi, Bluetooth等
   - 各言語のFFI/C拡張機能を使用

4. **ファイルシステム統合**
   - 既存のLFS2実装を再利用
   - スクリプトファイルの読み込み機能

5. **REPLを実装**
   - UART経由の対話的実行環境

6. **CMakeビルドシステムを更新**
   - 言語選択オプション追加
   - 依存ライブラリのリンク設定

このアプローチにより、ハードウェアの適切な初期化を維持しながら、柔軟にスクリプト言語を切り替えることができます。
