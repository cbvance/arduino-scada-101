// p097-tank-rtu: Pecan Flat RTU-2, at tank T-200. A second, smaller
// station built from the same files as the first: one level, two
// alarms, one float, on the same cable at address 3. It controls
// nothing. It measures, and it answers.
// 101 Arduino SCADA Projects, Project 97. Board: Uno R3 (the second).
// Wiring: potentiometer wiper -> A0, with 100 k from A0 to 0 V.
//   D4 -> the float contact -> 0 V (a jumper on the bench).
//   RS-485 module: RO -> A2, DI -> D13, DE and RE -> D11.
// Console: "st"; "map"; "get <d|h|i> <address>"; "keep"; "wd"; "mb".
// Copy bench.h, inputs.h, analog.h, logic.h, modbus.h, mbserver.h,
// mbrtu.h, retain.h, watchdog.h, tank.h, and tankmap.h from lib/Bench.
#include <SoftwareSerial.h>
#include <EEPROM.h>
#include "config.h"
#include "bench.h"
#include "inputs.h"
#include "analog.h"
#include "logic.h"
#include "tank.h"
#include "modbus.h"
#include "tankmap.h"
#include "mbserver.h"
#include "mbrtu.h"
#include "retain.h"
#include "watchdog.h"

SoftwareSerial rs485(RS485_RX, RS485_TX);
RtuPort port;
uint8_t tankBites() { return wdNote.bites; }

// The two limits are kept through a power cut, by the method of
// Project 87, and come back in by the same door as a network write.
struct Kept { uint16_t reg[2]; };
Kept     kept;
bool     keptDirty = false, keptFound = false;
uint32_t keptMs = 0;
uint8_t  keptRefused = 0;

void keptNow(Kept &k);
void keptNow(Kept &k) { k.reg[0] = mapHolding(0); k.reg[1] = mapHolding(1); }
void keptRestore() {
  Kept k;
  keptFound = retainLoad(RETAIN_BASE, RETAIN_VERSION, &k, sizeof(k));
  if (keptFound) {
    mbBeginWrite();
    mbSetReg(0, k.reg[0]);
    mbSetReg(1, k.reg[1]);
    keptRefused = mbCommit();
  }
  keptNow(kept);
}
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
  }
}

enum { W_INPUTS, W_CONTROL };
void tInputs()  { wdIn(W_INPUTS);  tankInputs();  wdDone(W_INPUTS); }
void tControl() { wdIn(W_CONTROL); tankControl(); wdDone(W_CONTROL); }

Task tasks[] = {
  {   10, 0, tInputs   },
  {  100, 0, tControl  },
  { 1000, 0, keptWatch },
};
const uint8_t TASK_N = sizeof(tasks) / sizeof(tasks[0]);

bool appCommand(char *cmd) {
  char t = 0;
  unsigned a = 0;
  if (strcmp(cmd, "st") == 0)  { tankPrint(); return true; }
  if (strcmp(cmd, "map") == 0) { mapPrint();  return true; }
  if (strcmp(cmd, "wd") == 0)  { wdPrint();   return true; }
  if (strcmp(cmd, "keep") == 0) {
    Serial.print(F("record "));
    Serial.println(!keptFound ? F("none found at power-up: defaults")
                   : keptRefused ? F("found but REFUSED: defaults") : F("restored at power-up"));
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
  wdWhy();
  diBegin(DI, TANK_DI_N);
  keptRestore();
  rs485.begin(MB_BAUD);
  rtuBegin(port, rs485, RS485_DE, MB_BAUD);
  benchAppCommand = appCommand;
  benchBegin();
  wdPrint();
  wdArm((1 << W_INPUTS) | (1 << W_CONTROL));
}

void loop() {
  runTasks(tasks, TASK_N);
  rtuServerPoll(port, MB_ID);
  retainStep();
  wdKick();
  pollConsole();
  endScan();
}
