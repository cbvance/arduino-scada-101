// stationmap.h - the Modbus register map of Pecan Flat RTU-1, and the
// six functions that mbserver.h calls to reach it. Designed in
// Project 56. Printed in full in Appendix A of the book.
// Include after pecanflat.h and modbus.h, before mbserver.h is used.
//
// Addresses are protocol addresses and start at 0. A client that
// counts from 1 (Ignition by default, and most "4xxxx" documents)
// adds one: input register address 6 is IR7, or 30007.
//
// INPUT REGISTERS  (function 04, read only)
//   0  device type, 1001          1  firmware, 100 = 1.00
//   2  map version, 1             3  heartbeat, counts seconds
//   4  status word                5  alarm word
//   6  LT_100 level, ft x 100     7  LT_100 quality (192, 64, 0)
//   8  FT_100 flow, gpm x 10      9  FT_100 quality
//  10  P-101 state (0 to 4)      11  P-101 fault code (0 to 4)
//  12  P-102 state               13  P-102 fault code
//  14  HS_100 mode (0 off, 1 hand, 2 auto, 3 fault)
//  15  lead pump (1 or 2)
//  16-17  flow total, gallons, 32-bit unsigned, high word first
//  18-19  LT_100 level, ft, float, high word first
//  20-21  FT_100 flow, gpm, float, high word first
//  22-23  P-101 run time, seconds, 32-bit unsigned
//  24-25  P-102 run time, seconds, 32-bit unsigned
//  26  P-101 starts              27  P-102 starts
//  28  SC_101 speed reference to the drive, Hz x 10 (0 = stop)
//  29  seconds since the client heartbeat last changed
// HOLDING REGISTERS  (functions 03, 06, 16)
//   0  lead start level, ft x 100    1  lag start level, ft x 100
//   2  stop level, ft x 100          3  LAH_100 limit, ft x 100
//   4  LAL_100 limit, ft x 100       5  P-101 speed, Hz x 10
//   6  client heartbeat              7  client watch time, s (0 = off)
// DISCRETE INPUTS  (function 02)
//   0 P101_RUN  1 P102_RUN  2 LSH_100  3 LSL_100  4 HS_100 hand
//   5 HS_100 auto  6 ES_100 output power  7 XA_100 station alarm
// COILS  (functions 01, 05, 15)
//   0 fault reset (reads back 0)  1 P-101 out of service
//   2 P-102 out of service
//
// MAP VERSION 2 (Part X: define MAP_V2 in config.h). Everything above
// is unchanged. Added:
//   status word bit 15: pumps inhibited by the master (IL-1)
//   input register 30  why the pumps are held: 0 not held, 1 waiting
//                      after a start, 2 supply bad, 3 IL-1
//   31 starts   32 watchdog resets   33 power cuts   (kept counts)
//   34 why this start: 0 power on, 1 watchdog, 2 brownout, 3 reset pin
//   35 the 24 V bus, V x 10
//   holding register 8  IL-1: the master asks for the pumps to be
//                      inhibited (1) or not (0). Refused unless the
//                      client watch time is set. Not kept.
#ifndef STATIONMAP_H
#define STATIONMAP_H

const uint16_t MAP_DEVICE  = 1001;
#ifdef MAP_V2
const uint16_t MAP_FW      = 200;
const uint16_t MAP_VERSION = 2;
const uint16_t IR_COUNT = 36, HR_COUNT = 9, DI_COUNT = 8, COIL_COUNT = 3;
bool     masterInhibit = false;      // holding register 8, as asked
uint16_t mapExtra(uint8_t a);        // input registers 30 on: the sketch
bool     mapInhibited();             // the sketch: is IL-1 in force
#else
const uint16_t MAP_FW      = 100;
const uint16_t MAP_VERSION = 1;
const uint16_t IR_COUNT = 30, HR_COUNT = 8, DI_COUNT = 8, COIL_COUNT = 3;
#endif

