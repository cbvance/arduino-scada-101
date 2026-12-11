// p074-ntp: the edge node of Project 73, with the right time. It
// asks an NTP server at start and every hour, and corrects its clock.
// Every Sparkplug timestamp is now the real time, in UTC.
// 101 Arduino SCADA Projects, Project 74. Board: Uno R4 WiFi.
// Set NTP_SERVER in config.h. On a plant network this is a server on
// site, never the internet.
// Console: "st"; "tags"; "time" shows the clock and the NTP score;
//   "link 0", "link 1".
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

// After every answer from the time server.
void onSync() {
  Serial.print(F("NTP: clock corrected by "));
  Serial.print(ntpLastStepMs);
  Serial.println(F(" ms"));
  if (ntpGood == 1) spbRebirth = true;   // births again, with the real time
}

bool appCommand(char *c) {
  if (strcmp(c, "st") == 0)   { spbPrint(); return true; }
  if (strcmp(c, "tags") == 0) { edgePrint(); return true; }
  if (strncmp(c, "link ", 5) == 0) { spbHold = !atoi(c + 5); return true; }
  if (strcmp(c, "time") == 0) { clockPrint(); ntpPrint(); return true; }
  return false;
}

void setup() {
  edgeBegin();
  edgeWriteDone = writeDone;
  benchAppCommand = appCommand;
  benchBegin();
  netBegin();
  ntpBegin();
  ntpOnSync = onSync;
  spbNodeBegin();
}

void loop() {
  edgeStep();
  ntpLoop();
  spbLoop();
  pollConsole();
}
