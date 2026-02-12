/*
 * TinyUSB Configuration for Badger 2350
 * Enables USB CDC and debug logging
 */

#ifndef TUSB_CONFIG_H
#define TUSB_CONFIG_H

#ifdef __cplusplus
extern "C" {
#endif

//--------------------------------------------------------------------
// COMMON CONFIGURATION
//--------------------------------------------------------------------

// RHPort number used for device
#ifndef BOARD_TUD_RHPORT
#define BOARD_TUD_RHPORT 0
#endif

#ifndef BOARD_TUD_MAX_SPEED
#define BOARD_TUD_MAX_SPEED OPT_MODE_DEFAULT_SPEED
#endif

//--------------------------------------------------------------------
// DEVICE CONFIGURATION
//--------------------------------------------------------------------

#ifndef CFG_TUSB_RHPORT0_MODE
#define CFG_TUSB_RHPORT0_MODE (OPT_MODE_DEVICE | BOARD_TUD_MAX_SPEED)
#endif

// CFG_TUSB_DEBUG
// 0 = no debug, 1 = error, 2 = warning, 3 = info
#ifndef CFG_TUSB_DEBUG
#define CFG_TUSB_DEBUG 2
#endif

// Enable Device stack
#define CFG_TUD_ENABLED 1

// Device mode with RP2040 USB controller
#define CFG_TUD_ENDPOINT0_SIZE 64

//------------- CLASS -------------//
#define CFG_TUD_CDC 1
#define CFG_TUD_MSC 0
#define CFG_TUD_HID 0
#define CFG_TUD_MIDI 0
#define CFG_TUD_VENDOR 0

// CDC FIFO size of TX and RX
#define CFG_TUD_CDC_RX_BUFSIZE 256
#define CFG_TUD_CDC_TX_BUFSIZE 256

// CDC Endpoint transfer buffer size, more is faster
#define CFG_TUD_CDC_EP_BUFSIZE 64

//--------------------------------------------------------------------
// CONFIGURATION OPTIONS FOR PICO SDK
//--------------------------------------------------------------------

// Use Pico SDK's TinyUSB port
#define CFG_TUSB_OS OPT_OS_PICO

// Debug log output function
#define CFG_TUSB_DEBUG_PRINTF printf

#ifdef __cplusplus
}
#endif

#endif /* TUSB_CONFIG_H */
