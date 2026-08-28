# Bring-up Guide

## 0. Prerequisites
- ESP32 DevKit, CC1101, RC522, an NFC tag/card, USB cable.
- PlatformIO (recommended) or Arduino IDE with:
  - ESP32 board package
  - SmartRC-CC1101-Driver-Lib, rc-switch, MFRC522, NTPClient

## 1. Flash the RF sniffer
```bash
cd Documents/WakeAlarm/firmware
pio run -e sniffer -t upload
pio device monitor
```
- Point the Harbor Breeze remote at the CC1101, press **Light**.
- Copy the printed decimal + bit length + pulse length + protocol into
  `config.h` (`RF_LIGHT_ON_CODE`, `RF_LIGHT_BITLEN`, `RF_PULSE_US`,
  `RF_PROTOCOL`).

## 2. Get your NFC card UID
- Flash any MFRC522 "dump info" example, or temporarily print `rfid.uid.uidByte`
  at boot in `wake_alarm.ino`, scan the card, note the UID bytes.
- Put them in `config.h` as `NFC_ALLOWED_UID`.

## 3. Flash the alarm
```bash
pio run -e alarm -t upload
```
- Watch Serial for `IP:` — that's the device's address for `/api/status`.

## 4. Set Wi-Fi + alarm time in config.h
`WIFI_SSID`, `WIFI_PASS`, `ALARM_HOUR`, `ALARM_MIN`, `NTP_OFFSET_SEC`.

## 5. Verify
- At the alarm time: Serial prints `[Alarm] FIRED`, then `[Alarm] waiting for NFC card…`.
- Scan the allowed card → `[Alarm] VALID card — light on, alarm dismissed.`
- Wrong card → nothing (keeps ringing).

## Troubleshooting
| Symptom | Fix |
|---|---|
| "CC1101 NOT found" | Check 3.3V rail + SPI pins; remove DFPlayer if sharing pins |
| Remote code wrong / fan not responding | Re-capture; try pulse ±20µs; bump `RF_REPEATS` |
| NFC not detecting | Antenna coil exposed; try `RxGain_max`; verify card is MIFARE-compatible |
| Time wrong by 1h | Adjust `NTP_OFFSET_SEC` for CST/CDT |
