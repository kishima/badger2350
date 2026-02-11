# MicroPython Boot Sequence - Badger 2350

このドキュメントでは、Badger 2350におけるMicroPythonの起動シーケンスを詳細に説明します。

## 目次
- [エントリーポイント](#エントリーポイント)
- [ブートシーケンス](#ブートシーケンス)
- [呼び出しチェーン図](#呼び出しチェーン図)
- [主要な関数とその役割](#主要な関数とその役割)
- [Pythonスクリプトの実行順序](#pythonスクリプトの実行順序)

---

## エントリーポイント

**ファイル**: [build/micropython/ports/rp2/main.c](../build/micropython/ports/rp2/main.c)
**関数**: `main()` (行84-292)

すべての初期化処理とMicroPython実行環境の起動を統括するエントリーポイントです。

---

## ブートシーケンス

### ステージ1: ハードウェアとシステムの初期化 (main.c:85-182)

#### 1. `pendsv_init()` (行90)
- PendSV（Pending Service Call）割り込みハンドラを初期化
- ARM Cortex-Mのチックレス割り込み処理に使用

#### 2. `soft_timer_init()` (行91)
- ソフトウェアタイマーサブシステムを初期化

#### 3. `set_sys_clock_khz(SYS_CLK_KHZ, false)` (行94)
- MCU周波数を48MHzに設定
- ペリフェラルクロックも48MHzに設定

#### 4. `MICROPY_BOARD_STARTUP()` (行97)
- ボード固有の早期起動フック
- カスタムボード初期化を他のハードウェア機能より前に実行可能

#### 5. `rp2_flash_set_timing()` (行100)
- 安全なフラッシュアクセスのためのタイミング分周器を設定

#### 6. `psram_init(MICROPY_HW_PSRAM_CS_PIN)` (行103)
- PSRAM（Pseudo Static RAM）を初期化
- 利用可能な場合はPSRAMサイズを返す
- **条件**: `MICROPY_HW_ENABLE_PSRAM`が定義されている場合のみ

#### 7. `setup_default_uart()` + `mp_uart_init()` (行108-109)
- REPL（Read-Eval-Print Loop）用のUARTを初期化
- **条件**: `MICROPY_HW_ENABLE_UART_REPL`が定義されている場合のみ

#### 8. `mp_thread_init()` (行122)
- スレッドサポートを初期化
- **条件**: `MICROPY_PY_THREAD`が定義されている場合のみ

#### 9. `aon_timer_start()` + `mp_hal_time_ns_set_from_rtc()` (行126-129)
- AON（Always-On）タイマーからリアルタイムクロック（RTC）を初期化
- システム時刻を設定

#### 10. `mp_cstack_init_with_top()` (行132)
- Cスタックの範囲を初期化
- スタック境界の追跡に使用

#### 11. `gc_init()` (行135-147)
- ガベージコレクタ（GC）ヒープを初期化
- **PSRAMあり**: PSRAMをプライマリヒープとして使用
- **PSRAMなし**: 内部RAMヒープを使用
- **オプション**: `MICROPY_GC_SPLIT_HEAP`が有効な場合は分割ヒープ

#### 12. `lwip_init()` + `mdns_resp_init()` (行153-156)
- lwIPネットワークスタックを初期化
- mDNSレスポンダを初期化
- **条件**: `MICROPY_PY_LWIP`が定義されている場合のみ

#### 13. `cyw43_init()` + `cyw43_irq_init()` (行161-178)
- CYW43 WiFi/Bluetoothチップを初期化
- デフォルトSSIDでWiFiアクセスポイントを設定
- **条件**: `MICROPY_PY_NETWORK_CYW43`または`MICROPY_PY_BLUETOOTH_CYW43`が定義されている場合のみ

#### 14. `MICROPY_BOARD_EARLY_INIT()` (行182)
- ボード固有の初期化フック
- ハードウェア機能の初期化後に呼び出される

---

### ステージ2: メインループ開始 (行184)

メインループは無限の`for(;;)`ループでラップされ、ソフトリセットをサポートします。

---

### ステージ3: MicroPython実行環境の初期化 (main.c:187-214)

**ファイル**: [build/micropython/py/runtime.c](../build/micropython/py/runtime.c)
**関数**: `mp_init()` (行71)

#### 15. `mp_init()` (行187)

MicroPythonの主要な初期化関数。主な処理：

- **qstr_init()** (runtime.c:72)
  - クイック文字列（qstr）システムを初期化
  - シンボルのインターニングに使用

- **VM状態の初期化** (runtime.c:75-190)
  - 保留中の例外をクリア
  - スケジューラを初期化（有効な場合）
  - 緊急例外バッファを初期化
  - KeyboardInterrupt例外を初期化
  - コンパイラ状態を初期化
  - モジュール辞書を初期化
  - `__main__`モジュールを初期化
  - 外部モジュール用のローカルとグローバルを設定
  - VFS（仮想ファイルシステム）を初期化
  - `sys.path`と`sys.argv`を初期化
  - システムミュータブル（PS1、PS2、トレースバック制限）を初期化
  - Bluetooth状態を初期化
  - USBデバイス状態を初期化
  - スレッドGILを初期化（有効な場合）
  - ポート固有の初期化関数を呼び出す

#### 16. `mp_obj_list_append(mp_sys_path, MP_OBJ_NEW_QSTR(MP_QSTR__slash_lib))` (行188)
- Pythonモジュール検索パスに"/lib"を追加

#### 17. `readline_init0()` (行191)
- readline/REPLライン編集を初期化

#### 18. `machine_pin_init()` (行192)
- GPIOピンサブシステムを初期化

#### 19. `rp2_pio_init()` (行193)
- PIO（Programmable I/O）ブロックを初期化

#### 20. `rp2_dma_init()` (行194)
- DMA（Direct Memory Access）チャネルを初期化

#### 21. `machine_i2s_init0()` (行196)
- I2Sオーディオインターフェースを初期化
- **条件**: `MICROPY_PY_MACHINE_I2S`が定義されている場合のみ

#### 22. `mp_bluetooth_hci_init()` (行200)
- Bluetooth HCI（Host Controller Interface）を初期化
- **条件**: `MICROPY_PY_BLUETOOTH`が定義されている場合のみ

#### 23. `mod_network_init()` + `mod_network_lwip_init()` (行203-206)
- ネットワークモジュールとlwIP統合を初期化
- **条件**: `MICROPY_PY_NETWORK`と`MICROPY_PY_LWIP`が定義されている場合のみ

---

### ステージ4: ファイルシステムとブートスクリプトの実行 (main.c:209-231)

**ファイル**: [build/micropython/ports/rp2/shared/runtime/pyexec.c](../build/micropython/ports/rp2/shared/runtime/pyexec.c)

#### 24. `pyexec_frozen_module("_boot.py"または"_boot_fat.py", false)` (行211-213)

凍結されたPythonブートモジュールを実行：

- **USB MSCあり**: `_boot_fat.py`を実行
  - **ファイル**: [modules/common/_boot_fat.py](../modules/common/_boot_fat.py)
  - フラッシュストレージにFATファイルシステムをマウント
  - ルートにLFS2ファイルシステムをマウント

- **デフォルト**: `_boot.py`を実行
  - **ファイル**: [build/micropython/ports/rp2/modules/_boot.py](../build/micropython/ports/rp2/modules/_boot.py)
  - フラッシュストレージにLFS2ファイルシステムをマウント

#### 25. `pyexec_file_if_exists("boot.py")` (行217)
- ファイルシステムに存在する場合、ユーザーブートスクリプトを実行
- ユーザーはここにカスタム初期化を追加可能

#### 26. `mp_usbd_init()` (行220)
- USBデバイス（Mass Storage Class）を初期化
- **条件**: `MICROPY_HW_ENABLE_USBDEV`が定義されている場合のみ

---

### ステージ5: REPL (Read-Eval-Print Loop) 実行 (main.c:233-243)

#### 27. `pyexec_file_if_exists("main.py")` (行227)
- main.pyが存在し、boot.pyが強制終了しなかった場合に実行
- **ファームウェアバージョン**: [firmware/main.py](../firmware/main.py)
- **モジュールバージョン**: [modules/common/main.py](../modules/common/main.py)

#### 28. `pyexec_raw_repl()`または`pyexec_friendly_repl()` (行234-242)
- 無限REPLループに入る
- **Raw REPL**: マシン通信用（シリアルプロトコル）
- **Friendly REPL**: 対話的なユーザー入力用
- ソフトリセットがトリガーされるまでループ実行

---

### ステージ6: ソフトリセット (main.c:245-289)

ソフトリセットがトリガーされると、以下のクリーンアップが発生：

#### 29. デイニシャライゼーションシーケンス (行251-275)
- `mod_network_deinit()` - ネットワーク
- `machine_i2s_deinit_all()` - I2S
- `rp2_dma_deinit()` - DMA
- `rp2_pio_deinit()` - PIO
- `mp_bluetooth_deinit()` - Bluetooth
- `machine_pwm_deinit_all()` - PWM
- `machine_pin_deinit()` - GPIO
- `machine_uart_deinit_all()` - UART
- `mp_machine_i2c_target_deinit_all()` - I2C
- `mp_thread_deinit()` - スレッディング
- `soft_timer_deinit()` - ソフトウェアタイマー
- `mp_usbd_deinit()` - USBデバイス
- `gc_sweep_all()` - ガベージコレクション
- `mp_deinit()` - MicroPython実行環境デイニット

#### 30. REPL再初期化
- `setup_default_uart()` + `mp_uart_init()` - UART再初期化
- ステージ3に戻って新しいMicroPython初期化

---

## 呼び出しチェーン図

```
ハードウェアパワーオン
    ↓
[Pico SDK Bootloader - ROM code]
    ↓
main() [main.c:84]
    ↓
┌─────────────────────────────────────────────────┐
│ ステージ1: ハードウェア初期化                     │
├─────────────────────────────────────────────────┤
│ 1.  pendsv_init()                               │
│ 2.  soft_timer_init()                           │
│ 3.  set_sys_clock_khz(48000)                    │
│ 4.  MICROPY_BOARD_STARTUP()                     │
│ 5.  rp2_flash_set_timing()                      │
│ 6.  psram_init()         ← PSRAM初期化          │
│ 7.  setup_default_uart() + mp_uart_init()       │
│ 8.  mp_thread_init()                            │
│ 9.  aon_timer_start() + mp_hal_time_ns_set...() │
│ 10. mp_cstack_init_with_top()                   │
│ 11. gc_init()            ← GCヒープ初期化       │
│ 12. lwip_init() + mdns_resp_init()              │
│ 13. cyw43_init() + cyw43_irq_init() ← WiFi/BT   │
│ 14. MICROPY_BOARD_EARLY_INIT()                  │
└─────────────────────────────────────────────────┘
    ↓
┌─────────────────────────────────────────────────┐
│ ステージ2: MicroPython実行環境初期化              │
├─────────────────────────────────────────────────┤
│ 15. mp_init() [runtime.c:71]                    │
│     ├─ qstr_init()      ← 文字列システム         │
│     ├─ VM状態初期化                              │
│     ├─ モジュール辞書初期化                       │
│     ├─ VFS初期化                                 │
│     └─ sys.path, sys.argv設定                    │
│ 16. mp_obj_list_append(mp_sys_path, "/lib")     │
│ 17. readline_init0()    ← REPLライン編集         │
│ 18. machine_pin_init()  ← GPIO                   │
│ 19. rp2_pio_init()      ← PIO                    │
│ 20. rp2_dma_init()      ← DMA                    │
│ 21. machine_i2s_init0() ← I2S                    │
│ 22. mp_bluetooth_hci_init() ← Bluetooth HCI      │
│ 23. mod_network_init() + mod_network_lwip_init() │
└─────────────────────────────────────────────────┘
    ↓
┌─────────────────────────────────────────────────┐
│ ステージ3: ファイルシステムとブートスクリプト      │
├─────────────────────────────────────────────────┤
│ 24. pyexec_frozen_module("_boot_fat.py")         │
│     └─ ファイルシステムマウント                   │
│ 25. pyexec_file_if_exists("boot.py")             │
│     └─ ユーザーブートスクリプト（オプション）      │
│ 26. mp_usbd_init()      ← USBデバイス            │
└─────────────────────────────────────────────────┘
    ↓
┌─────────────────────────────────────────────────┐
│ ステージ4: メインスクリプトとREPL                  │
├─────────────────────────────────────────────────┤
│ 27. pyexec_file_if_exists("main.py")             │
│     └─ アプリケーションエントリーポイント          │
│ 28. pyexec_friendly_repl()                       │
│     └─ 対話型REPLループ                          │
└─────────────────────────────────────────────────┘
    ↓
[無限REPLループ実行中]
    ↓
[ソフトリセットトリガー]
    ↓
┌─────────────────────────────────────────────────┐
│ ステージ5: デイニシャライゼーション                │
├─────────────────────────────────────────────────┤
│ 29. 各サブシステムのdeinit()                      │
│ 30. ステージ2に戻る                               │
└─────────────────────────────────────────────────┘
```

---

## 主要な関数とその役割

| 関数 | ファイル | 行 | 目的 |
|------|---------|-----|------|
| `main()` | rp2/main.c | 84 | エントリーポイント - すべての初期化を統括 |
| `mp_init()` | py/runtime.c | 71 | MicroPython実行環境の初期化 |
| `pendsv_init()` | pico-sdk | - | PendSV割り込み設定 |
| `soft_timer_init()` | shared/runtime/softtimer.c | - | ソフトウェアタイマーサブシステム |
| `set_sys_clock_khz()` | pico-sdk | - | システムクロック周波数設定 |
| `psram_init()` | rp2_psram.c | - | PSRAM初期化 |
| `gc_init()` | py/gc.c | - | ガベージコレクタ初期化 |
| `cyw43_init()` | pico-sdk | - | WiFi/Bluetoothチップ初期化 |
| `pyexec_frozen_module()` | shared/runtime/pyexec.c | - | 凍結Pythonモジュール実行 |
| `pyexec_file_if_exists()` | shared/runtime/pyexec.c | - | Pythonファイル実行（存在する場合） |
| `pyexec_friendly_repl()` | shared/runtime/pyexec.c | - | 対話型REPLループ |

---

## Pythonスクリプトの実行順序

1. **_boot_fat.py** [modules/common/_boot_fat.py](../modules/common/_boot_fat.py)
   - ファイルシステムセットアップ
   - フラッシュストレージファイルシステムをマウント

2. **boot.py** (オプション - ユーザー提供)
   - カスタム初期化
   - ユーザーストレージからの初期化

3. **main.py** [firmware/main.py](../firmware/main.py)
   - アプリケーションエントリーポイント
   - アプリケーション固有のコード

4. **REPL** (対話型プロンプト)
   - ユーザー入力とコマンド実行

---

## ボード設定ファイル

### ボードヘッダー
**ファイル**: [board/pimoroni_badger2350.h](../board/pimoroni_badger2350.h)
- ボード固有のピンアサイン定義
- CYW43 WiFi/Bluetoothチップピン設定
- フラッシュサイズ設定（16MB）
- RTC I2C設定
- LEDとボタンピン定義

### ボード設定
**ファイル**: [board/mpconfigboard.h](../board/mpconfigboard.h)
- `MICROPY_HW_BOARD_NAME` = "Pimoroni Badger 2350"
- `MICROPY_HW_ENABLE_PSRAM` = 1 (PSRAM有効)
- `MICROPY_HW_USB_MSC` = 1 (USBマスストレージ)
- `MICROPY_PY_NETWORK` = 1 (ネットワークサポート)
- `MICROPY_PY_LWIP` = 1 (lwIPスタック)
- `MICROPY_PY_NETWORK_CYW43` = 1 (CYW43ドライバ)
- `MICROPY_PY_BLUETOOTH` = 1 (Bluetoothサポート)

### CMakeビルド設定
**ファイル**: [board/mpconfigboard.cmake](../board/mpconfigboard.cmake)
- プラットフォーム: RP2350
- 凍結マニフェスト: `board/manifest.py`

### 凍結モジュールマニフェスト
**ファイル**: [board/manifest.py](../board/manifest.py)
- ネットワークバンドルを凍結
- asyncio、urllib、MQTT、aioble を含む
- `modules/python/`と`modules/common/`からカスタムモジュールを凍結

---

## まとめ

MicroPythonの起動は以下の流れで実行されます：

1. **ハードウェア初期化** - クロック、PSRAM、WiFi/BTチップなど
2. **MicroPython実行環境初期化** - VM、GC、GPIO、PIO、DMAなど
3. **ファイルシステムマウント** - `_boot_fat.py`実行
4. **ユーザースクリプト実行** - `boot.py` → `main.py`
5. **REPLループ** - 対話型インターフェース

この設計により、ハードウェアリソースの適切な初期化とPythonスクリプトの柔軟な実行が可能になっています。
