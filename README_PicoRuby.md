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

# PicoRubyアプリのビルド
rake picoruby
```

`badger_picoruby.uf2` が `picoruby_app/build/` に生成されます。

## 書き込み

1. BOOTボタンを押しながらRESETを押して、USB接続
2. 表示されるUSBドライブに `badger_picoruby.uf2` をコピー

## Rakeタスク

| コマンド | 説明 |
|---------|------|
| `rake build` | PicoRubyアプリをビルド（PicoRuby本体 + ファームウェア） |
| `rake clean` | 全ビルドディレクトリを削除 |
| `rake image` | Dockerイメージをビルド |
| `rake shell` | ビルドコンテナ内でシェルを開く |

## Rubyアプリの開発

Rubyコードは `picoruby_app/main_task.rb` に記述します。このファイルがビルド時にバイトコードにコンパイルされ、ファームウェアに埋め込まれます。

```bash
# main_task.rb を編集
vi picoruby_app/main_task.rb

# ビルド＆書き込み
rake picoruby
```

## タスク構成

mrubyc VMの協調マルチタスクで2つのRubyタスクが並行動作します。

| ファイル | 役割 |
|---------|------|
| `main_task.rb` | 表示系（e-paper描画デモ） |
| `input_task.rb` | 入力系（ボタン監視、電源制御） |

タスクの追加は `CMakeLists.txt` に `picorbc` コンパイルターゲットを追加し、`main.c` で `mrbc_create_task()` を呼ぶだけです。

## Rubyで使えるAPI

### BadgerDisplay（e-paperディスプレイ 264x176、4階調グレースケール）

```ruby
display = BadgerDisplay.new
display.set_pixel(x, y, v)     # ピクセル設定 (v: 0=黒, 255=白)
display.clear                   # フレームバッファクリア（全白）
display.update                  # e-paperに反映
display.set_update_speed(n)     # 0=SLOW, 1=NORMAL, 2=FAST, 3=TURBO
display.width                   # => 264
display.height                  # => 176
```

### ボタン

5つのユーザーボタン（active low、pull-up済み）。C側で初期化済みなので即使用可能。

```ruby
BTN_A    = 7
BTN_B    = 9
BTN_C    = 10
BTN_UP   = 11
BTN_DOWN = 6

button_pressed?(BTN_A)          # => true/false
```

### GPIO

```ruby
# 出力
gpio_init_out(pin)              # ピンを出力モードで初期化
gpio_write(pin, 1)              # HIGH
gpio_write(pin, 0)              # LOW

# 入力
gpio_init_in(pin, 1)            # 入力モード初期化 (第2引数1でpull-up)
gpio_read(pin)                  # => 0 or 1
```

背面白色LED: GPIO 0〜3

```ruby
4.times do |pin|
  gpio_init_out(pin)
  gpio_write(pin, 1)            # 点灯
end
```

### 電源管理

```ruby
vbus_connected?                 # => true (USB電源接続時)
power_sleep                     # スリープ (Aボタンで復帰=リブート)
power_sleep(9)                  # 指定ボタン(GPIO)で復帰
shipping_mode                   # 完全電源オフ (リセットのみ復帰)
```

### ユーティリティ

```ruby
puts "message"                  # CDC(USBシリアル)に出力
sleep 2                         # 秒単位スリープ
sleep_ms 100                    # ミリ秒単位スリープ
```

## ディレクトリ構成

```
picoruby_app/          PicoRubyアプリケーション
  main.c               エントリポイント（VM起動、Cバインディング）
  main_task.rb         表示系タスク（e-paper描画デモ）
  input_task.rb        入力系タスク（ボタン監視、電源制御）
  hal_stub.c           HAL実装（タイマー、IRQ、I/O）
  badger2350.rb        PicoRubyビルド設定
  CMakeLists.txt       CMakeビルド定義
drivers/ssd1680/       e-paperディスプレイドライバ（SPI、SSD1680）
src/                   Rubyバインディング、ディスプレイラッパー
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
