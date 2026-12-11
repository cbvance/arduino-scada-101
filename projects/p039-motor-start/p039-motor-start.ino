// p039-motor-start: the controller works a hardwired seal-in circuit
// with pulses, and proves the result from the starter's own contact.
// 101 Arduino SCADA Projects, Project 39. Board: Uno R3.
// Training build. Not a safety function.
// Wiring: relay module IN1 D8 (start), IN2 D9 (stop), active low.
//   Channel 1 NO contact in parallel with the start button.
//   Channel 2 NC contact in series with the stop button.
//   M1 second pole from TB1-1 (A3, P101_RUN) to TB1-7.
// Console: "start", "stop", "st".
#include "config.h"
#include "bench.h"
#include "inputs.h"
#include "outputs.h"

const uint16_t PULSE_MS    = 500;      // length of a start or stop pulse
const uint16_t FEEDBACK_MS = 2000;     // time allowed for the proof

enum { START, STOP };
DoPoint DO[] = {
  // tag             pin  TB1  activeLow  safe
  { "P101_START",    8,   0,   true,      false },
  { "P101_STOP",     9,   0,   true,      false },
};
const uint8_t DO_N = sizeof(DO) / sizeof(DO[0]);

DiPoint DI[] = {
  // tag          pin  TB1  activeLow  pullup
  { "P101_RUN",   A3,  1,   true,      true },
};
const uint8_t DI_N = sizeof(DI) / sizeof(DI[0]);

enum Waiting : uint8_t { NOTHING, FOR_RUN, FOR_STOP };
enum Alarm   : uint8_t { NO_ALARM, FAIL_TO_START, FAIL_TO_STOP };
Waiting  waiting     = NOTHING;
Alarm    alarm       = NO_ALARM;
uint32_t commandedAt = 0;
bool     pulsing     = false;
bool     byController = false;         // who started it
bool     wasRunning   = false;

void scanInputs() {                    // 10 ms task
  diScan(DI, DI_N);
  if (pulsing && millis() - commandedAt >= PULSE_MS) {
    doWrite(DO[START], false);
    doWrite(DO[STOP], false);
    pulsing = false;
  }
}

void supervise() {                     // 100 ms task
  bool running = DI[0].state;          // P101_RUN, from the starter
  if (running && !wasRunning && waiting != FOR_RUN) byController = false;
  wasRunning = running;
  if (waiting == NOTHING) return;
  bool done = (waiting == FOR_RUN) ? running : !running;
  if (done) {
    waiting = NOTHING;
  } else if (millis() - commandedAt >= FEEDBACK_MS) {
    alarm   = (waiting == FOR_RUN) ? FAIL_TO_START : FAIL_TO_STOP;
    waiting = NOTHING;
  }
}

Task tasks[] = {
  {  10, 0, scanInputs },
  { 100, 0, supervise  },
};
const uint8_t TASK_N = sizeof(tasks) / sizeof(tasks[0]);

void command(uint8_t which) {
  alarm       = NO_ALARM;
  commandedAt = millis();
  pulsing     = true;
  doWrite(DO[which], true);
  waiting      = (which == START) ? FOR_RUN : FOR_STOP;
  byController = (which == START);
}

bool appCommand(char *cmd) {
  if (strcmp(cmd, "start") == 0) { command(START); return true; }
  if (strcmp(cmd, "stop") == 0)  { command(STOP);  return true; }
  if (strcmp(cmd, "st") == 0) {
    if (DI[0].state) {
      Serial.print(F("P101 RUNNING  "));
      Serial.print(byController ? F("by controller") : F("local"));
    } else {
      Serial.print(F("P101 STOPPED"));
    }
    if (alarm == FAIL_TO_START) Serial.print(F("  ALARM FAIL TO START"));
    if (alarm == FAIL_TO_STOP)  Serial.print(F("  ALARM FAIL TO STOP"));
    Serial.println();
    return true;
  }
  return doCommand(cmd, DO, DO_N);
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
