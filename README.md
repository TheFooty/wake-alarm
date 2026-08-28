# Wi-Fi Light-Wake Alarm (ESP32)

A standalone wake-up alarm that turns on your light and plays a looping
alarm MP3 at a scheduled time — and can only be silenced from your phone.

Combines the ESP32 alarm-clock + CC1101 fan-controller briefs into ONE app.

## How it works
1. **ESP32** connects to Wi-Fi and syncs time via **NTP**.
2. You open a small **web page from your phone** (`http://<esp32-ip>/`) and
   set the alarm time (or it uses the stored default).
3. At the scheduled time, the ESP32:
   - Sends the **Harbor Breeze RF code** over the **CC1101 (315 MHz)** to
     turn the ceiling-fan light ON (or set fan speed).
   - Starts the **DFPlayer Mini** looping the alarm MP3 at **max volume (30)**.
4. The alarm keeps sounding until you hit **Dismiss** on your phone web page
   → DFPlayer stops, light command sent off.

## Hardware
| Part | Role | Pin (ESP32) |
|---|---|---|
| ESP32 DevKit | Brain / WiFi / NTP / web | — |
| CC1101 (315 MHz) | RF transmit to fan remote codes | VCC→3V3, GND→GND, CSN→GPIO5, SCK→GPIO18, MOSI→GPIO23, MISO→GPIO19, GDO0→GPIO4 |
| DFPlayer Mini | MP3 player (alarm audio) | VCC→5V, GND→GND, RX→GPIO16, TX→GPIO17, SPK_1/SPK_2→4Ω 3W speaker |
| microSD card | holds `01/0001.mp3` (the alarm track) | — |
| (opt) RC522 NFC | optional NFC-dismiss method | VCC→3V3, GND, SDA→GPIO21, SCK→GPIO18, MOSI→GPIO23, MISO→GPIO19, RST→GPIO22 |

> **CC1101 logic is 3.3V only — NEVER 5V.** DFPlayer Mini needs 5V (its
> audio amp and speaker), keep it separate from the 3.3V CC1101 rail.

## Getting the RF codes (before it works!)
The controller can't send the right code until you capture it once. Run
`rf_sniffer.ino` (see below), point the Harbor Breeze remote at the CC1101,
press Light/Fan buttons, and copy the decoded codes into `rf_capture.h`.

## Firmware files
- `rf_sniffer.ino` — Phase 1: decode the remote's 315 MHz ASK/OOK codes.
- `rf_capture.h` — edit after sniffing: store `{code, bitLength, protocolId, pulseLength}` for Light, High, Med, Low, Off.
- `wake_alarm.ino` — the full alarm app.

## Libraries (Arduino Library Manager)
- **ELECHOUSE_CC1101_SRC_DRV** (SmartRC-CC1101-Driver-Lib by LSatan)
- **rc-switch** (sui77)
- **DFRobotDFPlayerMini** (or `DFPlayer Mini MP3` by Makuna)
- Built-ins: WiFi.h, WebServer.h, Preferences.h, NTPClient.h (install NTPClient by Fabrice Weinberg)

## Configuration (top of wake_alarm.ino)
```cpp
#define WIFI_SSID   "your_wifi"
#define WIFI_PASS   "your_password"
#define ALARM_HOUR  6        // 24h default alarm time (e.g. 6 = 6:00 AM)
#define ALARM_MIN   0
```

## Dismiss behavior
- Phone: `POST /api/dismiss` (or the web button) → stops MP3, sends Light-off.
- A sorry/`/api/status` shows current time + alarm + whether ringing.
