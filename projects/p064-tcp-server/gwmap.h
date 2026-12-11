// gwmap.h - the register map of the Uno R4 WiFi itself: Pecan Flat
// GW-1. Used by the TCP server of Project 64 and, as unit 255, by the
// gateway of Projects 66 and 68. Include after modbus.h and net.h,
// before mbserver.h is used.
//
// INPUT REGISTERS
//   0 device type, 1100     1 firmware, 100 = 1.00    2 map version, 1
//   3 heartbeat, counts seconds
//   4-5 up time, seconds, 32-bit unsigned, high word first
//   6 WiFi signal, dBm, signed (0 on wired Ethernet)
//   7 TCP requests answered     8 TCP connections dropped
//   9 serial requests answered 10 serial requests that failed
// HOLDING REGISTERS
//   0 SCADA heartbeat (Project 68)   1 to 3 free for tests
// DISCRETE INPUTS   0 network up
// COILS             0 the lamp on the board
#ifndef GWMAP_H
#define GWMAP_H

const uint16_t GW_IR = 11, GW_HR = 4;
uint16_t gwHold[GW_HR] = { 0, 0, 0, 0 };
uint16_t gwHeartbeat = 0;
uint16_t gwTcpOk = 0, gwTcpDrops = 0, gwRtuOk = 0, gwRtuFail = 0;
bool     gwLamp = false;

inline void gwEverySecond() {          // call from a 1000 ms task
  gwHeartbeat++;
}

bool mbGetReg(MbTable t, uint16_t a, uint16_t &v) {
  if (t == T_HOLDING) {
    if (a >= GW_HR) return false;
    v = gwHold[a];
    return true;
  }
  if (t != T_INPUT || a >= GW_IR) return false;
  uint32_t up = millis() / 1000;
  switch (a) {
    case 0:  v = 1100;         break;
    case 1:  v = 100;          break;
    case 2:  v = 1;            break;
    case 3:  v = gwHeartbeat;  break;
    case 4:  v = up >> 16;     break;
    case 5:  v = up & 0xFFFF;  break;
#if defined(NET_ETHERNET)
    case 6:  v = 0;            break;
#else
    case 6:  v = (uint16_t)(int16_t)WiFi.RSSI(); break;
#endif
    case 7:  v = gwTcpOk;      break;
    case 8:  v = gwTcpDrops;   break;
    case 9:  v = gwRtuOk;      break;
    default: v = gwRtuFail;    break;
  }
  return true;
}

bool mbGetBit(MbTable t, uint16_t a, bool &v) {
  if (a != 0) return false;
  v = (t == T_COIL) ? gwLamp : netUp();
  return true;
}

void    mbBeginWrite() { }
uint8_t mbSetReg(uint16_t a, uint16_t v) {
  if (a >= GW_HR) return EX_ADDRESS;
  gwHold[a] = v;
  return EX_NONE;
}
uint8_t mbSetCoil(uint16_t a, bool v) {
  if (a != 0) return EX_ADDRESS;
  gwLamp = v;
  digitalWrite(LED_BUILTIN, v);
  return EX_NONE;
}
uint8_t mbCommit() { return EX_NONE; }

#endif
