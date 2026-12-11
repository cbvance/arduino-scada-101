// p094-access-levels: the panel of Project 88 now asks who is using
// it. Anyone may look. Acknowledging an alarm needs the operator's
// PIN, and changing a setpoint needs the supervisor's. Every login,
// every refusal, and every lockout goes in the journal.
// 101 Arduino SCADA Projects, Project 94. Board: Uno R4 WiFi.
// Wiring: Project 88. Nothing is added.
// Keys, on the overview:  * then a PIN then #   log in
//                         * when logged in      log out
//        (and the keys of Projects 84, 86, and 88)
// Console: the commands of Project 88, and "who".
// Copy the files of Project 88, and access.h and watchdog.h, from
// lib/Bench.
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
#include "access.h"
#include "watchdog.h"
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

// -------------------------------------------------------------- access
bool     pinEntry = false;             // the PIN page is showing
char     pinText[8] = "";
uint32_t pinMs = 0;

void pinStart() {
  pinEntry = true;
  pinText[0] = '\0';
  pinMs = millis();
}
void pinKey(char key) {
  pinMs = millis();
  uint8_t n = strlen(pinText);
  if (key == 'C') { pinEntry = false; return; }
  if (key == 'B' && n) { pinText[n - 1] = '\0'; return; }
  if (key >= '0' && key <= '9' && n < sizeof(pinText) - 1) {
    pinText[n] = key;
    pinText[n + 1] = '\0';
    return;
  }
  if (key != '#') return;
  pinEntry = false;
  switch (accessTry(pinText)) {
    case AR_OK:
      eventAdd(EV_OPERATOR, "LOGIN", ACCESS_NAME[access.level]);
      panelSay(access.level == AL_SUPERVISOR ? "SUPERVISOR" : "OPERATOR");
      break;
    case AR_WRONG:
      eventAdd(EV_OPERATOR, "LOGIN REFUSED");
      panelSay("WRONG PIN");
      break;
    case AR_LOCKED_NOW:
      eventAdd(EV_OPERATOR, "PIN ENTRY LOCKED");
      panelSay("LOCKED");
      break;
    default:
      panelSay("LOCKED");
      break;
  }
  pinText[0] = '\0';                   // do not keep it
}

// Every key comes through here first. A key that the level does not
// allow goes no further, and the attempt is recorded.
void key(char k) {
  hornSilenced = true;                 // any key: "I have heard it"
  accessKey();
  if (pinEntry) { pinKey(k); return; }
  if (page == PG_OVERVIEW && k == '*') {
    if (access.level != AL_VIEW) {
      eventAdd(EV_OPERATOR, "LOGOUT", ACCESS_NAME[access.level]);
      accessLogout();
    } else pinStart();
    return;
  }
  if (page == PG_OVERVIEW && k == 'A' && !accessMay(AL_SUPERVISOR)) {
    eventAdd(EV_OPERATOR, "REFUSED: SETPOINTS");
    panelSay("SUPERVISOR ONLY");
    return;
  }
  if (page == PG_ALARMS && k == '#' && !accessMay(AL_OPERATOR)) {
    eventAdd(EV_OPERATOR, "REFUSED: ACK");
    panelSay("LOG IN TO ACK");
    return;
  }
  panelKey(k);
}

// Drawn over whatever page is showing.
void accessDraw() {
  char line[21];
  if (pinEntry) {
    if (millis() - pinMs > 15000) { pinEntry = false; pinText[0] = '\0'; return; }
    lcdLine(0, "ENTER PIN");
    // The digits are never shown: one star for each.
    uint8_t n = strlen(pinText);
    memset(line, '*', n);
    line[n] = '_';
    line[n + 1] = '\0';
    lcdLine(1, line);
    uint32_t left = accessLockLeft();
    if (left) snprintf(line, sizeof(line), "LOCKED %3lu s", (unsigned long)left);
    else      line[0] = '\0';
    lcdLine(2, line);
    lcdLine(3, "#=ENTER  C=CANCEL");
    return;
  }
  // Who is logged in takes the place of the site name.
  if (page == PG_OVERVIEW && access.level != AL_VIEW && !deviceStale(dev[STATION])) {
    snprintf(line, sizeof(line), "%-10s", ACCESS_NAME[access.level]);
    lcdAt(0, 0, line);
  }
  if (page != PG_ENTRY && panelNote[0] && millis() - panelNoteMs < 3000) lcdLine(3, panelNote);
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
  if (strcmp(c, "who") == 0) {
    Serial.print(ACCESS_NAME[access.level]);
    Serial.print(F("  logins "));    Serial.print(access.logins);
    Serial.print(F("  refusals "));  Serial.print(access.refusals);
    Serial.print(F("  locked for ")); Serial.print(accessLockLeft());
    Serial.println(F(" s"));
    wdPrint();
    return true;
  }
  if (strcmp(c, "time") == 0)   { clockPrint(); return true; }
  if (strncmp(c, "key ", 4) == 0 && c[4]) { key(c[4] >= 'a' ? c[4] - 32 : c[4]); return true; }
  return false;
}

void setup() {
  wdWhy();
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
  wdArm(1);                            // last: joining the network is slow
}

void loop() {
  edgeStep();
  if (edgeFresh) {
    edgeFresh = false;
    comms();
    alarmsEval();
  }
  char k = keypadPoll();
  if (k) key(k);
  if (accessTick()) {                  // left logged in: logged out
    eventAdd(EV_OPERATOR, "LOGOUT", "TIMED OUT");
    if (page == PG_ENTRY) { entryCancel(entry); page = PG_OVERVIEW; }
  }
  horn();
  panelDraw();
  accessDraw();
  wdDone(0);                           // one whole scan has finished
  wdKick();
  lcdStep();
  ntpLoop();
  pollConsole();
}
