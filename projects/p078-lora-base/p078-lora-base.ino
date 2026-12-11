// p078-lora-base: the receiving end of the radio link. It prints each
// packet with its signal strength, counts the ones that never came,
// and marks the level old when the tank has been silent too long.
// 101 Arduino SCADA Projects, Project 78. Board: Uno R4 WiFi.
// Wiring: radio module as config.h. Antenna connected.
// Console: "st".
// Copy bench.h and sx1276.h from lib/Bench.
#include "config.h"
#include "bench.h"
#include "sx1276.h"

bool     radioOk = false, fresh = false, haveSeq = false;
uint16_t level = 0;
uint8_t  lastSeq = 0;
uint32_t got = 0, lost = 0, damaged = 0, strangers = 0, lastMs = 0;
int      rssi = 0;
float    snr = 0;

void radio() {
  uint8_t p[16];
  int n = loraReceive(p, sizeof(p));
  if (n == 0) return;
  if (n < 0) { damaged++; return; }
  // Other people use this band. Take only what is addressed like ours.
  if (n != 8 || p[0] != 'P' || p[1] != 'F') { strangers++; return; }
  rssi = loraRssi();
  snr  = loraSnr();
  if (haveSeq) lost += (uint8_t)(p[3] - lastSeq - 1);
  lastSeq = p[3];
  haveSeq = true;
  level   = ((uint16_t)p[4] << 8) | p[5];
  fresh   = true;
  lastMs  = millis();
  got++;
  Serial.print(F("node 0x"));    Serial.print(p[2], HEX);
  Serial.print(F("  seq "));     Serial.print(p[3]);
  Serial.print(F("  LT_200 "));  Serial.print(level / 100.0, 2);
  Serial.print(F(" ft  RSSI ")); Serial.print(rssi);
  Serial.print(F(" dBm  SNR ")); Serial.println(snr, 1);
}

void watch() {                         // 1000 ms task
  if (fresh && millis() - lastMs > 16000) {    // three packets missed
    fresh = false;
    haveSeq = false;
    Serial.println(F("TANK SILENT: LT_200 is stale"));
  }
}

Task tasks[] = { { 1000, 0, watch } };

bool appCommand(char *c) {
  if (strcmp(c, "st") == 0) {
    if (!radioOk) { Serial.println(F("RADIO NOT ANSWERING")); return true; }
    Serial.print(F("LT_200 "));       Serial.print(level / 100.0, 2);
    Serial.print(fresh ? F(" ft  fresh") : F(" ft  STALE"));
    Serial.print(F("  got "));        Serial.print(got);
    Serial.print(F("  lost "));       Serial.print(lost);
    Serial.print(F("  damaged "));    Serial.print(damaged);
    Serial.print(F("  strangers "));  Serial.println(strangers);
    return true;
  }
  return false;
}

void setup() {
  benchAppCommand = appCommand;
  benchBegin();
  radioOk = loraBegin(LORA_CS, LORA_RST, LORA_HZ, LORA_DBM);
  Serial.println(radioOk ? F("radio ready, listening") : F("RADIO NOT ANSWERING"));
  if (radioOk) loraListen();
}

void loop() {
  runTasks(tasks, 1);
  if (radioOk) radio();
  pollConsole();
}
