//  WakeAlarmApp.swift
//  Wake Alarm — iOS companion to the ESP32 NFC-locked alarm.
//
//  Shows the current alarm state pulled from the ESP32 and, when the
//  alarm has fired, locks the screen into a "SCAN THE NFC CARD" state.
//
//  NOTE: The ESP32 is the source of truth for actually dismissing the
//  alarm (it accepts the correct card on its RC522). The iOS app can
//  mirror the state and optionally read a tag via Core NFC as an extra
//  device-side cue, but the hardware gate is what truly silences it.

import SwiftUI

@main
struct WakeAlarmApp: App {
    var body: some Scene {
        WindowGroup {
            AlarmView()
        }
    }
}
