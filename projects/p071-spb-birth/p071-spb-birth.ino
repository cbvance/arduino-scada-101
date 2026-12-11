// p071-spb-birth: GW-1 joins a Sparkplug B system. It leaves a death
// certificate with the broker, announces itself and each device it
// can reach with a birth certificate, and then says nothing more.
// 101 Arduino SCADA Projects, Project 71. Board: Uno R4 WiFi.
// Topics: spBv1.0/PecanFlat/NBIRTH/GW1, .../NDEATH/GW1,
//   .../DBIRTH/GW1/RTU1, .../DBIRTH/GW1/VFD101, .../DDEATH/GW1/<device>
// Watch with: python tools/mqtt.py spb BROKER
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
