// p062-word-order: a device that serves the same two numbers in every
// byte order found in the field, so that the orders can be learned
// against known answers. The numbers are 123.456 (a float) and
// 100000 (a 32-bit integer).
// 101 Arduino SCADA Projects, Project 62. Board: Nano (or Uno R3), in
// place of the drive for this project. Address 3.
// INPUT REGISTERS
//   0-1   123.456  high word first, high byte first   "ABCD"
//   2-3   123.456  low word first                     "CDAB"
//   4-5   123.456  bytes swapped in each word         "BADC"
//   6-7   123.456  low word first, bytes swapped      "DCBA"
//   8-9   100000   high word first
//  10-11  100000   low word first
//  12     1234     the float times 10, as an integer
// Read them with the "f" command of p060-workbench.
// Copy bench.h, modbus.h, mbserver.h, and mbrtu.h from lib/Bench.
#include <SoftwareSerial.h>
#include "config.h"
#include "bench.h"
#include "modbus.h"
#include "mbserver.h"
#include "mbrtu.h"

SoftwareSerial rs485(RS485_RX, RS485_TX);
RtuPort port;

const float    VALUE_F = 123.456;
const uint32_t VALUE_I = 100000UL;

inline uint16_t swapBytes(uint16_t w) { return (w << 8) | (w >> 8); }

bool mbGetReg(MbTable t, uint16_t a, uint16_t &v) {
  if (t != T_INPUT || a > 12) return false;
  uint32_t f = mbFloatBits(VALUE_F);
  uint16_t hi = f >> 16, lo = f & 0xFFFF;
  switch (a) {
    case 0:  v = hi;              break;
    case 1:  v = lo;              break;
    case 2:  v = lo;              break;
    case 3:  v = hi;              break;
    case 4:  v = swapBytes(hi);   break;
    case 5:  v = swapBytes(lo);   break;
    case 6:  v = swapBytes(lo);   break;
    case 7:  v = swapBytes(hi);   break;
    case 8:  v = VALUE_I >> 16;   break;
    case 9:  v = VALUE_I & 0xFFFF; break;
    case 10: v = VALUE_I & 0xFFFF; break;
    case 11: v = VALUE_I >> 16;   break;
    default: v = 1234;            break;
  }
  return true;
}
bool    mbGetBit(MbTable, uint16_t, bool &) { return false; }
void    mbBeginWrite() { }
uint8_t mbSetCoil(uint16_t, bool)    { return EX_ADDRESS; }
uint8_t mbSetReg(uint16_t, uint16_t) { return EX_ADDRESS; }
uint8_t mbCommit() { return EX_NONE; }

void setup() {
  rs485.begin(MB_BAUD);
  rtuBegin(port, rs485, RS485_DE, MB_BAUD);
  benchBegin();
}

void loop() {
  rtuServerPoll(port, MB_ID);
  pollConsole();
}
