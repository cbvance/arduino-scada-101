// p096-pump-station: the firmware of Pecan Flat RTU-1 as it goes to
// site. It is the station of Project 92, complete, with two things
// added for the site: an interlock that the master may ask for (IL-1,
// tank high: pumps inhibited), and its own history where the master
// can read it. Register map version 2: Appendix A.
// 101 Arduino SCADA Projects, Project 96. Board: Uno R3.
// Bench: as Project 93. Nothing is wired.
// Console: the commands of Project 92, and
//   "il"    the interlock: asked for, in force, why the pumps are held
// IL-1 is in force only while the master is being watched and is
// there. If the master goes, the inhibit goes with it: this station
// cannot see the tank, and will not stay stopped on old news.
// Copy the files of Project 92 from lib/Bench.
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
#include "powerfail.h"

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

// ---------------------------------------------------------------- life
// What the station knows about its own history, kept in a second
// record beside the setpoints: how often it has started and why, and
// the totals that would otherwise begin again from zero.
struct Life {
  uint16_t boots, bites, cuts;         // starts, watchdog resets, power cuts
  uint32_t gallons;
  uint32_t runSec[2];
  uint16_t pumpStarts[2];
  uint8_t  savedAtCut;                 // 1: the last stop was a power cut, saved in time
  uint8_t  spare;
};
Life     life = { 0, 0, 0, 0, { 0, 0 }, { 0, 0 }, 0, 0 };
bool     lifeFound = false, lastStopSaved = false;
uint32_t restartMs = 0, lifeSaveMs = 0;
bool     held[2] = { false, false };   // the network's own out-of-service wishes
bool     holding = false;
uint16_t cutSaveMs = 0;

void lifeNow() {
  life.gallons = total.whole;
  for (uint8_t i = 0; i < 2; i++) {
    life.runSec[i]     = runSec[i];
    life.pumpStarts[i] = starts[i];
  }
}
// At power-up: take up the totals where they stopped, count this
// start, and note whether the last stop was saved in time.
void lifeRestore() {
  lifeFound = retainLoad(LIFE_BASE, LIFE_VERSION, &life, sizeof(life));
  if (lifeFound) {
    total.whole = life.gallons;
    for (uint8_t i = 0; i < 2; i++) {
      runSec[i] = life.runSec[i];
      starts[i] = life.pumpStarts[i];
    }
  }
  lastStopSaved = life.savedAtCut == 1;
  life.boots++;
  if (wdCause == WC_WATCHDOG) life.bites++;
  life.savedAtCut = 0;                 // not yet true of this run
  retainSave(LIFE_BASE, LIFE_VERSION, &life, sizeof(life));
}

// The supply is going. There is about a second. In this order: stop
// asking for the pumps, then save. Nothing is printed until it is done.
void onPowerFail() {
  uint32_t t0 = millis();
  for (uint8_t i = 0; i < 2; i++) held[i] = outOfService[i];
  holding = true;
  lifeNow();
  life.cuts++;
  life.savedAtCut = 1;
  while (retainBusy()) retainStep();   // finish any setpoint save in hand
  retainSave(LIFE_BASE, LIFE_VERSION, &life, sizeof(life));
  cutSaveMs = millis() - t0;
  Serial.print(F("POWER FAIL: saved in "));
  Serial.print(cutSaveMs);
  Serial.println(F(" ms"));
}
// It came back without the controller ever stopping: a dip.
void onPowerBack() {
  restartMs = millis();
  life.savedAtCut = 0;                 // this run goes on: the mark must not outlive it
  retainSaveBegin(LIFE_BASE, LIFE_VERSION, &life, sizeof(life));
  Serial.println(F("POWER BACK: waiting before restart"));
}

// While the supply is bad, and for RESTART_DELAY_MS after it is good
// or after any start, both pumps are held out of service. The control
// task goes on running, so they are stopped in order, and a pump
// whose supply has gone is not reported as a pump that has failed.
bool    inhibited = false;             // IL-1 in force
uint8_t holdWhy   = 0;                 // input register 30
bool mapInhibited() { return inhibited; }

