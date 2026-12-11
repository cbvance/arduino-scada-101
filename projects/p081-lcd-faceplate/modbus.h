// modbus.h - the parts of Modbus that every device needs, client or
// server, serial or TCP: the numbers, the CRC, and the byte order.
// 101 Arduino SCADA Projects, Part VI. No library is used. The frames
// are built and checked here so that every byte can be explained.
//
// Sizes. A small board serves at most MB_MAX_REGS registers in one
// request. Set MB_MAX_REGS to 125 in config.h on a board with memory
// to spare (a client, a gateway). The default suits an Uno R3.
#ifndef MODBUS_H
#define MODBUS_H
#include <Arduino.h>

#ifndef MB_MAX_REGS
#define MB_MAX_REGS 32
#endif
#if MB_MAX_REGS >= 125
  #define MB_MAX_BITS  2000
  #define MB_MAX_WRITE 123
  #define MB_PDU_MAX   253
#else
  #define MB_MAX_BITS  64
  #define MB_MAX_WRITE MB_MAX_REGS
  #define MB_PDU_MAX   (6 + 2 * MB_MAX_REGS)
#endif
#define MB_ADU_MAX (MB_PDU_MAX + 3)      // address + PDU + CRC

// Function codes used in this book.
const uint8_t FC_READ_COILS    = 1;
const uint8_t FC_READ_DISCRETE = 2;
const uint8_t FC_READ_HOLDING  = 3;
const uint8_t FC_READ_INPUT    = 4;
const uint8_t FC_WRITE_COIL    = 5;
const uint8_t FC_WRITE_REG     = 6;
const uint8_t FC_WRITE_COILS   = 15;
const uint8_t FC_WRITE_REGS    = 16;

// Exception codes.
const uint8_t EX_NONE      = 0;
const uint8_t EX_FUNCTION  = 1;    // illegal function
const uint8_t EX_ADDRESS   = 2;    // illegal data address
const uint8_t EX_VALUE     = 3;    // illegal data value
const uint8_t EX_FAILURE   = 4;    // server device failure
const uint8_t EX_GW_PATH   = 10;   // gateway path unavailable
const uint8_t EX_GW_TARGET = 11;   // gateway target failed to respond

// The four tables of the data model.
enum MbTable : uint8_t { T_COIL, T_DISCRETE, T_HOLDING, T_INPUT };

// CRC-16 as Modbus RTU uses it: polynomial 0xA001 (reflected), start
// value 0xFFFF. It is sent low byte first.
inline uint16_t mbCrc(const uint8_t *p, uint16_t n) {
  uint16_t crc = 0xFFFF;
  while (n--) {
    crc ^= *p++;
    for (uint8_t i = 0; i < 8; i++) {
      crc = (crc & 1) ? (crc >> 1) ^ 0xA001 : crc >> 1;
    }
  }
  return crc;
}

// Everything else in a frame is sent high byte first.
inline uint16_t be16(const uint8_t *p) {
  return ((uint16_t)p[0] << 8) | p[1];
}
inline void put16(uint8_t *p, uint16_t v) {
  p[0] = v >> 8;
  p[1] = v & 0xFF;
}

// 32-bit values take two registers. This book sends the high word
// first. Project 62 shows what happens when two devices disagree.
inline uint32_t mbU32(uint16_t hi, uint16_t lo) {
  return ((uint32_t)hi << 16) | lo;
}
inline float mbFloat(uint16_t hi, uint16_t lo) {
  uint32_t u = mbU32(hi, lo);
  float f;
  memcpy(&f, &u, 4);
  return f;
}
inline uint32_t mbFloatBits(float f) {
  uint32_t u;
  memcpy(&u, &f, 4);
  return u;
}

// ---------------------------------------------------- request builders
// Each writes a request PDU into pdu and returns its length.
inline uint16_t mbReadReq(uint8_t *pdu, uint8_t fc, uint16_t addr, uint16_t qty) {
  pdu[0] = fc;
  put16(pdu + 1, addr);
  put16(pdu + 3, qty);
  return 5;
}
inline uint16_t mbWriteCoilReq(uint8_t *pdu, uint16_t addr, bool on) {
  pdu[0] = FC_WRITE_COIL;
  put16(pdu + 1, addr);
  put16(pdu + 3, on ? 0xFF00 : 0x0000);
  return 5;
}
inline uint16_t mbWriteRegReq(uint8_t *pdu, uint16_t addr, uint16_t value) {
  pdu[0] = FC_WRITE_REG;
  put16(pdu + 1, addr);
  put16(pdu + 3, value);
  return 5;
}
inline uint16_t mbWriteRegsReq(uint8_t *pdu, uint16_t addr, uint8_t qty,
                               const uint16_t *v) {
  pdu[0] = FC_WRITE_REGS;
  put16(pdu + 1, addr);
  put16(pdu + 3, qty);
  pdu[5] = qty * 2;
  for (uint8_t i = 0; i < qty; i++) put16(pdu + 6 + 2 * i, v[i]);
  return 6 + 2 * qty;
}

// ------------------------------------------------------------ printing
inline void mbHex(const uint8_t *p, uint16_t n) {
  for (uint16_t i = 0; i < n; i++) {
    if (p[i] < 16) Serial.print('0');
    Serial.print(p[i], HEX);
    Serial.print(' ');
  }
}

inline void mbPrintException(uint8_t e) {
  switch (e) {
    case EX_FUNCTION:  Serial.print(F("01 ILLEGAL FUNCTION"));     break;
    case EX_ADDRESS:   Serial.print(F("02 ILLEGAL DATA ADDRESS")); break;
    case EX_VALUE:     Serial.print(F("03 ILLEGAL DATA VALUE"));   break;
    case EX_FAILURE:   Serial.print(F("04 SERVER FAILURE"));       break;
    case EX_GW_PATH:   Serial.print(F("0A GATEWAY PATH"));         break;
    case EX_GW_TARGET: Serial.print(F("0B GATEWAY TARGET"));       break;
    default:           Serial.print(F("exception ")); Serial.print(e);
  }
}

#endif