// Status word, input register 4.
inline uint16_t mapStatus() {
  uint16_t w = 0;
  Mode m = stationMode();
  if (DI[I_P101_RUN].state)       w |= 1 << 0;
  if (DI[I_P102_RUN].state)       w |= 1 << 1;
  if (pump[0].state == P_FAULT)   w |= 1 << 2;
  if (pump[1].state == P_FAULT)   w |= 1 << 3;
  if (DI[I_LSH].state)            w |= 1 << 4;
  if (DI[I_LSL].state)            w |= 1 << 5;
  if (DI[I_ES].state)             w |= 1 << 6;
  if (backup)                     w |= 1 << 7;
  if (!aiGood(LT))                w |= 1 << 8;
  if (!aiGood(FT))                w |= 1 << 9;
  if (m == MODE_AUTO)             w |= 1 << 10;
  if (m == MODE_HAND)             w |= 1 << 11;
  if (commLost)                   w |= 1 << 12;
  if (outOfService[0])            w |= 1 << 13;
  if (outOfService[1])            w |= 1 << 14;
#ifdef MAP_V2
  if (mapInhibited())             w |= 1 << 15;
#endif
  return w;
}

// Alarm word, input register 5. Any bit set lights XA_100.
inline uint16_t mapAlarms() {
  uint16_t w = 0;
  if (lah.active)                 w |= 1 << 0;
  if (lal.active)                 w |= 1 << 1;
  if (pump[0].state == P_FAULT)   w |= 1 << 2;
  if (pump[1].state == P_FAULT)   w |= 1 << 3;
  if (backup)                     w |= 1 << 4;
  if (DI[I_LSH].state)            w |= 1 << 5;
  if (commLost)                   w |= 1 << 6;
  return w;
}

inline uint16_t mapHolding(uint8_t a) {
  switch (a) {
    case 0:  return (uint16_t)(duty.startLead * 100.0 + 0.5);
    case 1:  return (uint16_t)(duty.startLag  * 100.0 + 0.5);
    case 2:  return (uint16_t)(duty.stopAll   * 100.0 + 0.5);
    case 3:  return (uint16_t)(lah.limit      * 100.0 + 0.5);
    case 4:  return (uint16_t)(lal.limit      * 100.0 + 0.5);
    case 5:  return speedRef;
    case 6:  return clientBeat;
#ifdef MAP_V2
    case 7:  return commWindow;
    default: return masterInhibit;
#else
    default: return commWindow;
#endif
  }
}

bool mbGetReg(MbTable t, uint16_t a, uint16_t &v) {
  if (t == T_HOLDING) {
    if (a >= HR_COUNT) return false;
    v = mapHolding(a);
    return true;
  }
  if (t != T_INPUT || a >= IR_COUNT) return false;
  uint32_t lt = mbFloatBits(AI[LT].value), ft = mbFloatBits(AI[FT].value);
  bool p101 = pump[0].state == P_STARTING || pump[0].state == P_RUNNING;
  switch (a) {
    case 0:  v = MAP_DEVICE;   break;
    case 1:  v = MAP_FW;       break;
    case 2:  v = MAP_VERSION;  break;
    case 3:  v = heartbeat;    break;
    case 4:  v = mapStatus();  break;
    case 5:  v = mapAlarms();  break;
    case 6:  v = (uint16_t)(int16_t)(AI[LT].value * 100.0 + 0.5); break;
    case 7:  v = AI[LT].quality; break;
    case 8:  v = (uint16_t)(int16_t)(AI[FT].value * 10.0 + 0.5);  break;
    case 9:  v = AI[FT].quality; break;
    case 10: v = pump[0].state; break;
    case 11: v = pump[0].fault; break;
    case 12: v = pump[1].state; break;
    case 13: v = pump[1].fault; break;
    case 14: v = stationMode(); break;
    case 15: v = duty.lead + 1; break;
    case 16: v = total.whole >> 16;     break;
    case 17: v = total.whole & 0xFFFF;  break;
    case 18: v = lt >> 16;              break;
    case 19: v = lt & 0xFFFF;           break;
    case 20: v = ft >> 16;              break;
    case 21: v = ft & 0xFFFF;           break;
    case 22: v = runSec[0] >> 16;       break;
    case 23: v = runSec[0] & 0xFFFF;    break;
    case 24: v = runSec[1] >> 16;       break;
    case 25: v = runSec[1] & 0xFFFF;    break;
    case 26: v = starts[0];             break;
    case 27: v = starts[1];             break;
    case 28: v = p101 ? speedRef : 0;   break;
#ifdef MAP_V2
    case 29: v = commAge;               break;
    default: v = mapExtra(a - 30);      break;
#else
    default: v = commAge;               break;
#endif
  }
  return true;
}

