// p087-retain-edge: the edge node of Project 75, which now remembers
// two numbers through a power loss: its Sparkplug bdSeq, so that a
// death certificate can never be matched to the wrong birth, and a
// count of how many times it has started.
// 101 Arduino SCADA Projects, Project 87. Board: Uno R4 WiFi.
// Wiring: as Project 75. Nothing is added.
// Console: "st"; "tags"; "time"; "rtc set"; "link 0", "link 1";
//   "keep" shows the kept record.
// Copy the files of Project 75, and retain.h, from lib/Bench.
#include <EEPROM.h>
#include "config.h"
#include "bench.h"
#include "modbus.h"
#include "mbrtu.h"
#include "poller.h"
#include "net.h"
#include "mqtt.h"
#include "spb.h"
#include "clock.h"
#include "ds3231.h"
#include "edge.h"
#include "spbnode.h"
#include "retain.h"

struct Kept { uint8_t bdSeq; uint32_t starts; };
Kept kept = { 255, 0 };
bool keptFound = false;

// The broker has accepted the connection, so the bdSeq in the death
// certificate it now holds is in use. Keep it. One write for each
// connection that succeeds, none for the attempts that fail.
void onConnected() {
  spbOnConnect();
  if (kept.bdSeq == spbBdSeq) return;
  kept.bdSeq = spbBdSeq;
  retainSave(RETAIN_BASE, RETAIN_VERSION, &kept, sizeof(kept));
}

void writeDone(uint8_t i, RtuResult r, uint8_t exception) {
  Serial.print(tag[i].name);
  if (r == RTU_OK) Serial.println(F(" accepted by the station"));
  else if (r == RTU_EXCEPTION) {
    Serial.print(F(" refused by the station: "));
    mbPrintException(exception);
    Serial.println();
  } else Serial.println(F(" NOT SENT: no answer"));
}

void rtcShow() {
  uint32_t s;
  float f;
  if (!rtcRead(s)) { Serial.println(F("RTC: NOT ANSWERING")); return; }
  char buf[21];
  clockFormat((uint64_t)s * 1000, buf);
  Serial.print(F("RTC "));
  Serial.print(buf);
  Serial.print(rtcTrusted() ? F("  trusted") : F("  NOT TRUSTED: it has lost power"));
  Serial.print(F("  differs by "));
  Serial.print((long)s - (long)(clockNow() / 1000));
  Serial.print(F(" s"));
  if (rtcTemperatureF(f)) { Serial.print(F("  ")); Serial.print(f, 1); Serial.print(F(" F")); }
  Serial.println();
}

// After every answer from the time server.
void onSync() {
  Serial.print(F("NTP: clock corrected by "));
  Serial.print(ntpLastStepMs);
  Serial.println(F(" ms"));
  if (ntpGood == 1) spbRebirth = true;   // births again, with the real time
  if (rtcFromClock()) Serial.println(F("RTC: set from NTP"));
  else                Serial.println(F("RTC: NOT ANSWERING"));
}

bool appCommand(char *c) {
  if (strcmp(c, "st") == 0)   { spbPrint(); return true; }
  if (strcmp(c, "tags") == 0) { edgePrint(); return true; }
  if (strcmp(c, "keep") == 0) {
    Serial.print(keptFound ? F("record found") : F("no record: first start"));
    Serial.print(F("  starts "));        Serial.print(kept.starts);
    Serial.print(F("  kept bdSeq "));    Serial.print(kept.bdSeq);
    Serial.print(F("  serial "));        Serial.print(retainSerial);
    Serial.print(F("  bytes written ")); Serial.println(retainWrites);
    return true;
  }
  if (strncmp(c, "link ", 5) == 0) { spbHold = !atoi(c + 5); return true; }
  if (strcmp(c, "rtc set") == 0) {
    Serial.println(rtcFromClock() ? F("RTC: set") : F("RTC: NOT ANSWERING"));
    return true;
  }
  if (strcmp(c, "time") == 0) { clockPrint(); ntpPrint(); rtcShow(); return true; }
  return false;
}

void setup() {
  edgeBegin();
  edgeWriteDone = writeDone;
  benchAppCommand = appCommand;
  benchBegin();
  Wire.begin();
  if (rtcToClock()) Serial.println(F("clock set from the RTC"));
  else              Serial.println(F("RTC not trusted: waiting for NTP"));
  netBegin();
  ntpBegin();
  ntpOnSync = onSync;
  spbNodeBegin();
  // Carry on from the last bdSeq used, not from the beginning.
  keptFound = retainLoad(RETAIN_BASE, RETAIN_VERSION, &kept, sizeof(kept));
  spbBdSeq = kept.bdSeq;               // the next connection uses this + 1
  kept.starts++;
  retainSave(RETAIN_BASE, RETAIN_VERSION, &kept, sizeof(kept));
  mqtt.onConnect = onConnected;
}

void loop() {
  edgeStep();
  ntpLoop();
  spbLoop();
  pollConsole();
}
