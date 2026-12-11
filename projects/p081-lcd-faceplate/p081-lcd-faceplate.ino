// p081-lcd-faceplate: a 20 x 4 LCD on GW-1 shows Pecan Flat: the
// level, the flow, the pumps, the selector, and whether any of it
// can be believed.
// 101 Arduino SCADA Projects, Project 81. Board: Uno R4 WiFi.
// Wiring: RS-485 as Project 55. LCD backpack on A4 (SDA), A5 (SCL).
//   The station runs p057-rtu-server.
// Console: "st"; "tags"; "scan" lists the I2C addresses that answer.
// Copy bench.h, modbus.h, mbrtu.h, poller.h, edge.h, lcd2004.h, and
// screens.h from lib/Bench.
#include "config.h"
#include "bench.h"
#include "modbus.h"
#include "mbrtu.h"
#include "poller.h"
#include "edge.h"
#include "lcd2004.h"
#include "screens.h"

bool appCommand(char *c) {
  if (strcmp(c, "st") == 0)   { lcdPrintStatus(); return true; }
  if (strcmp(c, "tags") == 0) { edgePrint(); return true; }
  if (strcmp(c, "scan") == 0) {
    for (uint8_t a = 8; a < 120; a++) {
      Wire.beginTransmission(a);
      if (Wire.endTransmission() == 0) { Serial.print(F("0x")); Serial.println(a, HEX); }
    }
    return true;
  }
  return false;
}

void setup() {
  edgeBegin();
  benchAppCommand = appCommand;
  benchBegin();
  lcdBegin();
  lcdClearWant();
}

void loop() {
  edgeStep();
  edgeFresh = false;
  panelDraw();               // decide what the screen should say
  lcdStep();                 // send a little of the difference
  pollConsole();
}
