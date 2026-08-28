// WakeAlarm — configuration
// Edit these before flashing. All purchased modules are in the 
// connected (left) order list; pins match README.

#pragma once

// ── Wi-Fi ──
#define WIFI_SSID       "YourNetwork"
#define WIFI_PASS       "YourPassword"

// ── Alarm time (24h, local = UTC + CST/CDT offset handled by NTPClient) ──
#define ALARM_HOUR      6        // 6 = 6:00 AM
#define ALARM_MIN       0
#define NTP_OFFSET_SEC  (-5 * 3600)   // Central: -6 CST / -5 CDT; adjust as needed
#define NTP_INTERVAL_MS 3600000L      // resync hourly

// ── CC1101 RF (fan light) ──
// Fill after running rf_sniffer.ino and capturing the codes.
#define RF_LIGHT_ON_CODE   0x000000UL  // replace with captured decimal
#define RF_LIGHT_BITLEN    24
#define RF_PULSE_US        350         // replace with captured pulse length (µs)
#define RF_PROTOCOL        1
#define RF_REPEATS         10

// ── RC522 NFC (dismiss card) ──
// The card UID (4 or 7 bytes, comma-separated) that is allowed to dismiss.
// Read it by flashing the MFRC522 dump-info example, or print in firmware.
#define NFC_ALLOWED_UID    {0x00, 0x00, 0x00, 0x00}
#define NFC_UID_LEN        4
#define NFC_SCAN_TIMEOUT_MS 120000L   // how long we listen for the card (see README)

// ── Pins ──
// CC1101 SPI
#define CC_CSN    5
#define CC_SCK    18
#define CC_MOSI   23
#define CC_MISO   19
#define CC_GDO0   4
// RC522 SPI (shares SPI bus with CC1101)
#define RC522_SS  21
#define RC522_RST 22
// DFPlayer (UART) — optional alarm audio
#define DFPLAYER_RX 16   // ESP32 RX → DFPlayer TX
#define DFPLAYER_TX 17

// ── Web status endpoint ──
#define HTTP_PORT 80