// p075-rtc: the edge node of Project 74, with a clock that keeps
// running when the power is off. A DS3231 on the I2C pins gives the
// time at power-up, before the network is there, and NTP corrects
// both clocks when it can.
// 101 Arduino SCADA Projects, Project 75. Board: Uno R4 WiFi.
// Wiring: DS3231 module VCC -> 5 V, GND -> GND, SDA -> A4, SCL -> A5.
// Console: "st"; "tags"; "time" shows both clocks; "rtc set" writes
//   the present time into the chip by hand; "link 0", "link 1".
// Copy bench.h, modbus.h, mbrtu.h, poller.h, net.h, secrets.h,
// mqtt.h, spb.h, clock.h, ds3231.h, edge.h, and spbnode.h from lib/Bench.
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
}

void loop() {
  edgeStep();
  ntpLoop();
  spbLoop();
  pollConsole();
}
