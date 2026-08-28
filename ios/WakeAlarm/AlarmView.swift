//  AlarmView.swift
//  Main UI: shows alarm state; when ringing, locks into a full-screen
//  "SCAN NFC CARD" gate that the user can't dismiss normally.

import SwiftUI
import CoreNFC

struct AlarmView: View {
    @StateObject private var vm = AlarmViewModel()

    var body: some View {
        ZStack {
            // Background
            LinearGradient(
                colors: [Color.black, Color(red: 0.12, green: 0.05, blue: 0.0)],
                startPoint: .top, endPoint: .bottom
            )
            .ignoresSafeArea()

            switch vm.state {
            case .armed:
                ArmedView(time: vm.alarmTimeText, onSet: vm.setAlarm)
            case .ringing:
                RingingLockView(onScan: vm.beginNfcScan, isScanning: vm.isScanning)
            case .dismissed:
                DismissedView()
            }
        }
        .onAppear { vm.startPolling() }
    }
}

// MARK: - Sub-views

struct ArmedView: View {
    let time: String
    let onSet: () -> Void

    var body: some View {
        VStack(spacing: 20) {
            Spacer()
            Image(systemName: "alarm")
                .font(.system(size: 60))
                .foregroundColor(.orange)
            Text("Alarm armed")
                .font(.title.bold())
                .foregroundColor(.white)
            Text("Wake time: \(time)")
                .font(.title3)
                .foregroundColor(.white.opacity(0.8))
            Button("Change wake time", action: onSet)
                .buttonStyle(.borderedProminent)
                .tint(.orange)
            Spacer()
        }
    }
}

struct RingingLockView: View {
    let onScan: () -> Void
    let isScanning: Bool

    var body: some View {
        VStack(spacing: 22) {
            Spacer()
            Image(systemName: "lock.fill")
                .font(.system(size: 56))
                .foregroundColor(.white)
            Text("ALARM ACTIVE")
                .font(.system(size: 34, weight: .black))
                .foregroundColor(.white)
            Text("The only way to stop it is to scan the NFC card on the device.")
                .multilineTextAlignment(.center)
                .foregroundColor(.white.opacity(0.85))
                .padding(.horizontal, 30)
            Button {
                onScan()
            } label: {
                HStack {
                    Image(systemName: "wave.3.right")
                    Text(isScanning ? "Scanning…" : "Tap to scan NFC")
                }
                .font(.headline)
                .padding()
                .frame(maxWidth: 280)
                .background(Color.orange)
                .foregroundColor(.white)
                .clipShape(Capsule())
            }
            .disabled(isScanning)
            Spacer()
        }
    }
}

struct DismissedView: View {
    var body: some View {
        VStack(spacing: 20) {
            Spacer()
            Image(systemName: "checkmark.seal.fill")
                .font(.system(size: 60))
                .foregroundColor(.green)
            Text("Alarm dismissed")
                .font(.title.bold())
                .foregroundColor(.white)
            Text("Light is on. Good morning!")
                .foregroundColor(.white.opacity(0.8))
            Spacer()
        }
    }
}
