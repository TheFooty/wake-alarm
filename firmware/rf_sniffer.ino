/*
 * WakeAlarm — RF Sniffer (Phase 1)
 * Captures the Harbor Breeze ceiling-fan remote codes (315 MHz ASK/OOK)
 * on an ESP32 + CC1101 so they can be replayed by wake_alarm.ino.
 *
 * HOW TO USE
 *   This is a SEPARATE sketch from wake_alarm.ino — flash it, capture the
 *   codes, then put the real values into firmware/config.h.
 *
 *   To build it with PlatformIO, temporarily set the env to point at this
 *   file (or copy it into src/ in place of wake_alarm.ino), or use the
 *   Arduino IDE with the CC1101 + rc-switch libraries installed.
 *
 * Hardware: CC1101 → ESP32 (3.3V only)
 *   VCC=3V3  GND=GND  GDO0=GPIO4  CSN=GPIO5  SCK=GPIO18  MOSI=GPIO23  MISO=GPIO19
 *
 * Libraries: ELECHOUSE_CC1101_SRC_DRV (LSatan), rc-switch (sui77)
 */

#include <ELECHOUSE_CC1101_SRC_DRV.h>
#include <RCSwitch.h>

// Pin definitions (match config.h wiring)
#define CC_CSN    5
#define CC_SCK    18
#define CC_MOSI   23
#define CC_MISO   19
#define CC_GDO0   4

RCSwitch mySwitch;

void setup() {
  Serial.begin(115200);

  ELECHOUSE_cc1101.setSpiPin(CC_SCK, CC_MISO, CC_MOSI, CC_CSN);
  if (!ELECHOUSE_cc1101.getCC1101()) {
    Serial.println("CC1101 not found — check wiring (3.3V only!)");
    while (1) delay(100);
  }
  ELECHOUSE_cc1101.Init();
  ELECHOUSE_cc1101.setMHZ(315);   // 315.00 MHz
  ELECHOUSE_cc1101.SetRx();

  mySwitch.enableReceive(CC_GDO0);
  Serial.println("\n=== RF Sniffer ready @315MHz ===");
  Serial.println("Point the Harbor Breeze remote at the CC1101 and press buttons.\n");
}

void loop() {
  if (mySwitch.available()) {
    unsigned int *raw = mySwitch.getReceivedRawdata();
    Serial.println("────────────");
    Serial.print("Decimal         : ");
    Serial.println(mySwitch.getReceivedValue());
    Serial.print("Bit length      : ");
    Serial.println(mySwitch.getReceivedBitlength());
    Serial.print("Protocol        : ");
    Serial.println(mySwitch.getReceivedProtocol());
    Serial.print("Pulse length(us): ");
    Serial.println(mySwitch.getReceivedDelay());
    Serial.print("Raw timing      : ");
    for (int i = 0; i < mySwitch.getReceivedBitlength(); i++) {
      Serial.print(raw[i]); Serial.print(" ");
    }
    Serial.println("\n");
    mySwitch.resetAvailable();
  }
}
