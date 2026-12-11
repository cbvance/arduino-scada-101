// tankmap.h - the Modbus register map of Pecan Flat RTU-2, and the
// six functions that mbserver.h calls to reach it. Printed in
// Appendix A of the book. Include after tank.h and modbus.h.
// The first six input registers mean the same as the station's, so
// a client can find out what it is talking to before it trusts the
// rest.
//
// INPUT REGISTERS  (function 04, read only)
//   0  device type, 1002          1  firmware, 100 = 1.00
//   2  map version, 1             3  heartbeat, counts seconds
//   4  status word                5  alarm word
//   6  LT_200 level, ft x 100     7  LT_200 quality (192, 64, 0)
//   8-9  LT_200 level, ft, float, high word first
//  10  LT_200 signal, mV         11  watchdog resets since power on
// HOLDING REGISTERS  (functions 03, 06, 16)
//   0  LAH_200 limit, ft x 100    1  LAL_200 limit, ft x 100
// DISCRETE INPUTS  (function 02)
//   0 LSHH_200 high-high float    1 XA_200 tank alarm
// Status word: bit 0 LSHH_200, bit 1 LT_200 not good.
// Alarm word:  bit 0 LAH_200, bit 1 LSHH_200, bit 2 LAL_200,
//              bit 3 LT_200 bad.
#ifndef TANKMAP_H
#define TANKMAP_H

const uint16_t TANK_DEVICE = 1002, TANK_FW = 100, TANK_MAP = 1;
const uint16_t IR_COUNT = 12, HR_COUNT = 2, DI_COUNT = 2;

inline uint16_t mapStatus() {
  uint16_t w = 0;
  if (DI[I_LSHH].state)          w |= 1 << 0;
  if (lt200.quality != Q_GOOD)   w |= 1 << 1;
  return w;
}
inline uint16_t mapAlarms() {
  uint16_t w = 0;
  if (lah200.active)             w |= 1 << 0;
  if (DI[I_LSHH].state)          w |= 1 << 1;
  if (lal200.active)             w |= 1 << 2;
  if (lt200.quality == Q_BAD)    w |= 1 << 3;
  return w;
}
inline uint16_t mapHolding(uint8_t a) {
  return (uint16_t)((a == 0 ? lah200.limit : lal200.limit) * 100.0 + 0.5);
}

uint8_t tankBites();                   // the sketch supplies it

bool mbGetReg(MbTable t, uint16_t a, uint16_t &v) {
  if (t == T_HOLDING) {
    if (a >= HR_COUNT) return false;
    v = mapHolding(a);
    return true;
  }
  if (t != T_INPUT || a >= IR_COUNT) return false;
  uint32_t f = mbFloatBits(lt200.value);
  switch (a) {
    case 0:  v = TANK_DEVICE;  break;
    case 1:  v = TANK_FW;      break;
    case 2:  v = TANK_MAP;     break;
    case 3:  v = heartbeat;    break;
    case 4:  v = mapStatus();  break;
    case 5:  v = mapAlarms();  break;
    case 6:  v = (uint16_t)(int16_t)(lt200.value * 100.0 + 0.5); break;
    case 7:  v = lt200.quality; break;
    case 8:  v = f >> 16;       break;
    case 9:  v = f & 0xFFFF;    break;
    case 10: v = (uint16_t)(lt200.in * 1000.0 + 0.5); break;
    default: v = tankBites();   break;
  }
  return true;
}

bool mbGetBit(MbTable t, uint16_t a, bool &v) {
  if (t != T_DISCRETE || a >= DI_COUNT) return false;
  v = (a == 0) ? DI[I_LSHH].state : !tankHealthy();
  return true;
}

// Staged, checked together, applied together, as at the station.
uint16_t stageReg[HR_COUNT];
void mbBeginWrite() {
  for (uint8_t i = 0; i < HR_COUNT; i++) stageReg[i] = mapHolding(i);
}
uint8_t mbSetReg(uint16_t a, uint16_t v) {
  if (a >= HR_COUNT) return EX_ADDRESS;
  stageReg[a] = v;
  return EX_NONE;
}
uint8_t mbSetCoil(uint16_t a, bool v) { return EX_ADDRESS; }   // it has none
uint8_t mbCommit() {
  // Inside the 25 ft span, and the low limit 2 ft or more under the high.
  if (stageReg[0] > 2500 || stageReg[1] + 200 > stageReg[0]) return EX_VALUE;
  lah200.limit = stageReg[0] / 100.0;
  lal200.limit = stageReg[1] / 100.0;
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
  for (uint16_t a = 0; a < IR_COUNT; a++) mapPrintRow(T_INPUT, a);
  for (uint16_t a = 0; a < HR_COUNT; a++) mapPrintRow(T_HOLDING, a);
  for (uint16_t a = 0; a < DI_COUNT; a++) mapPrintRow(T_DISCRETE, a);
}

#endif
