// p042-fail-states: a proof-of-life pulse for the controller healthy
// relay, a stored safe value for the analog output, and two commands
// that hang the program on purpose.
// 101 Arduino SCADA Projects, Project 42. Board: Uno R3.
// Training build. Not a safety function.
// Wiring: D12 - C1 1 uF - node. D1 from GND to node (band at node).
//   D2 from node to gate (band at gate). C2 1 uF and R1 470k from gate
//   to source. The MOSFET switches the coil of KH, fed from F4.
//   A KH contact is in the output power feed after the E-stop chain.
//   Relay module IN1 D8 (P101_START). MCP4725 as Project 34.
// Console: "out P101_START <0|1>", "ao <percent>", "store <percent>",
//   "hang <0|1>" stops the program with the alive pin low or high.
#include "config.h"
#include "bench.h"
#include "outputs.h"
#include "aout.h"

const uint8_t PIN_ALIVE = 12;

DoPoint DO[] = {
  // tag            pin  TB1  activeLow  safe
  { "P101_START",   8,   13,  true,      false },
};
const uint8_t DO_N = sizeof(DO) / sizeof(DO[0]);

AoPoint AO[] = {
  // tag       TB1  units  euLo  euHi   codeLo  codeHi
  { "FY_300",  16,  "%",   0.0,  100.0, 0,      4095 },
};

bool pulse = false;

void alive() {                         // 5 ms task: the last thing that runs
  pulse = !pulse;
  digitalWrite(PIN_ALIVE, pulse);
}

Task tasks[] = {
  { 5, 0, alive },
};
const uint8_t TASK_N = sizeof(tasks) / sizeof(tasks[0]);

bool appCommand(char *cmd) {
  if (strncmp(cmd, "ao ", 3) == 0) {
    if (!aoWrite(AO[0], atof(cmd + 3))) Serial.println(F("MCP4725 no answer"));
    return true;
  }
  if (strncmp(cmd, "store ", 6) == 0) {
    uint16_t code = aoCode(AO[0], atof(cmd + 6));
    Serial.println(dacStore(code) ? F("stored") : F("MCP4725 no answer"));
    return true;
  }
  if (strncmp(cmd, "hang ", 5) == 0) {
    Serial.println(F("hanging. Press reset to recover."));
    Serial.flush();
    digitalWrite(PIN_ALIVE, cmd[5] == '1' ? HIGH : LOW);
    while (true) { }                   // the failure, acted out
  }
  return doCommand(cmd, DO, DO_N);
}

void setup() {
  doBegin(DO, DO_N);
  pinMode(PIN_ALIVE, OUTPUT);
  Wire.begin();
  Wire.setClock(400000);
  benchAppCommand = appCommand;
  benchBegin();
}

void loop() {
  runTasks(tasks, TASK_N);
  pollConsole();
  endScan();
}
