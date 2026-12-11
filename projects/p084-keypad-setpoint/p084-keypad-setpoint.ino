// p084-keypad-setpoint: a keypad beside the LCD. The operator picks
// a setpoint, types a new value, reads it back, and confirms it. The
// panel checks the value, sends it, and shows what the station said.
// 101 Arduino SCADA Projects, Project 84. Board: Uno R4 WiFi.
// Wiring: Project 81, plus a 4 x 4 keypad on D3 to D9 and A0.
// Keys:  A setpoints, then A for the next one    C back or cancel
//        0-9 and * (the point) type a value      B back one
//        # ENTER, and # again to confirm
// Console: "st"; "tags"; "key <k>" presses a key from the PC.
// Copy bench.h, modbus.h, mbrtu.h, poller.h, edge.h, lcd2004.h,
// keypad.h, entry.h, and screens.h from lib/Bench.
#include "config.h"
#include "bench.h"
#include "modbus.h"
#include "mbrtu.h"
#include "poller.h"
#include "edge.h"
#include "lcd2004.h"
#include "keypad.h"
#include "entry.h"
#include "screens.h"

bool appCommand(char *c) {
  if (strcmp(c, "st") == 0) {
    lcdPrintStatus();
    Serial.print(F("keys "));              Serial.print(kpPresses);
    Serial.print(F("  two at once "));     Serial.println(kpDouble);
    return true;
  }
  if (strcmp(c, "tags") == 0) { edgePrint(); return true; }
  if (strncmp(c, "key ", 4) == 0 && c[4]) { panelKey(c[4] == 'a' ? 'A' : c[4]); return true; }
  return false;
}

void setup() {
  edgeBegin();
  edgeWriteDone = panelWriteDone;
  benchAppCommand = appCommand;
  benchBegin();
  keypadBegin();
  lcdBegin();
  lcdClearWant();
}

void loop() {
  edgeStep();
  edgeFresh = false;
  char key = keypadPoll();
  if (key) panelKey(key);
  panelDraw();
  lcdStep();
  pollConsole();
}
