// p077-can-base: the listening end of the CAN bus. It takes the level
// of tank T-200 from frame 0x120, and decides from the heartbeat
// frame 0x720 whether the tank node is still there.
// 101 Arduino SCADA Projects, Project 77. Board: Uno R4 WiFi.
// Wiring: MCP2515 module as config.h, VCC 5 V, GND. CANH to CANH and
//   CANL to CANL. A 120 ohm terminator at each end of the pair: most
//   modules have one behind a jumper.
// Console: "st"; "show 1" print every frame, "show 0";
//   "loop 1" loopback self-test, "loop 0".
// Copy bench.h and mcp2515.h from lib/Bench.
#include "config.h"
#include "bench.h"
#include "mcp2515.h"

bool     chipOk = false, show = true, tankAlive = false;
uint16_t level = 0;                    // ft x 100
uint8_t  quality = 0, lastCounter = 0;
bool     haveCounter = false;
uint32_t frames = 0, missed = 0, lastBeatMs = 0;

void take(const CanFrame &f) {
  frames++;
  if (show) {
    Serial.print(F("id 0x"));  Serial.print(f.id, HEX);
    Serial.print(F("  len ")); Serial.print(f.len);
    Serial.print(F("  data"));
    for (uint8_t i = 0; i < f.len; i++) { Serial.print(' '); Serial.print(f.data[i], HEX); }
    Serial.println();
  }
  if (f.id == 0x120 && f.len == 4) {
    level   = ((uint16_t)f.data[0] << 8) | f.data[1];
    quality = f.data[2];
    // The counter shows frames that never arrived.
    if (haveCounter) missed += (uint8_t)(f.data[3] - lastCounter - 1);
    lastCounter = f.data[3];
    haveCounter = true;
  } else if (f.id == 0x720) {
    if (!tankAlive) Serial.println(F("TANK NODE ALIVE"));
    tankAlive  = true;
    lastBeatMs = millis();
  }
}

void watch() {                         // 500 ms task
  if (tankAlive && millis() - lastBeatMs > 3000) {
    tankAlive   = false;
    quality     = 0;                   // the level is now old: say so
    haveCounter = false;
    Serial.println(F("TANK NODE LOST"));
  }
}

Task tasks[] = { { 500, 0, watch } };

bool appCommand(char *c) {
  if (strcmp(c, "st") == 0) {
    if (!chipOk) { Serial.println(F("MCP2515 NOT ANSWERING")); return true; }
    Serial.print(F("LT_200 "));       Serial.print(level / 100.0, 2);
    Serial.print(F(" ft  q"));        Serial.print(quality);
    Serial.print(tankAlive ? F("  node alive") : F("  NODE LOST"));
    Serial.print(F("  frames "));     Serial.print(frames);
    Serial.print(F("  missed "));     Serial.println(missed);
    mcpPrintHealth();
    return true;
  }
  if (strncmp(c, "show ", 5) == 0) { show = atoi(c + 5); return true; }
  if (strncmp(c, "loop ", 5) == 0) {
    chipOk = mcpBegin(CAN_CS, CAN_CRYSTAL, atoi(c + 5));
    if (chipOk && atoi(c + 5)) {       // send itself one frame
      CanFrame f = { 0x7FF, 2, { 0xCA, 0xFE } };
      mcpSend(f);
    }
    return true;
  }
  return false;
}

void setup() {
  benchAppCommand = appCommand;
  benchBegin();
  chipOk = mcpBegin(CAN_CS, CAN_CRYSTAL, false);
  Serial.println(chipOk ? F("MCP2515 ready, 125 kbit/s") : F("MCP2515 NOT ANSWERING"));
}

void loop() {
  runTasks(tasks, 1);
  CanFrame f;
  if (chipOk && mcpReceive(f)) take(f);
  pollConsole();
}
