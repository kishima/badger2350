# Badger2350 PicoRuby

Pimoroni Badger 2350 の e-paper ディスプレイを PicoRuby (v3.4.2)(注) で制御するファームウェア。

注：最新のリポジトリではFemtoRubyに改称されてました。

## 前提条件

- Docker
- Rake

Ubuntu22.04 on WSL2 で動作確認しています。

## クイックスタート

```bash
# リポジトリのクローン（サブモジュール含む）
git clone --branch picoruby-app --recurse-submodules git@github.com:kishima/badger2350.git
cd badger2350

# Dockerイメージのビルド（初回のみ）
rake image

# PicoRubyアプリのビルド（アセット変換 + ファームウェアビルド）
rake picoruby
```

`badger_picoruby.uf2` が `picoruby_app/build/` に生成されます。

## 書き込み

1. BOOTボタンを押しながらRESETを押して、USB接続
2. 表示されるUSBドライブに `badger_picoruby.uf2` をコピー

## Rakeタスク

| コマンド | 説明 |
|---------|------|
| `rake picoruby` | アセット変換 + ファームウェアビルド（メインコマンド） |
| `rake assets` | `assets/` 内の画像をCヘッダに変換 |
| `rake image` | Dockerイメージをビルド |
| `rake clean` | 全ビルドディレクトリを削除 |
| `rake shell` | ビルドコンテナ内でシェルを開く |

## 画像の追加

`assets/` ディレクトリに画像ファイル（PNG, JPEG等）を置くだけで自動的に：

1. 4階調グレースケールのCヘッダに変換（`tools/build_assets.rb` 経由）
2. 画像レジストリに登録（名前で検索可能に）
3. 264x176を超える場合は自動リサイズ

```ruby
# Rubyからファイル名（拡張子なし）で呼び出し
display.draw_image("icon", 4, 4)              # 原寸表示
display.draw_image("icon", 4, 4, 100, 100)    # 100x100にスケーリング
```

## タスク構成

mrubyc VMの協調マルチタスクで2つのRubyタスクが並行動作します。

| ファイル | 役割 |
|---------|------|
| `main_task.rb` | 表示系（ページ描画、画像・テキスト表示） |
| `input_task.rb` | 入力系（ボタン監視、ページ切替、電源制御） |

タスクの追加は `CMakeLists.txt` に `picorbc` コンパイルターゲットを追加し、`main.c` で `mrbc_create_task()` を呼ぶだけです。

## Rubyで使えるAPI

### BadgerDisplay（e-paperディスプレイ 264x176、4階調グレースケール）

```ruby
display = BadgerDisplay.new
display.set_pixel(x, y, v)                     # ピクセル設定 (v: 0=黒, 255=白)
display.clear                                   # フレームバッファクリア（全白）
display.update                                  # e-paperに反映
display.set_update_speed(n)                     # 0=SLOW, 1=NORMAL, 2=FAST, 3=TURBO
display.width                                   # => 264
display.height                                  # => 176
```

### テキスト描画（Terminusビットマップフォント）

```ruby
display.draw_text(x, y, "Hello", 0, 16)        # 8x16フォント、黒
display.draw_text(x, y, "Hello", 0, 32)        # 16x32フォント、黒
display.draw_text(x, y, "Bold!", 0, 16, 1)     # 8x16フォント、太字
display.draw_text(x, y, "Title", 255, 32)       # 16x32フォント、白
```

### 画像描画

```ruby
display.draw_image("icon", x, y)               # 原寸表示
display.draw_image("icon", x, y, w, h)         # スケーリング表示（nearest neighbor）
```

### ボタン

5つのユーザーボタン（active low、pull-up済み）。C側で初期化済みなので即使用可能。

```ruby
BTN_A    = 7
BTN_B    = 9
BTN_C    = 10
BTN_UP   = 11
BTN_DOWN = 6

button_pressed?(BTN_A)                          # => true/false
```

### GPIO

```ruby
gpio_init_out(pin)                              # ピンを出力モードで初期化
gpio_write(pin, 1)                              # HIGH
gpio_write(pin, 0)                              # LOW
gpio_init_in(pin, 1)                            # 入力モード初期化 (第2引数1でpull-up)
gpio_read(pin)                                  # => 0 or 1
```

背面白色LED: GPIO 0〜3

### 電源管理

```ruby
vbus_connected?                                 # => true (USB電源接続時)
power_sleep                                     # スリープ (Aボタンで復帰=リブート)
power_sleep(9)                                  # 指定ボタン(GPIO)で復帰
shipping_mode                                   # 完全電源オフ (リセットのみ復帰)
```

### ユーティリティ

```ruby
puts "message"                                  # CDC(USBシリアル)に出力
sleep 2                                         # 秒単位スリープ
sleep_ms 100                                    # ミリ秒単位スリープ
```

## ハードウェア機能

- **PSRAM**: 8MB PSRAM (APS6404L) 自動検出、フレームバッファに使用
- **ディスプレイ**: SSD1680 e-paperコントローラ、264x176、4階調グレースケール、SPI接続
- **ボタン**: A, B, C, UP, DOWN（5ボタン）
- **LED**: 背面白色LED 4個 (GPIO 0〜3)

## ディレクトリ構成

```
picoruby_app/          PicoRubyアプリケーション
  main.c               エントリポイント（VM起動、PSRAM初期化、Cバインディング）
  main_task.rb         表示系タスク（ページ描画）
  input_task.rb        入力系タスク（ボタン監視、ページ切替）
  hal_stub.c           HAL実装（タイマー、IRQ、I/O）
  badger2350.rb        PicoRubyビルド設定
  CMakeLists.txt       CMakeビルド定義
assets/                画像アセット（PNG, JPEG）- ビルド時に自動変換
tools/                 ビルドツール
  build_assets.rb      assets/を走査しCヘッダ + レジストリを生成
  img2header.rb        単一画像をCヘッダに変換
drivers/ssd1680/       e-paperディスプレイドライバ（SPI、SSD1680）
  gen/                 自動生成された画像ヘッダ（gitignore対象）
  terminus_*.h         ビットマップフォントテーブル
drivers/psram/         PSRAMドライバ（QMI、APS6404L）
src/                   Rubyバインディング、ディスプレイラッパー
include/               Cヘッダファイル
board/                 ボード定義ヘッダ
lib/picoruby/          PicoRuby (サブモジュール, v3.4.2)
```

## ライセンス

本プロジェクトは以下のオープンソースソフトウェアを利用しています。

### PicoRuby

- Copyright (c) 2020 HASUMI Hitoshi
- License: MIT
- https://github.com/picoruby/picoruby

### Raspberry Pi Pico SDK

- Copyright (c) 2020 Raspberry Pi (Trading) Ltd.
- License: BSD-3-Clause
- https://github.com/raspberrypi/pico-sdk

### Pimoroni SSD1680 Driver

- e-paperディスプレイドライバは Pimoroni 社のコードを基に改変
- Copyright (c) Pimoroni Ltd.
- License: MIT
- https://github.com/pimoroni

### SparkFun PSRAM Driver

- PSRAM初期化コードは SparkFun sparkfun-pico を基に移植
- Copyright (c) 2024 SparkFun Electronics
- License: MIT
- https://github.com/sparkfun/sparkfun-pico

### Terminus Font

- Terminus Font v4.49.1
- Copyright (c) Dimitar Toshkov Zhekov
- License: OFL-1.1
