// p077-can-tank: a remote node on a CAN bus. It reports the level of
// tank T-200 twice a second and a heartbeat once a second. Nobody
// asks it to. On CAN a node speaks when it has something to say.
// 101 Arduino SCADA Projects, Project 77. Board: Nano (or Uno R3).
// Wiring: MCP2515 module as config.h, VCC 5 V, GND. CANH to CANH and
//   CANL to CANL of the other module. A potentiometer on A0 stands in
//   for the level transmitter LT_200.
// Frames: 0x120  LT_200: level ft x 100 (2 bytes), quality, counter
//         0x720  heartbeat of this node: state (5 = running)
// Console: "st"; "loop 1" loopback self-test (no bus needed), "loop 0".
// Copy bench.h and mcp2515.h from lib/Bench.
#include "config.h"
#include "bench.h"
#include "mcp2515.h"

bool     chipOk = false, loopback = false;
uint8_t  counter = 0;
uint16_t sent = 0, notSent = 0, heardBack = 0;

void sendLevel() {                     // 500 ms task
  if (!chipOk) return;
  // 0 to 1023 counts stand for 0 to 20.00 ft.
  uint16_t level = (uint32_t)analogRead(A0) * 2000 / 1023;
  CanFrame f = { 0x120, 4, { (uint8_t)(level >> 8), (uint8_t)level, 192, counter++ } };
  if (mcpSend(f)) sent++;
  else { notSent++; mcpAbort(); }      // the last frame never left
}

void sendHeartbeat() {                 // 1000 ms task
  if (!chipOk) return;
  CanFrame f = { 0x720, 1, { 5 } };
  if (!mcpSend(f)) notSent++;
}

Task tasks[] = {
  { 500,  0, sendLevel     },
  { 1000, 0, sendHeartbeat },
};

bool appCommand(char *c) {
  if (strcmp(c, "st") == 0) {
    if (!chipOk) { Serial.println(F("MCP2515 NOT ANSWERING")); return true; }
    Serial.print(loopback ? F("LOOPBACK  ") : F("on the bus  "));
    Serial.print(F("sent "));          Serial.print(sent);
    Serial.print(F("  not sent "));    Serial.print(notSent);
    Serial.print(F("  heard back "));  Serial.println(heardBack);
    mcpPrintHealth();
    return true;
  }
  if (strncmp(c, "loop ", 5) == 0) {
    loopback = atoi(c + 5);
    chipOk = mcpBegin(CAN_CS, CAN_CRYSTAL, loopback);
    sent = notSent = heardBack = 0;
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
  runTasks(tasks, 2);
  CanFrame f;
  if (chipOk && mcpReceive(f)) heardBack++;    // in loopback: its own frames
  pollConsole();
  endScan();
}
