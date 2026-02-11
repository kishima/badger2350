# Badger 2350 ビルドシステム

このドキュメントでは、Pimoroni Badger 2350のファームウェアビルドシステムの仕組みを詳細に説明します。

## 目次
- [ビルドシステム概要](#ビルドシステム概要)
- [ビルドコマンド](#ビルドコマンド)
- [ビルドの3つのフェーズ](#ビルドの3つのフェーズ)
- [ボード設定ファイル](#ボード設定ファイル)
- [依存関係とサブモジュール](#依存関係とサブモジュール)
- [モジュールシステム](#モジュールシステム)
- [ビルド出力ファイル](#ビルド出力ファイル)
- [フラッシュメモリレイアウト](#フラッシュメモリレイアウト)
- [Docker環境](#docker環境)
- [カスタムパッチ](#カスタムパッチ)
- [トラブルシューティング](#トラブルシューティング)

---

## ビルドシステム概要

### アーキテクチャ

```
Rakefile (Ruby)
    ↓
ci/micropython.sh (Bash)
    ↓
CMake (MicroPython RP2 Port)
    ↓
ARM GCC Toolchain
    ↓
UF2ファームウェア
```

### 主要コンポーネント

| コンポーネント | ファイル | 役割 |
|---------------|---------|------|
| **ビルドオーケストレーター** | [Rakefile](../Rakefile) | ビルドタスクの定義と実行 |
| **ビルドスクリプト** | [ci/micropython.sh](../ci/micropython.sh) | 依存関係管理とビルド実行 |
| **Docker環境** | [Dockerfile](../Dockerfile), [docker-compose.yml](../docker-compose.yml) | 再現可能なビルド環境 |
| **ボード設定** | [board/](../board/) | ハードウェア設定とモジュール定義 |
| **カスタムモジュール** | [modules/](../modules/) | Python/Cモジュール |
| **スタンドアロンテスト** | [standalone_test/](../standalone_test/) | C/C++テストハーネス |

---

## ビルドコマンド

### Docker環境でのビルド（推奨）

```bash
# 初回のみ：Dockerイメージをビルド
rake docker_build

# 完全ビルド（prepare → configure → build）
rake all

# ステップごとに実行
rake prepare          # 依存関係のクローンとツールビルド
rake configure        # CMake設定
rake build           # ファームウェアコンパイル

# クリーンビルド
rake clean           # ビルド成果物を削除
rake clobber         # build/ディレクトリ全体を削除

# インタラクティブシェル
rake shell           # コンテナ内でシェル起動
```

### 手動ビルド（コンテナ内またはローカル）

```bash
# コンテナに入る
docker compose run --rm badger-build /bin/bash

# コンテナ内でビルド
cd /workspace
mkdir -p build && cd build
source ../ci/micropython.sh

# フェーズ1: 準備
ci_prepare_all

# フェーズ2: 設定
ci_cmake_configure

# フェーズ3: ビルド
ci_cmake_build
```

### スタンドアロンテストのビルド

```bash
cd standalone_test
mkdir build && cd build
cmake ..
make

# 出力: badger2350_standalone.uf2
```

---

## ビルドの3つのフェーズ

### Phase 1: Prepare（準備）

**コマンド:** `rake prepare` または `ci_prepare_all`

**実行内容:**

#### 1.1 リポジトリのクローン

```bash
# MicroPython（Pimoroniフォーク）
git clone https://github.com/pimoroni/micropython.git
git checkout bw-1.27.0

# Pimoroni Picoライブラリ
git clone https://github.com/pimoroni/pimoroni-pico.git
git checkout 37a1b6500f77924b2a3287009734bb24d4809bf1

# ビルドツール
git clone https://github.com/usedbytes/py_decl.git
git checkout v0.0.5

git clone https://github.com/usedbytes/dir2uf2.git
git checkout v0.1.0

git clone https://github.com/usedbytes/ffsmake.git
git checkout main
```

**クローン先:** `build/` ディレクトリ

#### 1.2 MicroPythonサブモジュールの更新

```bash
cd build/micropython
git submodule update --init --recursive
```

**サブモジュール一覧:**

| サブモジュール | パス | 用途 |
|--------------|------|------|
| **pico-sdk** | lib/pico-sdk | RP2350 HAL、起動コード |
| **cyw43-driver** | lib/cyw43-driver | WiFi/Bluetoothドライバ |
| **lwip** | lib/lwip | TCP/IPスタック |
| **mbedtls** | lib/mbedtls | 暗号化ライブラリ |
| **tinyusb** | lib/tinyusb | USBデバイススタック |
| **btstack** | lib/btstack | Bluetoothスタック |
| **micropython-lib** | lib/micropython-lib | Python標準ライブラリ |

#### 1.3 pico-sdkへのパッチ適用

```bash
git -C build/micropython/lib/pico-sdk \
    apply ci/pico-sdk-crt0-startup-rosc.patch
```

**パッチ内容:** ROSC周波数を48MHzに設定（起動高速化）

詳細は [カスタムパッチ](#カスタムパッチ) セクション参照。

#### 1.4 mpy-crossコンパイラのビルド

```bash
cd build/micropython/mpy-cross
make
```

**mpy-cross:** Pythonスクリプトを.mpyバイトコードにコンパイルするツール

---

### Phase 2: Configure（設定）

**コマンド:** `rake configure` または `ci_cmake_configure`

**実行内容:**

```bash
cmake \
    -S build/micropython/ports/rp2 \
    -B build/build-badger \
    -DMICROPY_BOARD=badger \
    -DMICROPY_BOARD_DIR=/workspace/board \
    -DPICO_BOARD=pimoroni_badger2350 \
    -DPICO_PLATFORM=rp2350 \
    -DUSER_C_MODULES=/workspace/board/usermodules.cmake \
    -DPIMORONI_PICO_PATH=/workspace/build/pimoroni-pico \
    -DTOOLS_DIR=/workspace/build/tools
```

**主要なCMake変数:**

| 変数 | 値 | 説明 |
|------|-----|------|
| `MICROPY_BOARD` | badger | MicroPythonボード名 |
| `MICROPY_BOARD_DIR` | /workspace/board | ボード設定ディレクトリ |
| `PICO_BOARD` | pimoroni_badger2350 | Pico SDKボード名 |
| `PICO_PLATFORM` | rp2350 | プラットフォーム（RP2350） |
| `USER_C_MODULES` | board/usermodules.cmake | カスタムCモジュール |
| `PIMORONI_PICO_PATH` | build/pimoroni-pico | Pimoroniライブラリパス |
| `TOOLS_DIR` | build/tools | ビルドツールディレクトリ |

**ビルドディレクトリ:** `build/build-badger/`

---

### Phase 3: Build（ビルド）

**コマンド:** `rake build` または `ci_cmake_build`

**実行内容:**

#### 3.1 バージョン情報生成

```bash
# board/version.py を生成
# 内容: バージョン番号、コミットハッシュ、ビルド日時
```

#### 3.2 ファームウェアコンパイル

```bash
cd build/build-badger
make -j$(nproc)
```

**主要な生成ファイル:**

| ファイル | サイズ | 説明 |
|---------|--------|------|
| firmware.elf | ~14.5MB | デバッグシンボル付き実行ファイル |
| firmware.bin | ~1.2MB | 生バイナリ |
| firmware.uf2 | ~2.4MB | ベースUF2ファームウェア |
| frozen_content.c | ~2MB | 凍結モジュールのCコード |
| pins_badger.c | ~50KB | ピン定義のCコード |

#### 3.3 ファイルシステムイメージ作成

```bash
# ROMFS（Read-Only Memory FileSystem）
# フォント等の読み取り専用データ
firmware-romfs.bin

# FATFS（File Allocation Table FileSystem）
# ユーザーアプリとデータ
firmware-fatfs.bin
```

#### 3.4 最終UF2ファイル生成

```bash
# ファームウェア + ROMFS
firmware-romfs.uf2 → badger.uf2

# ファームウェア + ROMFS + FATFS
firmware-romfs-with-filesystem.uf2 → badger-with-filesystem.uf2
```

---

## ボード設定ファイル

### 主要な設定ファイル

#### 1. [board/mpconfigboard.cmake](../board/mpconfigboard.cmake)

CMakeビルド設定ファイル。

```cmake
# プラットフォーム設定
set(PICO_PLATFORM "rp2350")
set(PICO_BOARD "pimoroni_badger2350")

# MicroPython設定
set(MICROPY_FROZEN_MANIFEST ${MICROPY_BOARD_DIR}/manifest.py)
set(MICROPY_C_HEAP_SIZE 4096)

# GPIO数
set(PICO_NUM_GPIOS 30)

# ネットワーク有効化
set(MICROPY_PY_LWIP ON)
set(MICROPY_PY_NETWORK_CYW43 ON)

# Bluetooth有効化
set(MICROPY_BLUETOOTH_BTSTACK ON)

# ファイルシステムパス
set(PIMORONI_FATFS_DIR "${CMAKE_CURRENT_LIST_DIR}/../firmware")
set(PIMORONI_ROMFS_DIR "${CMAKE_CURRENT_LIST_DIR}/../romfs")

# ユーザーモジュール
include(${CMAKE_CURRENT_LIST_DIR}/usermodules.cmake)
```

#### 2. [board/mpconfigboard.h](../board/mpconfigboard.h)

C言語ヘッダーファイル。ボードの基本設定。

```c
// ボード名
#define MICROPY_HW_BOARD_NAME "Pimoroni Badger 2350"

// フラッシュレイアウト（16MB）
#define MICROPY_HW_FLASH_STORAGE_BYTES (15 * 1024 * 1024)
#define MICROPY_HW_FLASH_STORAGE_BASE (0x100000)  // 1MB offset

// ROMFS設定
#define MICROPY_ROMFS_OFFSET (2 * 1024 * 1024)    // 2MB offset
#define MICROPY_ROMFS_SIZE (1 * 1024 * 1024)      // 1MB

// PSRAM有効化
#define MICROPY_HW_ENABLE_PSRAM (1)

// USB MSC有効化
#define MICROPY_HW_USB_MSC (1)

// ネットワークホスト名
#define MICROPY_PY_NETWORK_HOSTNAME_DEFAULT "Badger2350"

// WiFi設定
#define MICROPY_PY_NETWORK_CYW43 (1)
#define CYW43_LWIP (1)
```

#### 3. [board/pimoroni_badger2350.h](../board/pimoroni_badger2350.h)

ハードウェアピン定義。

```c
// プラットフォーム
#ifndef _BOARDS_PIMORONI_BADGER2350_H
#define _BOARDS_PIMORONI_BADGER2350_H

// I2C (RTC)
#define BW_RTC_I2C_SDA 4
#define BW_RTC_I2C_SCL 5

// LEDs
#define BW_LED_0 0
#define BW_LED_1 1
#define BW_LED_2 2
#define BW_LED_3 3

// PSRAM
#define BW_PSRAM_CS 8

// Buttons
#define BW_SWITCH_A 7
#define BW_SWITCH_B 9
#define BW_SWITCH_C 10
#define BW_SWITCH_UP 11
#define BW_SWITCH_DOWN 6
#define BW_SWITCH_HOME 22

// Power
#define BW_SW_POWER_EN 27
#define BW_VBUS_DETECT 12

// CYW43 WiFi/BT
#define CYW43_WL_REG_ON 23
#define CYW43_WL_DATA_OUT 24
#define CYW43_WL_CS 25
#define CYW43_WL_CLOCK 29
```

詳細なGPIO割り当ては [GPIO Pin Usage](gpio_pin_usage.md) 参照。

#### 4. [board/pins.csv](../board/pins.csv)

ピン名とGPIO番号のマッピング。MicroPythonのPinオブジェクト生成に使用。

```csv
CL0,GPIO0
CL1,GPIO1
CL2,GPIO2
CL3,GPIO3
I2C_SDA,GPIO4
I2C_SCL,GPIO5
...
```

#### 5. [board/manifest.py](../board/manifest.py)

凍結Pythonモジュールのリスト。

```python
# MicroPythonネットワークライブラリ
freeze("$(MPY_DIR)/frozen/networking")

# Bluetooth
freeze("$(MPY_DIR)/frozen/aioble")

# RP2ポートモジュール
freeze("$(MPY_DIR)/ports/rp2/modules")

# バージョン情報
freeze("board", "version.py")

# カスタムモジュール
freeze("modules/python")
freeze("modules/common")
```

#### 6. [board/usermodules.cmake](../board/usermodules.cmake)

カスタムCモジュールのリスト。

```cmake
# E-ink ディスプレイドライバ
include(${CMAKE_CURRENT_LIST_DIR}/../modules/c/ssd1680/micropython.cmake)

# ベクターグラフィックス
include(${CMAKE_CURRENT_LIST_DIR}/../modules/c/picovector/micropython.cmake)

# 電源管理
include(${CMAKE_CURRENT_LIST_DIR}/../modules/c/powman/micropython.cmake)

# PNG デコーダ
include(${CMAKE_CURRENT_LIST_DIR}/../modules/c/pngdec/micropython.cmake)

# Pimoroni Pico ライブラリ
include(${PIMORONI_PICO_PATH}/micropython/modules_py/modules_py.cmake)
```

---

## 依存関係とサブモジュール

### 依存関係ツリー

```
build/
├── micropython/                    # MicroPython本体
│   ├── mpy-cross/                  # クロスコンパイラ
│   ├── ports/rp2/                  # RP2ポート
│   └── lib/                        # サブモジュール
│       ├── pico-sdk/               # RP2350 HAL
│       │   ├── src/
│       │   └── lib/
│       ├── cyw43-driver/           # WiFi/BT
│       ├── lwip/                   # TCP/IP
│       ├── mbedtls/                # 暗号化
│       ├── tinyusb/                # USB
│       ├── btstack/                # Bluetooth
│       └── micropython-lib/        # Python標準ライブラリ
├── pimoroni-pico/                  # Pimoroniライブラリ
│   ├── drivers/                    # ハードウェアドライバ
│   ├── libraries/                  # 共通ライブラリ
│   └── micropython/modules_py/     # Pythonモジュール
└── tools/                          # ビルドツール
    ├── py_decl/                    # UF2メタデータ検証
    ├── dir2uf2/                    # ディレクトリ→UF2変換
    └── ffsmake/                    # FATファイルシステムビルダー
```

### 外部依存関係

| リポジトリ | ソース | バージョン/ブランチ | 用途 |
|-----------|--------|-------------------|------|
| **micropython** | github.com/pimoroni/micropython | bw-1.27.0 | MicroPython本体 |
| **pimoroni-pico** | github.com/pimoroni/pimoroni-pico | 37a1b650 | Pimoroniライブラリ |
| **pico-sdk** | (MicroPythonサブモジュール) | 2.1.0 | RP2350 SDK |
| **py_decl** | github.com/usedbytes/py_decl | v0.0.5 | ビルドツール |
| **dir2uf2** | github.com/usedbytes/dir2uf2 | v0.1.0 | ビルドツール |
| **ffsmake** | github.com/usedbytes/ffsmake | main | ビルドツール |

---

## モジュールシステム

### Pythonモジュール

#### 凍結モジュール（Frozen Modules）

**場所:** [board/manifest.py](../board/manifest.py) で指定

**仕組み:**
1. mpy-crossが.pyファイルを.mpyバイトコードにコンパイル
2. バイトコードがCコードに変換され、`frozen_content.c`に埋め込まれる
3. ファームウェアに静的にリンクされる

**利点:**
- RAMを節約（.pyファイルのパース不要）
- インポートが高速
- ファイルシステム不要

**凍結モジュール一覧:**

| モジュール | パス | 説明 |
|-----------|------|------|
| **networking** | MicroPython frozen | urllib, umqtt, requests |
| **aioble** | MicroPython frozen | 非同期Bluetooth LE |
| **asyncio** | MicroPython frozen | 非同期I/O |
| **version.py** | board/ | ビルドバージョン情報 |
| **hardware_test.py** | modules/python/ | ハードウェアテスト |
| **_msc.py** | modules/python/ | USB Mass Storage制御 |
| **badgeware.py** | modules/common/ | Badger固有API |
| **boot.py** | modules/common/ | ブートスクリプト |
| **wifi.py** | modules/common/ | WiFi設定ヘルパー |

#### ランタイムモジュール

**場所:** `firmware/` または `/apps/` ディレクトリ

ユーザーが書き込み可能なPythonファイル。ファイルシステムから動的にロード。

### Cモジュール

#### カスタムCモジュール

**場所:** `modules/c/`

| モジュール | パス | 説明 |
|-----------|------|------|
| **ssd1680** | modules/c/ssd1680/ | E-ink ディスプレイドライバ（SSD1680コントローラ） |
| **picovector** | modules/c/picovector/ | ベクターグラフィックスライブラリ |
| **powman** | modules/c/powman/ | 電源管理（スリープ/ウェイク制御） |
| **pngdec** | modules/c/pngdec/ | PNG画像デコーダ |

#### Pimoroni Picoモジュール

**場所:** `build/pimoroni-pico/micropython/modules_py/`

Pimoroniの共通ドライバライブラリ（I2C、SPI、センサーなど）。

---

## ビルド出力ファイル

### 出力ディレクトリ

```
build/build-badger/
├── firmware.elf                              # 14.5MB - デバッグシンボル付き実行ファイル
├── firmware.bin                              # 1.2MB - 生バイナリ
├── firmware.uf2                              # 2.4MB - ベースUF2
├── firmware-romfs.bin                        # 397KB - ROMFS（フォント）
├── firmware-romfs.uf2                        # 3.2MB - ファームウェア + ROMFS
├── firmware-fatfs.bin                        # 1.2MB - FATFS（アプリ）
├── firmware-romfs-with-filesystem.uf2        # 5.6MB - 完全版
├── badger.uf2                                # 3.2MB - 配布用（ROMFS付き）
└── badger-with-filesystem.uf2                # 5.6MB - 配布用（完全版）
```

### ファイル説明

#### 開発用ファイル

| ファイル | 用途 |
|---------|------|
| **firmware.elf** | デバッグ用（GDB、objdump） |
| **firmware.bin** | 生バイナリ（ブートローダー/OTA用） |
| **firmware.map** | メモリマップ（アドレス確認） |

#### 配布用ファイル

| ファイル | サイズ | 内容 | 用途 |
|---------|--------|------|------|
| **badger.uf2** | 3.2MB | ファームウェア + ROMFS | 基本ファームウェア（フォント含む） |
| **badger-with-filesystem.uf2** | 5.6MB | 上記 + FATFS | 完全版（アプリ同梱） |

### UF2フォーマット

**UF2 (USB Flashing Format):**
- RP2350のブートローダーが直接書き込み可能
- 512バイトブロック単位
- メタデータ（アドレス、サイズ）を含む
- エラー検出機能あり

**書き込み方法:**
```bash
# RP2350をBOOTSELモードで接続
# UF2ファイルをドラッグ&ドロップ
cp badger.uf2 /media/RPI-RP2/
```

---

## フラッシュメモリレイアウト

### 16MB フラッシュ構成

```
物理アドレス         サイズ       用途
─────────────────────────────────────────────
0x00000000          256B        Boot Stage 2
0x00000100          ~2MB        MicroPython Firmware
                                ├─ コード
                                ├─ データ
                                └─ 凍結モジュール

0x00200000          1MB         ROMFS (Read-Only)
(2MB offset)                    └─ フォント、アイコン

0x00300000          ~12MB       User Filesystem (FAT)
(3MB offset)                    ├─ /apps/ (アプリ)
                                ├─ /data/ (ユーザーデータ)
                                └─ 空き領域

0x00F00000          ~1MB        Flash Storage (LittleFS)
(15MB offset)                   └─ MicroPython内部データ
                                    ├─ 設定
                                    └─ キャッシュ
─────────────────────────────────────────────
```

### ファイルシステム詳細

#### ROMFS（Read-Only Memory FileSystem）

- **オフセット:** 2MB (0x00200000)
- **サイズ:** 1MB
- **用途:** フォント、アイコン等の読み取り専用データ
- **ソース:** `romfs/` ディレクトリ
- **マウントポイント:** `/romfs/`

#### FATFS（File Allocation Table FileSystem）

- **オフセット:** 3MB (0x00300000)
- **サイズ:** ~12MB
- **用途:** ユーザーアプリとデータ
- **ソース:** `firmware/` ディレクトリ
- **マウントポイント:** `/` (ルート)
- **USB MSC:** PCから直接アクセス可能

#### LittleFS

- **オフセット:** 15MB (0x00F00000)
- **サイズ:** ~1MB
- **用途:** MicroPython内部ストレージ
- **内容:**
  - WiFi設定
  - Bluetoothペアリング情報
  - キャッシュデータ

---

## Docker環境

### Dockerfile

**ベースイメージ:** Ubuntu 24.04

**インストール内容:**

```dockerfile
# ARM GCC Toolchain
gcc-arm-none-eabi 13.2

# ビルドツール
cmake 3.28
ninja-build
python3.12

# Git
git

# その他
pkg-config, libusb, etc.
```

**ファイル:** [Dockerfile](../Dockerfile)

### docker-compose.yml

**サービス定義:**

```yaml
services:
  badger-build:
    build: .
    volumes:
      - .:/workspace
    working_dir: /workspace
```

**使用方法:**

```bash
# コンテナでコマンド実行
docker compose run --rm badger-build <command>

# インタラクティブシェル
docker compose run --rm badger-build /bin/bash
```

### 環境変数

| 変数 | デフォルト値 | 説明 |
|------|-------------|------|
| `CI_PROJECT_ROOT` | /workspace | プロジェクトルート |
| `CI_BUILD_ROOT` | /workspace/build | ビルド出力先 |
| `PICO_SDK_PATH` | (自動設定) | Pico SDK パス |

---

## カスタムパッチ

### ROSC高速化パッチ

**ファイル:** [ci/pico-sdk-crt0-startup-rosc.patch](../ci/pico-sdk-crt0-startup-rosc.patch)

**適用先:** `pico-sdk/src/rp2_common/pico_crt0/crt0.S`

**目的:** 起動時のメモリ初期化を高速化

#### パッチ内容

```assembly
// Increase ROSC frequency to ~48MHz (range 14.4 - 96)
// Speeds up memory zero init and preinit phases.
ldr r0, =(ROSC_BASE + ROSC_DIV_OFFSET)
#if PICO_RP2040
    ldr r1, =0xaa2        // RP2040用
#else
    ldr r1, =0xaa02       // RP2350用
#endif
str r1, [r0]
```

#### 技術的詳細

**ROSC (Ring Oscillator):**
- RP2350内蔵発振器
- デフォルト: 6-12MHz
- 調整範囲: 14.4-96MHz
- 精度: 低い（±数%）

**起動シーケンス:**

```
1. パワーオンリセット
2. ROM起動コード
3. crt0.S 開始
   ├─ デフォルトROSC = 6-12MHz
   ↓
4. 【パッチ適用箇所】
   ├─ ROSC = 48MHz に設定
   ↓
5. メモリ初期化（高速！）
   ├─ .bss セクションゼロクリア
   ├─ .data セクションコピー
   ├─ PSRAM 8MBゼロクリア
   ↓
6. main()関数
   ├─ set_sys_clock_khz(48000)
   │   └─ PLL設定（安定した48MHz）
   ↓
7. MicroPython初期化
```

**効果:**

| 項目 | パッチ前 | パッチ後 |
|------|---------|---------|
| ROSC周波数 | 6-12MHz | 48MHz |
| メモリ初期化速度 | 遅い | **4-8倍高速** |
| 起動時間 | ~1-2秒 | **~0.5-1秒** |

**注意点:**
- ROSCは精度が低いため、周辺機器通信前にPLLに切り替え
- 高周波数 = 高消費電力（短時間なので影響小）

---

## トラブルシューティング

### よくある問題

#### 1. ビルドエラー: サブモジュールが見つからない

**症状:**
```
fatal: not a git repository
```

**解決策:**
```bash
cd build/micropython
git submodule update --init --recursive
```

#### 2. CMakeエラー: PICO_SDK_PATH not found

**症状:**
```
PICO_SDK_PATH is not set
```

**解決策:**
```bash
export PICO_SDK_PATH=/workspace/build/micropython/lib/pico-sdk
```

#### 3. ビルドエラー: ARM GCC Toolchain not found

**症状:**
```
arm-none-eabi-gcc: command not found
```

**解決策:**
```bash
# Dockerコンテナを使用
rake docker_build
rake all
```

#### 4. UF2書き込みエラー

**症状:**
- ファイルをコピーしてもデバイスが起動しない

**解決策:**
1. BOOTSELボタンを押しながらUSB接続
2. `RPI-RP2`ドライブとして認識されることを確認
3. 正しいUF2ファイル（`badger.uf2`）を使用
4. 書き込み完了後、自動的に再起動

#### 5. メモリ不足エラー

**症状:**
```
region `FLASH' overflowed
```

**解決策:**
- 凍結モジュールを減らす（`board/manifest.py`）
- 不要なCモジュールを無効化（`board/usermodules.cmake`）

#### 6. PSRAM初期化エラー

**症状:**
```
PSRAM init failed
```

**解決策:**
- GPIO8がPSRAM CSとして設定されているか確認
- `board/mpconfigboard.h`で`MICROPY_HW_ENABLE_PSRAM`が有効か確認

### デバッグ方法

#### ビルドログの確認

```bash
# 詳細ログ出力
cmake --build build/build-badger --verbose
```

#### ELFファイルの解析

```bash
# シンボルテーブル表示
arm-none-eabi-nm build/build-badger/firmware.elf

# セクション情報
arm-none-eabi-objdump -h build/build-badger/firmware.elf

# 逆アセンブル
arm-none-eabi-objdump -d build/build-badger/firmware.elf > disasm.txt
```

#### メモリマップの確認

```bash
cat build/build-badger/firmware.map
```

---

## ビルドフロー図

```
┌─────────────────────────────────────────────┐
│ rake docker_build                           │
│ (Dockerイメージビルド - 初回のみ)            │
└─────────────────────────────────────────────┘
                    ↓
┌─────────────────────────────────────────────┐
│ rake prepare (ci_prepare_all)               │
├─────────────────────────────────────────────┤
│ 1. MicroPython クローン (bw-1.27.0)         │
│ 2. pimoroni-pico クローン                   │
│ 3. ビルドツール クローン                     │
│ 4. サブモジュール更新                        │
│    ├─ pico-sdk                              │
│    ├─ cyw43-driver                          │
│    ├─ lwip, mbedtls, tinyusb, btstack      │
│ 5. ROSC パッチ適用                          │
│ 6. mpy-cross ビルド                         │
└─────────────────────────────────────────────┘
                    ↓
┌─────────────────────────────────────────────┐
│ rake configure (ci_cmake_configure)         │
├─────────────────────────────────────────────┤
│ CMake設定                                   │
│ ├─ board/mpconfigboard.cmake               │
│ ├─ board/usermodules.cmake                 │
│ └─ board/manifest.py                        │
└─────────────────────────────────────────────┘
                    ↓
┌─────────────────────────────────────────────┐
│ rake build (ci_cmake_build)                 │
├─────────────────────────────────────────────┤
│ 1. version.py 生成                          │
│ 2. Cコンパイル                               │
│    ├─ MicroPython VM                        │
│    ├─ カスタムCモジュール                    │
│    ├─ Pimoroniライブラリ                     │
│ 3. 凍結モジュール処理                        │
│    ├─ mpy-cross でコンパイル                │
│    └─ frozen_content.c 生成                 │
│ 4. リンク → firmware.elf                    │
│ 5. UF2生成                                  │
│    ├─ firmware.uf2                          │
│    ├─ firmware-romfs.uf2                    │
│    └─ firmware-romfs-with-filesystem.uf2    │
│ 6. 配布ファイル作成                          │
│    ├─ badger.uf2                            │
│    └─ badger-with-filesystem.uf2            │
└─────────────────────────────────────────────┘
                    ↓
┌─────────────────────────────────────────────┐
│ 出力: build/build-badger/                   │
│ ├─ badger.uf2 (3.2MB)                       │
│ └─ badger-with-filesystem.uf2 (5.6MB)       │
└─────────────────────────────────────────────┘
```

---

## 参考リソース

### 公式ドキュメント

- [MicroPython Documentation](https://docs.micropython.org/)
- [Raspberry Pi Pico SDK](https://www.raspberrypi.com/documentation/pico-sdk/)
- [Pimoroni Badger 2350](https://shop.pimoroni.com/products/badger-2350)

### リポジトリ

- [MicroPython (Pimoroni Fork)](https://github.com/pimoroni/micropython)
- [Pimoroni Pico Libraries](https://github.com/pimoroni/pimoroni-pico)
- [Pico SDK](https://github.com/raspberrypi/pico-sdk)

### 関連ドキュメント

- [MicroPython Boot Sequence](micropython_boot_sequence.md)
- [GPIO Pin Usage](gpio_pin_usage.md)
- [Alternative Script Language Integration](alternative_script_language_integration.md)

---

## まとめ

Badger 2350のビルドシステムは以下の特徴を持ちます：

1. **Docker化された再現可能ビルド環境**
2. **Rakeタスクによる簡単なビルド操作**
3. **CMakeベースのモジュラービルドシステム**
4. **凍結モジュールによるメモリ効率化**
5. **PSRAM対応による大容量ヒープ**
6. **複数ファイルシステム（ROMFS + FAT + LittleFS）**
7. **UF2形式による簡単なファームウェア書き込み**

このシステムにより、効率的なファームウェア開発とカスタマイズが可能になっています。
