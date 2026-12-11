// p091-watchdog-station: the station firmware of Project 87, with the
// watchdog timer inside the microcontroller armed. If the program
// stops, the processor is reset within two seconds, the station
// starts again with its kept setpoints, and it says why it started.
// 101 Arduino SCADA Projects, Project 91. Board: Uno R3.
// Bench: as Project 57. Nothing is added.
// Console: the commands of Project 87, and
//   "wd"     why it started, and the watchdog's counters
//   "hang"   stops the whole program, to prove the watchdog
//   "stall"  stops inside the control task
//   "skip"   stops calling the control task, while all else runs
// Copy the files of Project 87, and watchdog.h, from lib/Bench.
#include <SoftwareSerial.h>
#include <EEPROM.h>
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
#include "retain.h"
#include "watchdog.h"

SoftwareSerial rs485(RS485_RX, RS485_TX);
RtuPort port;

// ------------------------------------------------------------ retained
struct Kept { uint16_t reg[7]; };      // holding registers 0 to 5, and 7
Kept     kept;
bool     keptDirty = false, keptFound = false;
uint32_t keptMs = 0;
uint16_t keptSaves = 0;
uint8_t  keptRefused = 0;              // the exception, if the record was refused

void keptNow(Kept &k) {
  for (uint8_t i = 0; i < 6; i++) k.reg[i] = mapHolding(i);
  k.reg[6] = mapHolding(7);
}
// At power-up. The kept values go in by the same door as a write
// from the network, and are checked by the same code. A record that
// would be refused from the cable is refused from the memory.
void keptRestore() {
  Kept k;
  keptFound = retainLoad(RETAIN_BASE, RETAIN_VERSION, &k, sizeof(k));
  if (keptFound) {
    mbBeginWrite();
    for (uint8_t i = 0; i < 6; i++) mbSetReg(i, k.reg[i]);
    mbSetReg(7, k.reg[6]);
    keptRefused = mbCommit();
  }
  keptNow(kept);                       // what is in use, kept or default
}
// Every second: has a setpoint changed? If it has, wait until it has
// stood still for a few seconds, then save it, a byte a scan.
void keptWatch() {
  Kept now;
  keptNow(now);
  if (memcmp(&now, &kept, sizeof(kept)) != 0) {
    kept = now;
    keptDirty = true;
    keptMs = millis();
  }
  if (keptDirty && !retainBusy() && millis() - keptMs >= RETAIN_SETTLE_MS) {
    retainSaveBegin(RETAIN_BASE, RETAIN_VERSION, &kept, sizeof(kept));
    keptDirty = false;
    keptSaves++;
  }
}
void keptPrint() {
  Serial.print(F("record "));
  if (!keptFound)       Serial.print(F("none found at power-up: defaults"));
  else if (keptRefused) Serial.print(F("found but REFUSED: defaults"));
  else                  Serial.print(F("restored at power-up"));
  Serial.print(F("  serial "));        Serial.print(retainSerial);
  Serial.print(F("  saves "));         Serial.print(keptSaves);
  Serial.print(F("  bytes written ")); Serial.print(retainWrites);
  Serial.println(keptDirty ? F("  WAITING") : retainBusy() ? F("  WRITING") : F(""));
}

// ------------------------------------------------------------ watchdog
// The two tasks the station cannot do without each sign in and out.
// The timer is reset only when both have signed out since last time.
enum { W_INPUTS, W_CONTROL };
bool testStall = false, testSkip = false;

void tInputs() {
  wdIn(W_INPUTS);
  stationInputs();
  wdDone(W_INPUTS);
}
void tControl() {
  if (testSkip) return;                // the "skip" test: never called
  wdIn(W_CONTROL);
  while (testStall) { }                // the "stall" test: never returns
  control();
  wdDone(W_CONTROL);
}

Task tasks[] = {
  {  10, 0, tInputs       },
  { 100, 0, tControl      },
  { 1000, 0, keptWatch    },
  {   5, 0, stationAlive  },           // last: proof of life for KH
};
const uint8_t TASK_N = sizeof(tasks) / sizeof(tasks[0]);

bool appCommand(char *cmd) {
  char t = 0;
  unsigned a = 0;
  if (strcmp(cmd, "st") == 0)  { pfPrint();  return true; }
  if (strcmp(cmd, "map") == 0) { mapPrint(); return true; }
  if (strcmp(cmd, "keep") == 0) { keptPrint(); return true; }
  if (strcmp(cmd, "wd") == 0)    { wdPrint(); return true; }
  if (strcmp(cmd, "hang") == 0)  { Serial.println(F("hanging")); for (;;) { } }
  if (strcmp(cmd, "stall") == 0) { testStall = true; return true; }
  if (strcmp(cmd, "skip") == 0)  { testSkip = true;  return true; }
  if (strcmp(cmd, "forget") == 0) {    // spoil the mark of both copies
    EEPROM.write(RETAIN_BASE, 0);
    EEPROM.write(RETAIN_BASE + RETAIN_HEAD + sizeof(Kept) + 2, 0);
    Serial.println(F("forgotten: reset to see the defaults"));
    return true;
  }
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
  wdWhy();                             // before anything else
  stationBegin();
  keptRestore();                       // before anything can ask
  rs485.begin(MB_BAUD);                // after stationBegin: D13 is TX now
  rtuBegin(port, rs485, RS485_DE, MB_BAUD);
  benchAppCommand = appCommand;
  benchBegin();
  wdPrint();
  wdArm((1 << W_INPUTS) | (1 << W_CONTROL));   // last: setup may be slow
}

void loop() {
  runTasks(tasks, TASK_N);
  rtuServerPoll(port, MB_ID);          // every scan: it times the silence
  retainStep();                        // at most one byte of EEPROM
  wdKick();                            // the only place the timer is reset
  pollConsole();
  endScan();
}
