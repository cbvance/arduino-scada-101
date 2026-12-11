// p088-event-log: a journal. Every alarm, every return to normal,
// every acknowledgment, every value an operator entered and what the
// station said to it, every loss of the cable: one numbered line
// each, with the time it happened, on the panel and on the card.
// 101 Arduino SCADA Projects, Project 88. Board: Uno R4 WiFi.
// Wiring: Project 86, plus the SD card module of Project 79.
// Keys:  B journal    A older    B newer    C back
// Console: "st"; "events"; "alarms"; "ack"; "tags"; "time"; "key <k>".
// Copy bench.h, modbus.h, mbrtu.h, poller.h, net.h, secrets.h,
// clock.h, edge.h, lcd2004.h, keypad.h, entry.h, alarms.h, events.h,
// and screens.h from lib/Bench.
#include <SPI.h>
#include <SD.h>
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
#include "events.h"
#include "screens.h"

bool     hornSilenced = false, cardOk = false;
bool     wasStale[DEV_N] = { false, false };
uint16_t cardLines = 0, cardLost = 0;

// Each event goes to the card as it happens: open, one line, close.
// What is closed is safe if the power goes. Project 79 has the reasons.
void toCard(const Event &e) {
  char line[80];
  eventLine(e, line, sizeof(line));
  Serial.println(line);
  if (!cardOk) cardOk = SD.begin(SD_CS);
  if (!cardOk) { cardLost++; return; }
  bool fresh = !SD.exists(EVENT_FILE);
  File f = SD.open(EVENT_FILE, FILE_WRITE);
  if (!f) { cardOk = false; cardLost++; return; }
  if (fresh) f.println(F("seq,time_utc,kind,text"));
  f.println(line);
  f.close();
  cardLines++;
}

void onAlarm(uint8_t i, AlWhat what) {
  if (what == AW_ACTIVE) hornSilenced = false;
  eventAdd(what == AW_ACTIVE ? EV_ALARM : what == AW_CLEARED ? EV_CLEARED : EV_ACK,
           alarm[i].tag, alarm[i].text);
}
void onOperator(const char *what) { eventAdd(EV_OPERATOR, "SET", what); }
void onWriteDone(uint8_t i, RtuResult r, uint8_t exception) {
  panelWriteDone(i, r, exception);
  char why[16];
  if (r == RTU_OK)             strcpy(why, "ACCEPTED");
  else if (r == RTU_EXCEPTION) snprintf(why, sizeof(why), "REFUSED %02u", exception);
  else                         strcpy(why, "NOT SENT");
  eventAdd(EV_RESULT, tag[i].name, why);
}
// The first setting of the clock is an event, and so is any later
// correction of more than a second: the times before it are suspect.
void onClock() {
  static bool first = true;
  if (!first && abs(ntpLastStepMs) < 1000) return;
  first = false;
  eventAdd(EV_SYSTEM, "CLOCK SET FROM", clockSource);
}

void comms() {
  for (uint8_t d = 0; d < DEV_N; d++) {
    bool stale = deviceStale(dev[d]);
    if (stale == wasStale[d]) continue;
    wasStale[d] = stale;
    eventAdd(EV_COMM, dev[d].name, stale ? "NOT ANSWERING" : "ANSWERING");
  }
}
void horn() {
  bool unseen = false;
  for (uint8_t i = 0; i < ALARM_N; i++) unseen = unseen || alarm[i].state == AL_UNACK;
  digitalWrite(HORN_PIN, unseen && !hornSilenced ? HIGH : LOW);
}

bool appCommand(char *c) {
  if (strcmp(c, "st") == 0) {
    lcdPrintStatus();
    Serial.print(F("events "));           Serial.print(eventSeq);
    Serial.print(F("  card "));           Serial.print(cardOk ? F("ok") : F("ABSENT"));
    Serial.print(F("  lines written "));  Serial.print(cardLines);
    Serial.print(F("  not written "));    Serial.println(cardLost);
    return true;
  }
  if (strcmp(c, "events") == 0) { eventsPrint(EVENT_N); return true; }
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
  edgeWriteDone = onWriteDone;
  alarmEvent    = onAlarm;
  panelOperator = onOperator;
  eventSink     = toCard;
  ntpOnSync     = onClock;
  benchAppCommand = appCommand;
  benchBegin();
  keypadBegin();
  lcdBegin();
  lcdClearWant();
  cardOk = SD.begin(SD_CS);
  eventAdd(EV_SYSTEM, "POWER UP", FW_NAME);
  netBegin();
  ntpBegin();
}

void loop() {
  edgeStep();
  if (edgeFresh) {
    edgeFresh = false;
    comms();
    alarmsEval();
  }
  char key = keypadPoll();
  if (key) {
    hornSilenced = true;
    panelKey(key);
  }
  horn();
  panelDraw();
  lcdStep();
  ntpLoop();
  pollConsole();
}
