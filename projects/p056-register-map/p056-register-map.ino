// p056-register-map: the station program of Part V with its register
// map, and no network yet. The map is read and written from the
// console through the same six functions the Modbus server will use,
// so the map is proven before a single frame is sent.
// 101 Arduino SCADA Projects, Project 56. Board: Uno R3.
// Bench: Part V wiring. D11 and D13 now belong to the RS-485 port.
// Console: "st"; "map" prints every address;
//   "get <c|d|h|i> <address>"; "set <address> <value>" writes a
//   holding register; "coil <address> <0|1>".
// Copy bench.h, inputs.h, outputs.h, analog.h, ads1115.h, loop420.h,
// logic.h, station.h, pecanflat.h, modbus.h, and stationmap.h from
// lib/Bench into this folder.
#include "config.h"
#include "bench.h"
#include "inputs.h"
#include "outputs.h"
#include "analog.h"
#include "ads1115.h"
#include "loop420.h"
#include "logic.h"
#include "station.h"
#include "pecanflat.h"
#include "modbus.h"
#include "stationmap.h"

Task tasks[] = {
  {  10, 0, stationInputs },
  { 100, 0, control       },
  {   5, 0, stationAlive  },           // last: proof of life for KH
};
const uint8_t TASK_N = sizeof(tasks) / sizeof(tasks[0]);

void report(uint8_t e) {
  if (e) { mbPrintException(e); Serial.println(); }
  else   Serial.println(F("accepted"));
}

bool appCommand(char *cmd) {
  char t = 0;
  unsigned a = 0, v = 0;
  if (strcmp(cmd, "st") == 0)  { pfPrint();  return true; }
  if (strcmp(cmd, "map") == 0) { mapPrint(); return true; }
  if (sscanf(cmd, "get %c %u", &t, &a) == 2) {
    MbTable tab = (t == 'c') ? T_COIL : (t == 'd') ? T_DISCRETE
                : (t == 'h') ? T_HOLDING : T_INPUT;
    mapPrintRow(tab, a);
    return true;
  }
  if (sscanf(cmd, "set %u %u", &a, &v) == 2) {
    mbBeginWrite();
    uint8_t e = mbSetReg(a, v);
    report(e ? e : mbCommit());
    return true;
  }
  if (sscanf(cmd, "coil %u %u", &a, &v) == 2) {
    mbBeginWrite();
    uint8_t e = mbSetCoil(a, v != 0);
    report(e ? e : mbCommit());
    return true;
  }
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
