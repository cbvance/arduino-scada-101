// p053-hoa-modes: what the controller does with a pump in each
// position of its selector, and with the pump beside it.
// 101 Arduino SCADA Projects, Project 53. Board: Uno R3.
// Training build. Not a safety function.
// Bench: Part V wiring. The selector HS_100 belongs to P101. P102 has
//   no selector on this bench and is always in AUTO.
//   On a real starter the HAND contact runs the motor through its own
//   wiring. Here the selector has two contact blocks and both are
//   inputs, so the controller runs P101 in HAND.
// Console: "st", "rst".
#include "config.h"
#include "bench.h"
#include "inputs.h"
#include "outputs.h"
#include "analog.h"
#include "ads1115.h"
#include "loop420.h"
#include "logic.h"
#include "station.h"
Pump pump[2] = {
  { "P101", P_STOPPED, PF_NONE, false, 0 },
  { "P102", P_STOPPED, PF_NONE, false, 0 },
};

Duty duty = {
  8.0, 10.0, 4.0,                      // start lead, start lag, stop all
  0, false, false,
  { 2000, 0, false, false },           // lead must be called for 2 s
  { 5000, 0, false, false },           // lag must be called for 5 s
  { false, false },
};

Ton  lowLevel  = { 1000, 0, false, false };
Ton  notInAuto = { 10000, 0, false, false };   // ten minutes on a real site
Mode mode = MODE_OFF;

void control() {                       // 100 ms task
  stationAnalogs();
  mode = stationMode();
  bool low = tonUpdate(lowLevel, DI[I_LSL].state);

  // A pump is available to the automatic logic only in AUTO and healthy.
  bool avail0 = (mode == MODE_AUTO) && pump[0].state != P_FAULT;
  bool avail1 = pump[1].state != P_FAULT;
  if (aiGood(LT)) dutyStep(duty, AI[LT].value, avail0, avail1);

  // Who decides for P101 depends on the selector. Nothing is remembered
  // from one position to the next.
  if      (mode == MODE_AUTO) pump[0].request = duty.want[0];
  else if (mode == MODE_HAND) pump[0].request = (pump[0].state != P_FAULT);
  else                        pump[0].request = false;     // OFF or FAULT
  pump[1].request = duty.want[1];

  // The interlock applies in every position.
  for (uint8_t i = 0; i < 2; i++) {
    bool commanded = (pump[i].state == P_STARTING || pump[i].state == P_RUNNING);
    if (commanded && low) pumpTrip(pump[i]);
  }

  doWrite(DO[O_P101], pumpStep(pump[0], DI[I_P101_RUN].state));
  doWrite(DO[O_P102], pumpStep(pump[1], DI[I_P102_RUN].state));
  bool alarm = tonUpdate(notInAuto, mode != MODE_AUTO) || mode == MODE_FAULT;
  doWrite(DO[O_ALARM], alarm);
}

Task tasks[] = {
  {  10, 0, stationInputs },
  { 100, 0, control       },
  {   5, 0, stationAlive  },           // last: proof of life for KH
};
const uint8_t TASK_N = sizeof(tasks) / sizeof(tasks[0]);

bool appCommand(char *cmd) {
  if (strcmp(cmd, "st") == 0) {
    stationPrintLevel();
    Serial.print(F("HS_100 "));
    if      (mode == MODE_AUTO)  Serial.println(F("AUTO"));
    else if (mode == MODE_HAND)  Serial.println(F("HAND  P101 not available"));
    else if (mode == MODE_OFF)   Serial.println(F("OFF  P101 not available"));
    else                         Serial.println(F("FAULT  P101 not available"));
    if (notInAuto.q) Serial.println(F("ALARM P101 NOT IN AUTO"));
    Serial.print(F("lead P10"));  Serial.println(duty.lead + 1);
    pumpPrint(pump[0]);
    pumpPrint(pump[1]);
    return true;
  }
  if (strcmp(cmd, "rst") == 0) { pumpReset(pump[0]); pumpReset(pump[1]); return true; }
  return false;
}

void setup() {
  stationBegin();
  benchAppCommand = appCommand;
  benchBegin();
}

void loop() {
  runTasks(tasks, TASK_N);
  pollConsole();
  endScan();
}
