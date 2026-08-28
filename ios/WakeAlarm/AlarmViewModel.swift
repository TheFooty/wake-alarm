//  AlarmViewModel.swift
//  Owns alarm state, polls the ESP32, and wraps Core NFC scanning.

import Foundation
import SwiftUI
import CoreNFC

enum AlarmUIScreen { case armed, ringing, dismissed }

final class AlarmViewModel: NSObject, ObservableObject {
    @Published var state: AlarmUIScreen = .armed
    @Published var alarmTimeText = "--:--"
    @Published var isScanning = false

    // Set to your ESP32's IP (printed in Serial at boot).
    private let espBase = "http://192.168.1.100"

    private var session: NFCNDEFReaderSession?

    // MARK: - Polling

    func startPolling() {
        Timer.scheduledTimer(withTimeInterval: 3.0, repeats: true) { [weak self] _ in
            self?.refreshStatus()
        }
    }

    func refreshStatus() {
        guard let url = URL(string: "\(espBase)/api/status") else { return }
        var req = URLRequest(url: url)
        req.timeoutInterval = 4
        URLSession.shared.dataTask(with: req) { data, _, _ in
            guard let data, let obj = try? JSONDecoder().decode(Status.self, from: data) else { return }
            DispatchQueue.main.async {
                switch obj.state {
                case "ringing", "scan_wait":
                    self.state = .ringing
                case "dismissed":
                    self.state = .dismissed
                default:
                    self.state = .armed
                }
                self.alarmTimeText = obj.alarm
            }
        }.resume()
    }

    func setAlarm() {
        // Real implementation: present a time picker, POST to ESP32, or update local.
        alarmTimeText = "06:00"
    }

    // MARK: - Core NFC

    func beginNfcScan() {
        guard NFCNDEFReaderSession.readingAvailable else { return }
        isScanning = true
        session = NFCNDEFReaderSession(delegate: self, queue: .main, invalidateAfterFirstRead: true)
        session?.alertMessage = "Scan the NFC card to confirm."
        session?.begin()
    }
}

extension AlarmViewModel: NFCNDEFReaderSessionDelegate {
    func readerSession(_ session: NFCNDEFReaderSession, didInvalidateWithError error: Error) {
        DispatchQueue.main.async { self.isScanning = false }
    }

    func readerSession(_ session: NFCNDEFReaderSession, didDetectNDEFs messages: [NFCNDEFMessage]) {
        DispatchQueue.main.async {
            self.isScanning = false
            // Optionally send a confirm to the ESP32 here.
        }
    }
}

private struct Status: Decodable {
    let state: String
    let now: String
    let alarm: String
}