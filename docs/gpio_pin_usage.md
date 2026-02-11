# Pimoroni Badger 2350 GPIO Pin Usage

このドキュメントでは、Badger 2350（RP2350ベース）の全GPIO使用状況を詳細にまとめています。

## 目次
- [GPIO Pin Map](#gpio-pin-map)
- [CYW43拡張GPIO](#cyw43拡張gpio)
- [機能別サマリー](#機能別サマリー)
- [未使用GPIO](#未使用gpio)
- [ピン制約と特記事項](#ピン制約と特記事項)

---

## GPIO Pin Map

### RP2350 GPIO Pins (Bank 0)

| GPIO Pin | ラベル/名前 | 機能/用途 | プル設定 | 備考 | ソースファイル |
|----------|------------|-----------|---------|------|---------------|
| **GPIO0** | CL0 / BW_LED_0 | リア白色LED 0 | - | PWM対応 | board/pimoroni_badger2350.h:29, board/pins.csv:1 |
| **GPIO1** | CL1 / BW_LED_1 | リア白色LED 1 | - | PWM対応 | board/pimoroni_badger2350.h:30, board/pins.csv:2 |
| **GPIO2** | CL2 / BW_LED_2 | リア白色LED 2 | - | PWM対応 | board/pimoroni_badger2350.h:31, board/pins.csv:3 |
| **GPIO3** | CL3 / BW_LED_3 | リア白色LED 3 | - | PWM対応 | board/pimoroni_badger2350.h:32, board/pins.csv:4 |
| **GPIO4** | I2C_SDA / BW_RTC_I2C_SDA | I2C0 SDA (RTC通信) | - | PCF85063A RTC接続 | board/pimoroni_badger2350.h:25, board/pins.csv:5 |
| **GPIO5** | I2C_SCL / BW_RTC_I2C_SCL | I2C0 SCL (RTC通信) | - | PCF85063A RTC接続 | board/pimoroni_badger2350.h:26, board/pins.csv:6 |
| **GPIO6** | BUTTON_DOWN / BW_SWITCH_DOWN | ユーザーボタン - Down | Pull-up | アクティブLow | board/pimoroni_badger2350.h:41, board/pins.csv:7 |
| **GPIO7** | BUTTON_A / BW_SWITCH_A | ユーザーボタン - A | Pull-up | アクティブLow | board/pimoroni_badger2350.h:37, board/pins.csv:8 |
| **GPIO8** | BW_PSRAM_CS | PSRAMチップセレクト | - | XIP_CS1機能使用 | board/pimoroni_badger2350.h:34 |
| **GPIO9** | BUTTON_B / BW_SWITCH_B | ユーザーボタン - B | Pull-up | アクティブLow | board/pimoroni_badger2350.h:38, board/pins.csv:9 |
| **GPIO10** | BUTTON_C / BW_SWITCH_C | ユーザーボタン - C | Pull-up | アクティブLow | board/pimoroni_badger2350.h:39, board/pins.csv:10 |
| **GPIO11** | BUTTON_UP / BW_SWITCH_UP | ユーザーボタン - Up | Pull-up | アクティブLow | board/pimoroni_badger2350.h:40, board/pins.csv:11 |
| **GPIO12** | VBUS_DETECT / BW_VBUS_DETECT | USB VBUS検出 | No pull | アクティブHigh、ウェイクアップソース | board/pimoroni_badger2350.h:51, board/pins.csv:12 |
| **GPIO13** | RTC_ALARM / BW_RTC_ALARM | RTCアラーム割り込み | Pull-up | アクティブLow、ウェイクアップソース | board/pimoroni_badger2350.h:52, board/pins.csv:14 |
| **GPIO14** | BUTTON_RESET / BW_RESET_SW | リセット/スリープ/電源ボタン | Pull-up | 長押し検出 | board/pimoroni_badger2350.h:45, board/pins.csv:15 |
| **GPIO15** | BUTTON_INT / BW_SWITCH_INT | ボタン割り込みライン | Pull-up | アクティブLow、ウェイクアップソース | board/pimoroni_badger2350.h:54, board/pins.csv:16 |
| **GPIO16** | INKY_BUSY | E-Paperディスプレイ Busy | Input | SSD1680 busyシグナル | standalone_test/src/main.c:22, board/pins.csv:17 |
| **GPIO17** | INKY_CS | E-Paperディスプレイ CS | Output | SSD1680 SPI CS | standalone_test/src/main.c:18, board/pins.csv:18 |
| **GPIO18** | INKY_SCLK | E-Paperディスプレイ SPI Clock | SPI機能 | SSD1680 SPI0 SCK | standalone_test/src/main.c:20, board/pins.csv:19 |
| **GPIO19** | INKY_MOSI | E-Paperディスプレイ SPI MOSI | SPI機能 | SSD1680 SPI0 TX | standalone_test/src/main.c:21, board/pins.csv:20 |
| **GPIO20** | INKY_DC | E-Paperディスプレイ Data/Command | Output | SSD1680 D/C選択 | standalone_test/src/main.c:19, board/pins.csv:21 |
| **GPIO21** | INKY_RES | E-Paperディスプレイ Reset | Output | SSD1680 リセットライン | standalone_test/src/main.c:23, board/pins.csv:22 |
| **GPIO22** | BUTTON_HOME / BW_SWITCH_HOME | Homeボタン (Boot) | Pull-up | アクティブLow、ウェイクアップ不可 | board/pimoroni_badger2350.h:53, board/pins.csv:23 |
| **GPIO23** | CYW43_WL_REG_ON | WiFiチップ電源イネーブル | Output | CYW43電源制御 | board/pimoroni_badger2350.h:130 |
| **GPIO24** | CYW43_WL_DATA_OUT/IN/WAKE | WiFiチップ SPIデータ & IRQ | 双方向 | CYW43 SPIデータ + ホストウェイク | board/pimoroni_badger2350.h:135,140,145 |
| **GPIO25** | CYW43_WL_CS | WiFiチップセレクト | Output | CYW43 SPI チップセレクト | board/pimoroni_badger2350.h:155 |
| **GPIO26** | VBAT_SENSE | バッテリー電圧センス | ADC | 2倍電圧分割 | board/pins.csv:24 |
| **GPIO27** | POWER_EN / BW_SW_POWER_EN | I2C電源イネーブル | Output | RTC I2Cインターフェースに電源供給 | board/pimoroni_badger2350.h:48, board/pins.csv:25 |
| **GPIO28** | SENSE_1V1 | 1.1V基準電圧センス | ADC | バッテリー計算用電圧基準 | board/pins.csv:26 |
| **GPIO29** | CYW43_WL_CLOCK | WiFi SPI Clock | Output | CYW43 SPIクロックライン | board/pimoroni_badger2350.h:150 |
| **GPIO30-47** | - | **未使用** | - | 拡張用に利用可能 | - |

---

## CYW43拡張GPIO

CYW43 WiFi/Bluetoothチップは、I2Cエクスパンダーのように追加のGPIOピンを提供します。

| 仮想GPIO | ラベル | 機能 | 備考 | ソースファイル |
|----------|--------|------|------|---------------|
| **EXT_GPIO0** | CYW43_WL_GPIO_LED | LED (WiFiチップ上) | ステータスLED | - |
| **EXT_GPIO1** | CYW43_WL_GPIO_VBUS_PIN | VBUS Sense | USB接続検出 | - |
| **EXT_GPIO2** | CHARGE_STAT | バッテリー充電ステータス | 充電中はアクティブLow | board/pins.csv:13 |

---

## 機能別サマリー

### LEDライト（4ピン）
| GPIO | 名前 | 用途 |
|------|------|------|
| GPIO0 | BW_LED_0 | リア白色LED 0 (PWM) |
| GPIO1 | BW_LED_1 | リア白色LED 1 (PWM) |
| GPIO2 | BW_LED_2 | リア白色LED 2 (PWM) |
| GPIO3 | BW_LED_3 | リア白色LED 3 (PWM) |

### I2C通信（3ピン）
| GPIO | 名前 | 用途 |
|------|------|------|
| GPIO4 | I2C_SDA | RTC通信用SDA |
| GPIO5 | I2C_SCL | RTC通信用SCL |
| GPIO27 | POWER_EN | I2C電源イネーブル |

**接続先**: PCF85063A リアルタイムクロック (RTC)

### ユーザーボタン（6ピン）
| GPIO | 名前 | 機能 | ウェイクアップ |
|------|------|------|--------------|
| GPIO6 | BUTTON_DOWN | Downボタン | ○ (GPIO15経由) |
| GPIO7 | BUTTON_A | Aボタン | ○ (GPIO15経由) |
| GPIO9 | BUTTON_B | Bボタン | ○ (GPIO15経由) |
| GPIO10 | BUTTON_C | Cボタン | ○ (GPIO15経由) |
| GPIO11 | BUTTON_UP | Upボタン | ○ (GPIO15経由) |
| GPIO22 | BUTTON_HOME | Homeボタン | × |

**注意**: GPIO22 (Home)はブートモード切替用のため、ウェイクアップソースとして使用不可

### システム制御（3ピン）
| GPIO | 名前 | 用途 | ウェイクアップ |
|------|------|------|--------------|
| GPIO13 | RTC_ALARM | RTCアラーム割り込み | ○ |
| GPIO14 | BUTTON_RESET | リセット/スリープボタン | - |
| GPIO15 | BUTTON_INT | ボタン割り込みライン | ○ |

### E-Paper ディスプレイ - SSD1680（6ピン、SPI0）
| GPIO | 名前 | 信号 | 方向 |
|------|------|------|------|
| GPIO16 | INKY_BUSY | Busyシグナル | Input |
| GPIO17 | INKY_CS | チップセレクト | Output |
| GPIO18 | INKY_SCLK | SPI Clock | Output |
| GPIO19 | INKY_MOSI | SPI MOSI | Output |
| GPIO20 | INKY_DC | Data/Command選択 | Output |
| GPIO21 | INKY_RES | リセット | Output |

**ディスプレイIC**: SSD1680 (E-Ink Controller)

### CYW43 WiFi/Bluetooth（5ピン、PIO SPI）
| GPIO | 名前 | 信号 | 方向 |
|------|------|------|------|
| GPIO23 | CYW43_WL_REG_ON | 電源イネーブル | Output |
| GPIO24 | CYW43_WL_DATA | SPIデータ + IRQ | 双方向 |
| GPIO25 | CYW43_WL_CS | チップセレクト | Output |
| GPIO29 | CYW43_WL_CLOCK | SPI Clock | Output |

**WiFi/BTチップ**: CYW43439 (Infineon)

### PSRAM（1ピン）
| GPIO | 名前 | 信号 |
|------|------|------|
| GPIO8 | BW_PSRAM_CS | チップセレクト (XIP_CS1) |

**PSRAM**: QSPI接続、XIP_CS1機能使用

### 電源とバッテリー（3ピン + 1拡張GPIO）
| GPIO | 名前 | 機能 | タイプ |
|------|------|------|--------|
| GPIO12 | VBUS_DETECT | USB電源検出 | Digital Input |
| GPIO26 | VBAT_SENSE | バッテリー電圧 | ADC (2倍分圧) |
| GPIO28 | SENSE_1V1 | 1.1V基準電圧 | ADC |
| EXT_GPIO2 | CHARGE_STAT | 充電状態 | Digital Input (CYW43) |

---

## 未使用GPIO

### RP2350仕様
- **総GPIO数**: 48ピン（GPIO0-47）
- **使用済み**: 30ピン（GPIO0-29）
- **未使用**: 18ピン（**GPIO30-47**）

### 拡張可能なピン

以下のGPIOピンは現在未使用で、拡張用に利用可能です：

| GPIO範囲 | ピン数 | 利用可能な機能 |
|----------|--------|---------------|
| **GPIO30-31** | 2 | ADC、PWM、I2C、SPI、UART |
| **GPIO32-47** | 16 | GPIO、PWM、I2C、SPI、UART、PIO |

### 拡張時の推奨用途

#### 追加可能なペリフェラル
- **ADC**: GPIO26-29 (4ch使用中), GPIO30-31 (利用可能)
- **I2C**: I2C1（GPIO30-31など）をセンサー用に追加
- **SPI**: SPI1をSD カードや追加デバイス用に
- **UART**: UART1を外部通信用に
- **PIO**: 追加のカスタムプロトコル実装

#### 推奨拡張例
```
GPIO30-31: I2C1 (外部センサー: 温湿度、加速度センサーなど)
GPIO32-35: SPI1 (SDカード、追加フラッシュなど)
GPIO36-37: UART1 (GPS、デバッグコンソールなど)
GPIO38-45: 汎用GPIO (追加ボタン、LED、モーターなど)
GPIO46-47: 予備
```

---

## ピン制約と特記事項

### ウェイクアップソース

スリープモードからデバイスを起動できるピン：

| GPIO | 信号名 | トリガー | ウェイクアップレジスタ |
|------|--------|---------|---------------------|
| GPIO12 | VBUS_DETECT | USB接続 (High) | PWRUP0 |
| GPIO13 | RTC_ALARM | RTCアラーム (Low) | GPIO割り込み |
| GPIO15 | BUTTON_INT | ボタン押下 (Low) | GPIO割り込み |

**重要**: GPIO22 (BUTTON_HOME)は**ウェイクアップソースとして使用不可**（ブートモード専用ピン）

### ADCピン

RP2350はADC0-3の4チャンネルを持ちます：

| ADCチャンネル | GPIO | 用途 | 備考 |
|--------------|------|------|------|
| ADC0 | GPIO26 | バッテリー電圧 | 2倍電圧分圧 |
| ADC1 | GPIO27 | - | デジタルI/O使用中 |
| ADC2 | GPIO28 | 1.1V基準電圧 | 基準電圧測定 |
| ADC3 | GPIO29 | - | デジタルI/O使用中 |
| - | GPIO30-31 | **利用可能** | 拡張用ADC |

### SPI使用状況

| SPIインターフェース | GPIO | 用途 |
|-------------------|------|------|
| **SPI0** | GPIO16-21 | E-Paper ディスプレイ (SSD1680) |
| **PIO SPI** | GPIO23-25,29 | CYW43 WiFi/Bluetooth |
| **SPI1** | - | **未使用（拡張可能）** |

### I2C使用状況

| I2Cインターフェース | GPIO | 用途 |
|-------------------|------|------|
| **I2C0** | GPIO4-5 | RTC (PCF85063A) |
| **I2C1** | - | **未使用（拡張可能）** |

### UART使用状況

| UARTインターフェース | GPIO | 用途 |
|---------------------|------|------|
| **UART0** | USB経由 | REPL/デバッグコンソール |
| **UART1** | - | **未使用（拡張可能）** |

### PWM使用状況

PWM対応ピンのうち、以下を使用中：

| PWMスライス | GPIO | 用途 |
|------------|------|------|
| PWM0 A/B | GPIO0-1 | LED 0-1 |
| PWM1 A/B | GPIO2-3 | LED 2-3 |
| その他 | GPIO30-47 | **利用可能** |

### 特殊機能ピン

#### XIP（Execute In Place）
- **GPIO8**: XIP_CS1 (PSRAMチップセレクト専用)
  - QSPI機能として固定
  - 汎用GPIOとしては使用不可

#### BootSel機能
- **GPIO22**: BootSelボタンとして使用
  - 起動時に押下することでUSBブートモードに入る
  - ウェイクアップソースとしては使用不可

#### 電源制御
- **GPIO27**: I2C電源制御
  - RTC通信前にHighにして電源供給

---

## ピン配置図（概要）

```
RP2350 (Badger 2350)
┌─────────────────────────────────────────┐
│                                         │
│  GPIO0-3    : LEDs (PWM)                │
│  GPIO4-5    : I2C0 (RTC)                │
│  GPIO6-11   : User Buttons              │
│  GPIO12     : VBUS Detect               │
│  GPIO13     : RTC Alarm                 │
│  GPIO14-15  : System Control            │
│  GPIO16-21  : E-Paper SPI0              │
│  GPIO22     : Home Button (BootSel)     │
│  GPIO23-25  : CYW43 WiFi SPI            │
│  GPIO26,28  : ADC (Battery/Ref)         │
│  GPIO27     : I2C Power Enable          │
│  GPIO29     : CYW43 WiFi Clock          │
│                                         │
│  GPIO30-47  : ** AVAILABLE **           │
│                                         │
└─────────────────────────────────────────┘
```

---

## 参考ファイル

- **ボードヘッダー**: [board/pimoroni_badger2350.h](../board/pimoroni_badger2350.h)
- **ピン定義CSV**: [board/pins.csv](../board/pins.csv)
- **スタンドアロンテスト**: [standalone_test/src/main.c](../standalone_test/src/main.c)
- **MicroPython設定**: [board/mpconfigboard.h](../board/mpconfigboard.h)

---

## まとめ

- **使用中GPIO**: 30ピン (GPIO0-29)
- **未使用GPIO**: 18ピン (**GPIO30-47**)
- **CYW43拡張GPIO**: 3ピン
- **主要ペリフェラル**: E-Paper (SPI0), WiFi/BT (PIO SPI), RTC (I2C0)
- **拡張可能**: I2C1, SPI1, UART1, GPIO30-47

Badger 2350は十分な拡張性を持ち、追加センサーやペリフェラルの接続が可能です。
