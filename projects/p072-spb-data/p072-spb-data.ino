// p072-spb-data: a complete Sparkplug B edge node. After the births
// it sends DDATA by exception, using aliases, and it obeys two kinds
// of command: a rebirth request to the node, and a setpoint to the
// station.
// 101 Arduino SCADA Projects, Project 72. Board: Uno R4 WiFi.
// Training build. Not a safety function.
// Commands: python tools/mqtt.py rebirth BROKER
//           python tools/mqtt.py dcmd BROKER RTU1 SP_LeadStart 8.5
// Console: "st"; "tags"; "time".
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
