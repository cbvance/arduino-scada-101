// mcp2515.h - the MCP2515 CAN controller, driven over SPI. No library.
// Standard 11-bit identifiers, 125 kbit/s, no filters: every frame on
// the bus is received. Explained in Project 77.
//
// Bit timing. One bit is divided into time quanta (TQ). With the
// prescaler BRP, TQ = 2 x (BRP + 1) / crystal. This file uses 16 TQ to
// a bit: 1 sync + 2 propagation + 7 phase 1 + 6 phase 2, which samples
// the bit 62.5 percent of the way through.
//   8 MHz crystal:  BRP 1, TQ 0.5 us, bit 8 us, 125 kbit/s
//   16 MHz crystal: BRP 3, TQ 0.5 us, bit 8 us, 125 kbit/s
// Read the crystal on your module. Most are marked 8.000.
#ifndef MCP2515_H
#define MCP2515_H
#include <SPI.h>

struct CanFrame {
  uint16_t id;               // 11 bits. The lower number wins the bus.
  uint8_t  len;              // 0 to 8
  uint8_t  data[8];
};

const uint8_t MCP_CANSTAT = 0x0E, MCP_CANCTRL = 0x0F, MCP_TEC = 0x1C, MCP_REC = 0x1D;
const uint8_t MCP_CNF3 = 0x28, MCP_CNF2 = 0x29, MCP_CNF1 = 0x2A;
const uint8_t MCP_CANINTE = 0x2B, MCP_CANINTF = 0x2C, MCP_EFLG = 0x2D;
const uint8_t MCP_TXB0CTRL = 0x30, MCP_RXB0CTRL = 0x60, MCP_RXB1CTRL = 0x70;
const uint8_t MCP_MODE_NORMAL = 0x00, MCP_MODE_LOOPBACK = 0x40, MCP_MODE_CONFIG = 0x80;

uint8_t mcpCs = 10;
const SPISettings MCP_SPI(1000000, MSBFIRST, SPI_MODE0);

inline uint8_t mcpRead(uint8_t reg) {
  SPI.beginTransaction(MCP_SPI);
  digitalWrite(mcpCs, LOW);
  SPI.transfer(0x03);                  // READ
  SPI.transfer(reg);
  uint8_t v = SPI.transfer(0);
  digitalWrite(mcpCs, HIGH);
  SPI.endTransaction();
  return v;
}
inline void mcpWrite(uint8_t reg, uint8_t v) {
  SPI.beginTransaction(MCP_SPI);
  digitalWrite(mcpCs, LOW);
  SPI.transfer(0x02);                  // WRITE
  SPI.transfer(reg);
  SPI.transfer(v);
  digitalWrite(mcpCs, HIGH);
  SPI.endTransaction();
}
inline void mcpModify(uint8_t reg, uint8_t mask, uint8_t v) {
  SPI.beginTransaction(MCP_SPI);
  digitalWrite(mcpCs, LOW);
  SPI.transfer(0x05);                  // BIT MODIFY
  SPI.transfer(reg);
  SPI.transfer(mask);
  SPI.transfer(v);
  digitalWrite(mcpCs, HIGH);
  SPI.endTransaction();
}
inline void mcpCommand(uint8_t c) {
  SPI.beginTransaction(MCP_SPI);
  digitalWrite(mcpCs, LOW);
  SPI.transfer(c);
  digitalWrite(mcpCs, HIGH);
  SPI.endTransaction();
}

// False if the chip does not answer: wiring, or no power.
inline bool mcpBegin(uint8_t cs, uint8_t crystalMHz, bool loopback) {
  mcpCs = cs;
  digitalWrite(cs, HIGH);
  pinMode(cs, OUTPUT);
  SPI.begin();
  mcpCommand(0xC0);                    // RESET: leaves it in config mode
  delay(10);
  if ((mcpRead(MCP_CANSTAT) & 0xE0) != MCP_MODE_CONFIG) return false;
  mcpWrite(MCP_CNF1, crystalMHz == 16 ? 0x03 : 0x01);   // SJW 1, BRP
  mcpWrite(MCP_CNF2, 0xB1);            // phase 1 = 7 TQ, propagation = 2 TQ
  mcpWrite(MCP_CNF3, 0x85);            // phase 2 = 6 TQ
  mcpWrite(MCP_RXB0CTRL, 0x60);        // accept every frame
  mcpWrite(MCP_RXB1CTRL, 0x60);
  mcpWrite(MCP_CANINTE, 0x00);         // polled, no interrupt pin
  mcpWrite(MCP_CANINTF, 0x00);
  uint8_t mode = loopback ? MCP_MODE_LOOPBACK : MCP_MODE_NORMAL;
  mcpModify(MCP_CANCTRL, 0xE0, mode);
  delay(2);
  return (mcpRead(MCP_CANSTAT) & 0xE0) == mode;
}

// Queues one frame. False if the last one has still not gone: nobody
// acknowledged it, or the bus is busy.
inline bool mcpSend(const CanFrame &f) {
  if (mcpRead(MCP_TXB0CTRL) & 0x08) return false;      // TXREQ still set
  mcpWrite(0x31, f.id >> 3);                           // identifier, high
  mcpWrite(0x32, (f.id & 0x07) << 5);                  // identifier, low
  mcpWrite(0x35, f.len & 0x0F);                        // data length
  for (uint8_t i = 0; i < f.len && i < 8; i++) mcpWrite(0x36 + i, f.data[i]);
  mcpCommand(0x81);                                    // request to send
  return true;
}
// Gives up on a frame that is stuck in the buffer.
inline void mcpAbort() {
  mcpModify(MCP_TXB0CTRL, 0x08, 0x00);
}

inline void mcpReadBuffer(uint8_t base, CanFrame &f) {
  f.id  = ((uint16_t)mcpRead(base + 1) << 3) | (mcpRead(base + 2) >> 5);
  f.len = mcpRead(base + 5) & 0x0F;
  if (f.len > 8) f.len = 8;
  for (uint8_t i = 0; i < f.len; i++) f.data[i] = mcpRead(base + 6 + i);
}
// True with a frame, if one is waiting.
inline bool mcpReceive(CanFrame &f) {
  uint8_t flags = mcpRead(MCP_CANINTF);
  if (flags & 0x01) {
    mcpReadBuffer(MCP_RXB0CTRL, f);
    mcpModify(MCP_CANINTF, 0x01, 0x00);
    return true;
  }
  if (flags & 0x02) {
    mcpReadBuffer(MCP_RXB1CTRL, f);
    mcpModify(MCP_CANINTF, 0x02, 0x00);
    return true;
  }
  return false;
}

// The controller's own account of the bus. The error counters rise
// by 8 on a fault and fall by 1 on a success. Above 127 the node is
// "error passive". At 256 it is "bus off" and stops sending.
inline void mcpPrintHealth() {
  uint8_t e = mcpRead(MCP_EFLG);
  Serial.print(F("TEC "));     Serial.print(mcpRead(MCP_TEC));
  Serial.print(F("  REC "));   Serial.print(mcpRead(MCP_REC));
  Serial.print(F("  state "));
  if (e & 0x20)      Serial.println(F("BUS OFF"));
  else if (e & 0x18) Serial.println(F("ERROR PASSIVE"));
  else               Serial.println(F("error active (normal)"));
}

#endif
