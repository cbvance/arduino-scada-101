// p041-stack-light: a stack light and horn run to ISA-18.1 sequence A.
// 101 Arduino SCADA Projects, Project 41. Board: Uno R3.
// Wiring: relay module IN1 D8 red, IN2 D9 amber, IN3 D10 green,
//   IN4 D11 horn. Active low. NO contacts feed the lamps and buzzer
//   from the output power terminal.
//   Alarm switch TB1-3 (D4), warning switch TB1-4 (D5), acknowledge
//   button TB1-5 (D6), each to TB1-7.
// Console: "lt" lamp test, "st" states.
#include "config.h"
#include "bench.h"
#include "inputs.h"
#include "outputs.h"

enum { RED, AMBER, GREEN, HORN };
DoPoint DO[] = {
  // tag           pin  TB1  activeLow  safe
  { "XA_100_RED",  8,   0,   true,      false },
  { "XA_100_AMB",  9,   0,   true,      false },
  { "XA_100_GRN",  10,  0,   true,      false },
  { "XA_100_HORN", 11,  0,   true,      false },
};
const uint8_t DO_N = sizeof(DO) / sizeof(DO[0]);

enum { IN_ALARM, IN_WARN, IN_ACK };
DiPoint DI[] = {
  // tag          pin  TB1  activeLow  pullup
  { "LAHH_100",   4,   3,   true,      true },
  { "XA_101",     5,   4,   true,      true },
  { "HS_ACK",     6,   5,   true,      true },
};
const uint8_t DI_N = sizeof(DI) / sizeof(DI[0]);

enum State : uint8_t { NORMAL, UNACKED, ACKED };
struct Point {
  State   state;
  uint8_t lamp;                        // index into DO
};
Point alarmPt = { NORMAL, RED };
Point warnPt  = { NORMAL, AMBER };

bool     flashOn  = false;
bool     ackLast  = false;
uint32_t lampTest = 0;                 // millis when a lamp test ends

void sequence(Point &a, bool active, bool ackPressed) {
  switch (a.state) {
    case NORMAL: if (active) a.state = UNACKED;            break;
    case UNACKED:                       // locked in until acknowledged
      if (ackPressed) a.state = active ? ACKED : NORMAL;   break;
    case ACKED:  if (!active) a.state = NORMAL;            break;
  }
}

void lamp(const Point &a) {
  bool on = (a.state == ACKED) || (a.state == UNACKED && flashOn);
  doWrite(DO[a.lamp], on);
}

void annunciate() {                    // 10 ms task
  diScan(DI, DI_N);
  bool ack = DI[IN_ACK].state && !ackLast;     // the press, not the hold
  ackLast  = DI[IN_ACK].state;
  sequence(alarmPt, DI[IN_ALARM].state, ack);
  sequence(warnPt,  DI[IN_WARN].state,  ack);

  if (lampTest != 0) {
    if (millis() < lampTest) {
      for (uint8_t i = 0; i < DO_N; i++) doWrite(DO[i], true);
      return;
    }
    lampTest = 0;
  }
  lamp(alarmPt);
  lamp(warnPt);
  doWrite(DO[GREEN], alarmPt.state == NORMAL && warnPt.state == NORMAL);
  doWrite(DO[HORN],  alarmPt.state == UNACKED || warnPt.state == UNACKED);
}

void flash() {                         // 250 ms task: 2 flashes a second
  flashOn = !flashOn;
}

Task tasks[] = {
  {  10, 0, annunciate },
  { 250, 0, flash      },
};
const uint8_t TASK_N = sizeof(tasks) / sizeof(tasks[0]);

void printState(const __FlashStringHelper *name, State s) {
  Serial.print(name);
  if      (s == NORMAL)  Serial.println(F("  NORMAL"));
  else if (s == UNACKED) Serial.println(F("  UNACKNOWLEDGED"));
  else                   Serial.println(F("  ACKNOWLEDGED"));
}

bool appCommand(char *cmd) {
  if (strcmp(cmd, "lt") == 0) { lampTest = millis() + 2000; return true; }
  if (strcmp(cmd, "st") == 0) {
    printState(F("LAHH_100"), alarmPt.state);
    printState(F("XA_101"),   warnPt.state);
    return true;
  }
  return false;
}

void setup() {
  doBegin(DO, DO_N);
  diBegin(DI, DI_N);
  benchAppCommand = appCommand;
  benchBegin();
}

void loop() {
  runTasks(tasks, TASK_N);
  pollConsole();
  endScan();
}
