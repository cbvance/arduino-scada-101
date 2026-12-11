// p078-lora-tank: the level of tank T-200, sent by radio every five
// seconds. Eight bytes, a tenth of a second on the air, and then the
// radio is quiet. No cable and no network.
// 101 Arduino SCADA Projects, Project 78. Board: Nano (or Uno R3).
// Wiring: radio module as config.h, powered as its maker says. A
//   potentiometer on A0 stands in for the level transmitter LT_200.
// Packet: 'P' 'F' node sequence level-high level-low quality spare
// Console: "st".
// Copy bench.h and sx1276.h from lib/Bench.
#include "config.h"
#include "bench.h"
#include "sx1276.h"

bool     radioOk = false, onAir = false;
uint8_t  sequence = 0;
uint16_t sent = 0;
uint32_t airStart = 0, lastAirMs = 0;

void sendLevel() {
  if (!radioOk || onAir) return;
  uint16_t level = (uint32_t)analogRead(A0) * 2000 / 1023;   // ft x 100
  uint8_t  p[8] = { 'P', 'F', NODE_ID, sequence++, (uint8_t)(level >> 8), (uint8_t)level, 192, 0 };
  loraSend(p, sizeof(p));
  airStart = millis();
  onAir = true;
}

Task tasks[] = { { SEND_EVERY_MS, 0, sendLevel } };

bool appCommand(char *c) {
  if (strcmp(c, "st") == 0) {
    if (!radioOk) { Serial.println(F("RADIO NOT ANSWERING")); return true; }
    Serial.print(F("sent "));               Serial.print(sent);
    Serial.print(F("  last time on air ms ")); Serial.println(lastAirMs);
    return true;
  }
  return false;
}

void setup() {
  benchAppCommand = appCommand;
  benchBegin();
  radioOk = loraBegin(LORA_CS, LORA_RST, LORA_HZ, LORA_DBM);
  Serial.println(radioOk ? F("radio ready") : F("RADIO NOT ANSWERING"));
}

void loop() {
  runTasks(tasks, 1);
  if (onAir && loraSent()) {           // the packet has gone
    onAir = false;
    lastAirMs = millis() - airStart;
    sent++;
    loraWrite(0x01, LORA_SLEEP);       // nothing to hear: save the power
  }
  if (onAir && millis() - airStart > 2000) onAir = false;    // never finished
  pollConsole();
  endScan();
}