void holdStep() {
  // IL-1. Asked for by the master; believed only while the master is there.
  if (masterInhibit && (commWindow == 0 || commAge > commWindow)) {
    masterInhibit = false;
    Serial.println(F("IL-1 DROPPED: MASTER LOST"));
  }
  if (masterInhibit != inhibited) {
    inhibited = masterInhibit;
    Serial.println(inhibited ? F("IL-1: PUMPS INHIBITED BY MASTER") : F("IL-1: INHIBIT REMOVED"));
  }
  bool supply  = pwState != PW_GOOD;
  bool restart = millis() - restartMs < RESTART_DELAY_MS;
  bool waiting = supply || restart || inhibited;
  holdWhy = supply ? 2 : restart ? 1 : inhibited ? 3 : 0;
  if (waiting && !holding) {
    for (uint8_t i = 0; i < 2; i++) held[i] = outOfService[i];
    holding = true;
  }
  if (holding && waiting) outOfService[0] = outOfService[1] = true;
  if (holding && !waiting) {
    for (uint8_t i = 0; i < 2; i++) outOfService[i] = held[i];
    holding = false;
    Serial.println(F("RESTART: pumps released"));
  }
}
// Input registers 30 to 35: the station's own history, for the master.
uint16_t mapExtra(uint8_t a) {
  switch (a) {
    case 0:  return holdWhy;
    case 1:  return life.boots;
    case 2:  return life.bites;
    case 3:  return life.cuts;
    case 4:  return wdCause;
    default: return (uint16_t)(pwVolts * 10.0 + 0.5);
  }
}
void ilPrint() {
  Serial.print(F("IL-1 asked "));   Serial.print(masterInhibit ? F("YES") : F("no"));
  Serial.print(F("  in force "));   Serial.print(inhibited ? F("YES") : F("no"));
  Serial.print(F("  pumps held: "));
  const char *const why[] = { "no", "after a start", "supply", "IL-1" };
  Serial.println(why[holdWhy]);
}
// Once an hour the totals are saved anyway, a byte a scan, so that a
// watchdog reset costs at most an hour of them.
void lifeHourly() {
  if (millis() - lifeSaveMs < 3600000UL || retainBusy() || pwState != PW_GOOD) return;
  lifeSaveMs = millis();
  lifeNow();
  retainSaveBegin(LIFE_BASE, LIFE_VERSION, &life, sizeof(life));
}
void lifePrint() {
  Serial.print(lifeFound ? F("record found") : F("no record: first start"));
  Serial.print(F("  starts "));       Serial.print(life.boots);
  Serial.print(F("  bites "));        Serial.print(life.bites);
  Serial.print(F("  power cuts "));   Serial.print(life.cuts);
  Serial.print(F("  last stop "));    Serial.println(lastStopSaved ? F("SAVED AT POWER FAIL") : F("not saved"));
  Serial.print(F("gallons "));        Serial.print(total.whole);
  Serial.print(F("  run seconds "));  Serial.print(runSec[0]);
  Serial.print(' ');                  Serial.print(runSec[1]);
  Serial.print(F("  pump starts "));  Serial.print(starts[0]);
  Serial.print(' ');                  Serial.print(starts[1]);
  Serial.println(holding ? F("  HOLDING") : F(""));
}

// ------------------------------------------------------------ watchdog
// The two tasks the station cannot do without each sign in and out.
// The timer is reset only when both have signed out since last time.
enum { W_INPUTS, W_CONTROL };
bool testStall = false, testSkip = false;

void tInputs() {
  wdIn(W_INPUTS);
  powerStep();                         // every 10 ms, before anything else
  stationInputs();
  wdDone(W_INPUTS);
}
void tControl() {
  if (testSkip) return;                // the "skip" test: never called
  wdIn(W_CONTROL);
  while (testStall) { }                // the "stall" test: never returns
  holdStep();
  control();
  wdDone(W_CONTROL);
}

Task tasks[] = {
  {  10, 0, tInputs       },
  { 100, 0, tControl      },
  { 1000, 0, keptWatch    },
  { 1000, 0, lifeHourly   },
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
  if (strcmp(cmd, "pw") == 0)    { powerPrint(); return true; }
  if (strcmp(cmd, "life") == 0)  { lifePrint(); return true; }
  if (strcmp(cmd, "il") == 0)    { ilPrint(); return true; }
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
  lifeRestore();
  powerFail = onPowerFail;
  powerBack = onPowerBack;
  restartMs = millis();                // a start is a restart: wait
  rs485.begin(MB_BAUD);                // after stationBegin: D13 is TX now
  rtuBegin(port, rs485, RS485_DE, MB_BAUD);
  benchAppCommand = appCommand;
  benchBegin();
  wdPrint();
  lifePrint();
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
