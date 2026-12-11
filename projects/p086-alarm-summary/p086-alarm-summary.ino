// p086-alarm-summary: the panel gains an alarm page. Every alarm of
// Pecan Flat is one line with a priority, a time, and a state, and
// it stays on the list until it has both gone away and been seen.
// 101 Arduino SCADA Projects, Project 86. Board: Uno R4 WiFi.
// Wiring: Project 84, plus an LED and a 1 k resistor in series from
//   A1 to 0 V: the horn.
// Keys:  D alarms    A next alarm    # acknowledge the one on line 1
//        C back      (and the keys of Project 84)
// Console: "st"; "alarms"; "ack"; "tags"; "time"; "key <k>".
// Copy bench.h, modbus.h, mbrtu.h, poller.h, net.h, secrets.h,
// clock.h, edge.h, lcd2004.h, keypad.h, entry.h, alarms.h, and
// screens.h from lib/Bench.
#include "config.h"
#include "bench.h"
#include "modbus.h"
#include "mbrtu.h"
#include "poller.h"
#include "net.h"
#include "clock.h"
#include "edge.h"
#include "lcd2004.h"
#include "keypad.h"
#include "entry.h"
#include "alarms.h"
#include "screens.h"

bool hornSilenced = false;

// The horn sounds for an alarm nobody has seen, until a key says
// "heard". It starts again for the next new alarm.
void onAlarm(uint8_t i, AlWhat what) {
  if (what == AW_ACTIVE) hornSilenced = false;
  Serial.print(what == AW_ACTIVE ? F("ALARM   ") : what == AW_CLEARED ? F("CLEARED ") : F("ACK     "));
  Serial.print(alarm[i].tag);
  Serial.print(' ');
  Serial.println(alarm[i].text);
}
void horn() {
  bool unseen = false;
  for (uint8_t i = 0; i < ALARM_N; i++) unseen = unseen || alarm[i].state == AL_UNACK;
  digitalWrite(HORN_PIN, unseen && !hornSilenced ? HIGH : LOW);
}

bool appCommand(char *c) {
  if (strcmp(c, "st") == 0) {
    lcdPrintStatus();
    Serial.print(F("keys "));         Serial.print(kpPresses);
    Serial.print(F("  changes "));    Serial.println(alarmChanges);
    return true;
  }
  if (strcmp(c, "alarms") == 0) { alarmsPrint(); return true; }
  if (strcmp(c, "ack") == 0)    { Serial.println(alarmAckAll()); return true; }
  if (strcmp(c, "tags") == 0)   { edgePrint(); return true; }
  if (strcmp(c, "time") == 0)   { clockPrint(); return true; }
  if (strncmp(c, "key ", 4) == 0 && c[4]) { panelKey(c[4] >= 'a' ? c[4] - 32 : c[4]); return true; }
  return false;
}

void setup() {
  pinMode(HORN_PIN, OUTPUT);
  edgeBegin();
  edgeWriteDone = panelWriteDone;
  alarmEvent = onAlarm;
  benchAppCommand = appCommand;
  benchBegin();
  keypadBegin();
  lcdBegin();
  lcdClearWant();
  netBegin();
  ntpBegin();
}

void loop() {
  edgeStep();
  if (edgeFresh) {                     // after each pass, and only then
    edgeFresh = false;
    alarmsEval();
  }
  char key = keypadPoll();
  if (key) {
    hornSilenced = true;               // any key: "I have heard it"
    panelKey(key);
  }
  horn();
  panelDraw();
  lcdStep();
  ntpLoop();
  pollConsole();
}
