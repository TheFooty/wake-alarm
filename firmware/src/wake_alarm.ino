/*
 * WakeAlarm — NFC-Locked Light-Wake Alarm (ESP32)
 *
 * Syncs time over Wi-Fi (NTP), and once the scheduled alarm time passes
 * it enters "ALARM ACTIVE": it refuses to clear until the CORRECT NFC
 * card is scanned on the RC522. On a valid scan it turns the ceiling-fan
 * light on via the CC1101 (315 MHz) and marks the alarm dismissed.
 *
 * The iOS app (ios/) mirrors/controls the same state over HTTP so the
 * phone can also display "scan the card" — but only this ESP32 accepts
 * the NFC unlock, so the phone alone can't silence it.
 *
 * Wiring: see config.h + README. 3.3V logic only on CC1101 & RC522.
 *
 * Libraries:
 *   - ELECHOUSE_CC1101_SRC_DRV + rc-switch
 *   - MFRC522 (miguelbalboa/rfid)
 *   - NTPClient, WiFi, WebServer
 */

#include <WiFi.h>
#include <WebServer.h>
#include <NTPClient.h>
#include <WiFiUdp.h>
#include <SPI.h>
#include <MFRC522.h>
#include <ELECHOUSE_CC1101_SRC_DRV.h>
#include <RCSwitch.h>
#include "config.h"

// ── State machine ──
enum AlarmState { ARMED, RINGING, SCAN_WAIT, DISMISSED };
AlarmState state = ARMED;

// ── Time ──
WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP, "pool.ntp.org", NTP_OFFSET_SEC, NTP_INTERVAL_MS);

// ── Web server (optional phone status) ──
WebServer server(HTTP_PORT);

// ── NFC ──
MFRC522 rfid(RC522_SS, RC522_RST);

// ── RF (fan light) ──
RCSwitch rfSwitch;

// ── Allowed NFC UID (from config.h) ──
const byte allowedUid[NFC_UID_LEN] = NFC_ALLOWED_UID;

unsigned long ringStarted = 0;
bool lightSent = false;

// ---------------------------------------------------------------------

void sendLightOn() {
  ELECHOUSE_cc1101.SetTx();
  delay(50);
  for (int i = 0; i < RF_REPEATS; i++) {
    rfSwitch.send(RF_LIGHT_ON_CODE, RF_LIGHT_BITLEN);
    delayMicroseconds(300);
  }
  rfSwitch.disableTransmit();
  ELECHOUSE_cc1101.SetRx();   // back to idle/rx
  Serial.println("[RF] Light ON command sent");
}

bool checkNfc() {
  if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial()) {
    return false;
  }
  bool ok = (rfid.uid.size == NFC_UID_LEN);
  if (ok) {
    for (byte i = 0; i < NFC_UID_LEN; i++) {
      if (rfid.uid.uidByte[i] != allowedUid[i]) { ok = false; break; }
    }
  }
  // Always halt the card so it can be re-scanned next wake.
  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();
  return ok;
}

void handleStatus() {
  const char *stateStr =
    state == ARMED ? "armed"
    : state == RINGING ? "ringing"
    : state == SCAN_WAIT ? "scan_wait"
    : "dismissed";
  char buf[160];
  snprintf(buf, sizeof buf,
    "{\"state\":\"%s\",\"now\":\"%s\",\"alarm\":\"%02d:%02d\"}",
    stateStr, timeClient.getFormattedTime().c_str(), ALARM_HOUR, ALARM_MIN);
  server.send(200, "application/json", buf);
}

void handleSet() {
  // Optional: allow a one-shot "test now" from the phone.
  server.send(200, "text/plain", "ok");
}

// ---------------------------------------------------------------------

void setup() {
  Serial.begin(115200);

  // WiFi + NTP
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.print("Connecting WiFi");
  int tries = 0;
  while (WiFi.status() != WL_CONNECTED && tries++ < 40) { delay(500); Serial.print("."); }
  Serial.println();
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("IP: "); Serial.println(WiFi.localIP());
    timeClient.begin();
    timeClient.update();
  } else {
    Serial.println("WiFi failed — alarm will not sync; using fixed logic.");
  }

  // SPI + RC522
  SPI.begin(CC_SCK, CC_MISO, CC_MOSI, -1);
  rfid.PCD_Init();
  rfid.PCD_SetAntennaGain(MFRC522::RxGain_avg);
  Serial.println("[NFC] RC522 ready");

  // CC1101 (315 MHz) + rc-switch TX
  ELECHOUSE_cc1101.setSpiPin(CC_SCK, CC_MISO, CC_MOSI, CC_CSN);
  if (ELECHOUSE_cc1101.getCC1101()) {
    ELECHOUSE_cc1101.Init();
    ELECHOUSE_cc1101.setMHZ(315);
    ELECHOUSE_cc1101.SetRx();
    rfSwitch.enableTransmit(CC_GDO0);
    rfSwitch.setPulseLength(RF_PULSE_US);
    rfSwitch.setProtocol(RF_PROTOCOL);
    Serial.println("[RF] CC1101 ready @315MHz");
  } else {
    Serial.println("[RF] CC1101 NOT found");
  }

  // Web
  server.on("/api/status", handleStatus);
  server.on("/api/test", handleSet);
  server.begin();

  Serial.println("[WakeAlarm] ready");
}

// ---------------------------------------------------------------------

void loop() {
  server.handleClient();
  if (WiFi.status() == WL_CONNECTED) timeClient.update();

  // Current local hour/min from NTP.
  int hh = timeClient.getHours();
  int mm = timeClient.getMinutes();

  // Transition: armed → ringing once alarm time is reached.
  if (state == ARMED && (hh > ALARM_HOUR || (hh == ALARM_HOUR && mm >= ALARM_MIN))) {
    state = RINGING;
    ringStarted = millis();
    Serial.printf("[Alarm] FIRED at %02d:%02d\n", hh, mm);
    // (DFPlayer alarm audio could start here — see README)
  }

  // Ringing → scan_wait (keep it demanding; allow a few seconds of audio first).
  if (state == RINGING && millis() - ringStarted > 3000) {
    state = SCAN_WAIT;
    Serial.println("[Alarm] waiting for NFC card…");
  }

  // In scan_wait, only the correct card clears it AND turns on the light.
  if (state == SCAN_WAIT) {
    if (checkNfc()) {
      state = DISMISSED;
      sendLightOn();
      Serial.println("[Alarm] VALID card — light on, alarm dismissed.");
    }
  }

  // Auto-rearm at the next morning? Simple: rearm at 00:01 if dismissed from a prior day.
  if (state == DISMISSED && hh == 0 && mm == 1) {
    state = ARMED;
    Serial.println("[Alarm] re-armed for next day");
  }

  delay(20);
}
