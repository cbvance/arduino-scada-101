// p073-store-forward: the edge node of Project 72, with a memory. When
// the broker cannot be reached it keeps each change, with the time it
// happened, and sends them marked as history when the broker returns.
// 101 Arduino SCADA Projects, Project 73. Board: Uno R4 WiFi.
// The store holds 240 changes. When it is full the oldest is lost,
// and counted.
// Console: "st" shows stored, forwarded, and lost; "tags"; "time";
//   "link 0" drop the broker and stay away, "link 1" go back.
// Copy bench.h, modbus.h, mbrtu.h, poller.h, net.h, secrets.h,
// mqtt.h, spb.h, clock.h, edge.h, and spbnode.h from lib/Bench.
#include "config.h"
#include "bench.h"
#include "modbus.h"
#include "mbrtu.h"
#include "poller.h"
#include "net.h"
#include "mqtt.h"
#include "spb.h"
#include "clock.h"
#include "edge.h"
#include "spbnode.h"

void writeDone(uint8_t i, RtuResult r, uint8_t exception) {
  Serial.print(tag[i].name);
  if (r == RTU_OK) Serial.println(F(" accepted by the station"));
  else if (r == RTU_EXCEPTION) {
    Serial.print(F(" refused by the station: "));
    mbPrintException(exception);
    Serial.println();
  } else Serial.println(F(" NOT SENT: no answer"));
}

bool appCommand(char *c) {
  if (strcmp(c, "st") == 0)   { spbPrint(); return true; }
  if (strcmp(c, "tags") == 0) { edgePrint(); return true; }
  if (strncmp(c, "link ", 5) == 0) { spbHold = !atoi(c + 5); return true; }
  if (strcmp(c, "time") == 0) { clockPrint(); return true; }
  return false;
}

void setup() {
  edgeBegin();
  edgeWriteDone = writeDone;
  benchAppCommand = appCommand;
  benchBegin();
  netBegin();
  spbNodeBegin();
}

void loop() {
  edgeStep();
  spbLoop();
  pollConsole();
}
