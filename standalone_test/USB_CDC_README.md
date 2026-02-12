# USB CDC ログ出力の使い方

Badger 2350 standalone_testは、TinyUSB CDCを使用してログメッセージをPCに送信します。

## ビルド済み機能

`pico_enable_stdio_usb(badger2350_standalone 1)` により、以下が自動的に有効化されています：

- TinyUSB CDC (Communication Device Class)
- `printf()` → USB CDC へのリダイレクト
- USB Serial として PC から認識

## PC側での接続方法

### Linux

```bash
# デバイスを接続
# /dev/ttyACM0 として認識される

# screenで接続
screen /dev/ttyACM0 115200

# minicomで接続
minicom -D /dev/ttyACM0 -b 115200

# catで読み取り
cat /dev/ttyACM0
```

### macOS

```bash
# デバイスを接続
# /dev/cu.usbmodem* として認識される

# screenで接続
screen /dev/cu.usbmodem14201 115200

# デバイス名を確認
ls /dev/cu.usbmodem*
```

### Windows

```
# デバイスマネージャーで COMx ポートを確認
# PuTTY, TeraTerm, Arduino Serial Monitor 等で接続
# ボーレート: 115200
```

## コード内での使用方法

### 通常のprintf

```c
printf("Hello from Badger 2350!\n");
printf("CPU Freq: %u kHz\n", cpu_freq);
```

すべての`printf()`出力が自動的にUSB CDCに送信されます。

### デバッグマクロ（オプション）

より構造化されたログが必要な場合は、`usb_logger.h/c`を使用できます：

```c
#include "usb_logger.h"

usb_logger_init();
usb_logger_wait_ready(5000);  // 5秒待機

usb_log_info("System started");
usb_log_warn("Low battery: %d%%", battery_level);
usb_log_error("Sensor failure");
usb_log_debug("Register value: 0x%08X", reg_value);
```

出力例：
```
[     12345] [INFO ] System started
[     12456] [WARN ] Low battery: 15%
[     12567] [ERROR] Sensor failure
[     12678] [DEBUG] Register value: 0xDEADBEEF
```

## TinyUSBデバッグログ

TinyUSB自体のデバッグログも有効化されています（`CFG_TUSB_DEBUG=2`）：

- レベル0: ログなし
- レベル1: ERROR
- レベル2: WARNING + ERROR (現在の設定)
- レベル3: INFO + WARNING + ERROR

## トラブルシューティング

### デバイスが認識されない

1. USBケーブルがデータ転送対応か確認
2. BOOTSELボタンを押しながらUSB接続
3. dmesg (Linux) または デバイスマネージャー (Windows) で確認

### 出力が表示されない

1. ボーレートが115200に設定されているか確認
2. USB CDCが接続されるまで2秒待機している（`sleep_ms(2000)`）
3. `tud_cdc_connected()` で接続状態を確認

### バッファがいっぱいになる

```c
// 明示的にフラッシュ
fflush(stdout);

// または usb_logger使用時
usb_logger_flush();
```

## 実装の詳細

- **USB VID/PID**: Raspberry Pi Pico デフォルト (0x2E8A:0x000A)
- **CDC ACM**: Abstract Control Model
- **バッファサイズ**:
  - RX: 256バイト
  - TX: 256バイト
  - EP: 64バイト
- **ポーリング間隔**: `tud_task()` で処理

## 参考

- [TinyUSB Documentation](https://docs.tinyusb.org/)
- [Pico SDK USB Documentation](https://www.raspberrypi.com/documentation/pico-sdk/high_level.html#pico_stdio_usb)
