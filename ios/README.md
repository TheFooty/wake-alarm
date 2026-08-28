# iOS companion — Wake Alarm

A small SwiftUI app that mirrors the ESP32's alarm state and gives the
phone a locked "SCAN THE NFC CARD" screen once the alarm is ringing.

## Files
- `WakeAlarmApp.swift` — app entry point
- `AlarmView.swift` — three-screen UI (armed / locked-ringing / dismissed)
- `AlarmViewModel.swift` — polls ESP32 `/api/status`, wraps Core NFC
- `Info.plist` — enables `NFCReaderUsageDescription`

## Setup (Xcode)
1. Open the project in Xcode (create an app bundle / project container here).
2. Under **Signing & Capabilities**, add the **Near Field Communication Tag Reading** capability (or set entitlements).
3. `Info.plist` already declares `NFCReaderUsageDescription`.
4. Set `espBase` in `AlarmViewModel.swift` to your ESP32's IP.
5. Run on a physical iPhone (Core NFC needs a real device, with
   Background NFC in supported cases).

## Important (design note)
The **ESP32 is the source of truth**: the phone can *show* the locked
screen and read a tag, but the phone does NOT have to be the thing that
turns the light on. The RC522 on the ESP32 physically gates dismissal.
The phone app's Core NFC reading is an optional secondary cue, not the
security mechanism — decide in the build whether you want phone-scan to
also be required or just a display mirror.

## Next
- Time picker + POST to set alarm from the phone.
- Background NFC session for the "app locked" UX.