bool mbGetBit(MbTable t, uint16_t a, bool &v) {
  if (t == T_COIL) {
    if (a >= COIL_COUNT) return false;
    v = (a == 0) ? false : outOfService[a - 1];
    return true;
  }
  if (t != T_DISCRETE || a >= DI_COUNT) return false;
  v = (a < 7) ? DI[a].state : !pfHealthy();
  return true;
}

// Writes are staged, then checked together, then applied together. A
// request that changes three setpoints changes all three or none.
uint16_t stageReg[HR_COUNT];
bool     stageCoil[COIL_COUNT];

void mbBeginWrite() {
  for (uint8_t i = 0; i < HR_COUNT; i++) stageReg[i] = mapHolding(i);
  stageCoil[0] = false;
  stageCoil[1] = outOfService[0];
  stageCoil[2] = outOfService[1];
}

uint8_t mbSetReg(uint16_t a, uint16_t v) {
  if (a >= HR_COUNT) return EX_ADDRESS;
  stageReg[a] = v;
  return EX_NONE;
}

uint8_t mbSetCoil(uint16_t a, bool v) {
  if (a >= COIL_COUNT) return EX_ADDRESS;
  stageCoil[a] = v;
  return EX_NONE;
}

uint8_t mbCommit() {
  const uint16_t *r = stageReg;
  // The levels must stay in order, 0.5 ft apart, inside the 20 ft span.
  bool range = true;
  for (uint8_t i = 0; i < 5; i++) range = range && r[i] <= 2000;
  bool order = range && r[4] + 50 <= r[2] && r[2] + 50 <= r[0]
               && r[0] + 50 <= r[1] && r[1] + 50 <= r[3];
  bool speed = r[5] >= 200 && r[5] <= 600;             // 20.0 to 60.0 Hz
  bool watch = r[7] == 0 || (r[7] >= 5 && r[7] <= 600);
  if (!order || !speed || !watch) return EX_VALUE;
#ifdef MAP_V2
  if (r[8] > 1) return EX_VALUE;
  // An interlock is taken only from a master that is being watched:
  // otherwise nothing would ever take it off again.
  if (r[8] == 1 && r[7] == 0) return EX_FAILURE;
#endif
  // Taking a pump out of service, or resetting a fault, is refused
  // unless the selector at the station is in AUTO.
  bool change = stageCoil[0] || stageCoil[1] != outOfService[0]
                || stageCoil[2] != outOfService[1];
  if (change && stationMode() != MODE_AUTO) return EX_FAILURE;

  duty.startLead = r[0] / 100.0;
  duty.startLag  = r[1] / 100.0;
  duty.stopAll   = r[2] / 100.0;
  lah.limit      = r[3] / 100.0;
  lal.limit      = r[4] / 100.0;
  speedRef       = r[5];
  pfClientBeat(r[6]);
  commWindow     = r[7];
#ifdef MAP_V2
  masterInhibit  = r[8] == 1;
#endif
  if (stageCoil[0]) pfReset();
  outOfService[0] = stageCoil[1];
  outOfService[1] = stageCoil[2];
  return EX_NONE;
}

inline void mapPrintRow(MbTable t, uint16_t a) {
  uint16_t v = 0;
  bool b = false;
  bool isBit = (t == T_COIL || t == T_DISCRETE);
  if (isBit ? !mbGetBit(t, a, b) : !mbGetReg(t, a, v)) {
    Serial.println(F("no such address"));
    return;
  }
  const char names[] = "CDHI";
  Serial.print(names[t]);
  Serial.print(a);
  Serial.print(F(" = "));
  if (isBit) Serial.println(b ? 1 : 0);
  else {
    Serial.print(v);
    Serial.print(F("  0x"));
    Serial.println(v, HEX);
  }
}

inline void mapPrint() {
  for (uint16_t a = 0; a < IR_COUNT; a++)   mapPrintRow(T_INPUT, a);
  for (uint16_t a = 0; a < HR_COUNT; a++)   mapPrintRow(T_HOLDING, a);
  for (uint16_t a = 0; a < DI_COUNT; a++)   mapPrintRow(T_DISCRETE, a);
  for (uint16_t a = 0; a < COIL_COUNT; a++) mapPrintRow(T_COIL, a);
}

#endif
