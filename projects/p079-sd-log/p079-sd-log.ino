// p079-sd-log: GW-1 keeps its own record. Once a minute, and at once
// when a pump or an alarm changes, it writes a line to a file on an
// SD card, stamped from the DS3231. It needs no network to do it.
// 101 Arduino SCADA Projects, Project 79. Board: Uno R4 WiFi.
// Uses the Arduino SD library, which is installed with the IDE or
// from its Library Manager.
// Wiring: SD module as config.h, VCC 5 V. DS3231 as Project 75.
// Files: one a day, named for the UTC date: 20261210.CSV
// Console: "st"; "ls"; "tail" the end of today's file;
//   "eject" close the file so the card can be pulled, "mount".
// Copy bench.h, modbus.h, mbrtu.h, poller.h, net.h, secrets.h,
// clock.h, ds3231.h, and edge.h from lib/Bench.
#include <SD.h>
#include "config.h"
#include "bench.h"
#include "modbus.h"
#include "mbrtu.h"
#include "poller.h"
#include "net.h"
#include "clock.h"
#include "ds3231.h"
#include "edge.h"

bool     cardOk = false, ejected = false;
uint32_t lines = 0, failures = 0, lastLogMs = 0, lastTryMs = 0;
uint16_t lastAlarms = 0xFFFF, lastP101 = 0xFFFF, lastP102 = 0xFFFF;
char     fileName[13] = "NOCLOCK.CSV";

void nameForToday() {
  if (!clockValid) { strcpy(fileName, "NOCLOCK.CSV"); return; }
  DateTime t = toDateTime((uint32_t)(clockNow() / 1000));
  snprintf(fileName, sizeof(fileName), "%04u%02u%02u.CSV", t.year, t.month, t.day);
}

// One line. The file is opened, written, and closed each time, so
// that a power cut costs at most the line being written.
void logLine(const char *why) {
  char when[21], num[16];
  nameForToday();
  bool fresh = !SD.exists(fileName);
  File f = SD.open(fileName, FILE_WRITE);          // adds to the end
  if (!f) {
    failures++;
    cardOk = false;                                // try the card again
    Serial.println(F("SD: WRITE FAILED"));
    return;
  }
  if (fresh) f.println(F("time_utc,LT_100_ft,LT_100_q,FT_100_gpm,P101,P102,alarms,total_gal,stale,why"));
  clockFormat(clockNow(), when);
  f.print(when);
  const uint8_t cols[] = { T_LT, T_LTQ, T_FT, T_P101, T_P102, T_ALARMS, T_TOTAL };
  for (uint8_t i = 0; i < sizeof(cols); i++) {
    tagText(tag[cols[i]], num, sizeof(num));
    f.print(',');
    f.print(num);
  }
  f.print(deviceStale(dev[STATION]) ? F(",1,") : F(",0,"));
  f.println(why);
  f.close();                                       // forces it onto the card
  lines++;
}

void logger() {
  uint32_t now = millis();
  if (ejected) return;
  if (!cardOk) {                                   // no card: look every 10 s
    if (lastTryMs && now - lastTryMs < 10000) return;
    lastTryMs = now;
    cardOk = SD.begin(SD_CS);
    Serial.println(cardOk ? F("SD: card ready") : F("SD: NO CARD"));
    if (!cardOk) return;
    logLine("START");
    lastLogMs = now;
  }
  if (!edgeFresh) return;
  edgeFresh = false;
  bool event = stn[5] != lastAlarms || stn[10] != lastP101 || stn[12] != lastP102;
  bool first = lastAlarms == 0xFFFF;
  lastAlarms = stn[5];
  lastP101   = stn[10];
  lastP102   = stn[12];
  if (deviceStale(dev[STATION])) event = false;
  if (event && !first) {
    logLine("EVENT");
  } else if (now - lastLogMs >= LOG_EVERY_S * 1000UL) {
    lastLogMs = now;
    logLine("TIMED");
  }
}

bool appCommand(char *c) {
  if (strcmp(c, "st") == 0) {
    Serial.print(ejected ? F("EJECTED") : cardOk ? F("card ready") : F("NO CARD"));
    Serial.print(F("  file "));      Serial.print(fileName);
    Serial.print(F("  lines "));     Serial.print(lines);
    Serial.print(F("  failures "));  Serial.println(failures);
    clockPrint();
    return true;
  }
  if (strcmp(c, "eject") == 0) { ejected = true; Serial.println(F("safe to remove")); return true; }
  if (strcmp(c, "mount") == 0) { ejected = false; cardOk = false; lastTryMs = 0; return true; }
  if (strcmp(c, "ls") == 0 && cardOk) {
    File root = SD.open("/");
    for (File e = root.openNextFile(); e; e = root.openNextFile()) {
      Serial.print(e.name());
      Serial.print(F("  "));
      Serial.println(e.size());
      e.close();
    }
    root.close();
    return true;
  }
  if (strcmp(c, "tail") == 0 && cardOk) {
    File f = SD.open(fileName);
    if (!f) { Serial.println(F("no file yet")); return true; }
    if (f.size() > 400) f.seek(f.size() - 400);
    while (f.available()) Serial.write(f.read());
    f.close();
    return true;
  }
  return false;
}

void setup() {
  edgeBegin();
  benchAppCommand = appCommand;
  benchBegin();
  Wire.begin();
  if (rtcToClock()) Serial.println(F("clock set from the RTC"));
  else              Serial.println(F("RTC not trusted: lines go to NOCLOCK.CSV"));
}

void loop() {
  edgeStep();
  logger();
  pollConsole();
}
