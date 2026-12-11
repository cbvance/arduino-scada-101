// p057-rtu-server: Pecan Flat RTU-1 as a Modbus RTU server. This is
// the station firmware for the rest of Part VI.
// 101 Arduino SCADA Projects, Project 57. Board: Uno R3.
// Bench: Part V wiring, plus the RS-485 transceiver of Project 55:
//   RO -> A2, DI -> D13, DE and RE -> D11. 9600 baud, 8N1, address 1.
// The map is in stationmap.h and in Appendix A of the book.
// Console: "st"; "mb" prints the port counters; "map";
//   "get <c|d|h|i> <address>".
// Copy bench.h, inputs.h, outputs.h, analog.h, ads1115.h, loop420.h,
// logic.h, station.h, pecanflat.h, modbus.h, stationmap.h,
// mbserver.h, and mbrtu.h from lib/Bench into this folder.
#include <SoftwareSerial.h>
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
#include "mbserver.h"
#include "mbrtu.h"

SoftwareSerial rs485(RS485_RX, RS485_TX);
RtuPort port;

Task tasks[] = {
  {  10, 0, stationInputs },
  { 100, 0, control       },
  {   5, 0, stationAlive  },           // last: proof of life for KH
};
const uint8_t TASK_N = sizeof(tasks) / sizeof(tasks[0]);

bool appCommand(char *cmd) {
  char t = 0;
  unsigned a = 0;
  if (strcmp(cmd, "st") == 0)  { pfPrint();  return true; }
  if (strcmp(cmd, "map") == 0) { mapPrint(); return true; }
  if (strcmp(cmd, "mb") == 0) {
    Serial.print(F("requests "));     Serial.print(port.frames);
    Serial.print(F("  replies "));    Serial.print(port.replies);
    Serial.print(F("  refused "));    Serial.print(port.refusals);
    Serial.print(F("  for others ")); Serial.print(port.forOthers);
    Serial.print(F("  bad crc "));    Serial.println(port.crcErrors);
    return true;
  }
  if (sscanf(cmd, "get %c %u", &t, &a) == 2) {
    MbTable tab = (t == 'c') ? T_COIL : (t == 'd') ? T_DISCRETE
                : (t == 'h') ? T_HOLDING : T_INPUT;
    mapPrintRow(tab, a);
    return true;
  }
  return false;
}

void setup() {
  stationBegin();
  rs485.begin(MB_BAUD);                // after stationBegin: D13 is TX now
  rtuBegin(port, rs485, RS485_DE, MB_BAUD);
  benchAppCommand = appCommand;
  benchBegin();
}

void loop() {
  runTasks(tasks, TASK_N);
  rtuServerPoll(port, MB_ID);          // every scan: it times the silence
  pollConsole();
  endScan();
}
