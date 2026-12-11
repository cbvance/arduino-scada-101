// sx1276.h - the SX1276 LoRa radio (on RFM95W and similar modules),
// driven over SPI. No library. One fixed setting: 125 kHz bandwidth,
// spreading factor 7, coding rate 4/5, CRC on, a private sync word.
// Explained in Project 78.
// The antenna must be connected before anything is sent.
#ifndef SX1276_H
#define SX1276_H
#include <SPI.h>

uint8_t loraCs = 10;
const SPISettings LORA_SPI(1000000, MSBFIRST, SPI_MODE0);

inline uint8_t loraRead(uint8_t reg) {
  SPI.beginTransaction(LORA_SPI);
  digitalWrite(loraCs, LOW);
  SPI.transfer(reg & 0x7F);            // top bit clear: read
  uint8_t v = SPI.transfer(0);
  digitalWrite(loraCs, HIGH);
  SPI.endTransaction();
  return v;
}
inline void loraWrite(uint8_t reg, uint8_t v) {
  SPI.beginTransaction(LORA_SPI);
  digitalWrite(loraCs, LOW);
  SPI.transfer(reg | 0x80);            // top bit set: write
  SPI.transfer(v);
  digitalWrite(loraCs, HIGH);
  SPI.endTransaction();
}

// Operating modes, with the LoRa bit (0x80) set.
const uint8_t LORA_SLEEP = 0x80, LORA_STANDBY = 0x81, LORA_TX = 0x83, LORA_RX = 0x85;

// False if the chip does not answer with its version, 0x12.
inline bool loraBegin(uint8_t cs, uint8_t rst, uint32_t hz, uint8_t dBm) {
  loraCs = cs;
  digitalWrite(cs, HIGH);
  pinMode(cs, OUTPUT);
  pinMode(rst, OUTPUT);
  digitalWrite(rst, LOW);              // reset pulse
  delay(10);
  digitalWrite(rst, HIGH);
  delay(10);
  SPI.begin();
  if (loraRead(0x42) != 0x12) return false;
  loraWrite(0x01, LORA_SLEEP);         // LoRa mode can only be set asleep
  // Frequency register = hz x 2^19 / 32 MHz, in three bytes.
  uint32_t frf = (uint32_t)(((uint64_t)hz << 19) / 32000000UL);
  loraWrite(0x06, frf >> 16);
  loraWrite(0x07, frf >> 8);
  loraWrite(0x08, frf);
  loraWrite(0x0E, 0x00);               // transmit data starts at 0
  loraWrite(0x0F, 0x00);               // receive data starts at 0
  loraWrite(0x0C, loraRead(0x0C) | 0x03);   // receiver gain boost
  loraWrite(0x1D, 0x72);               // 125 kHz, coding rate 4/5
  loraWrite(0x1E, 0x74);               // spreading factor 7, CRC on
  loraWrite(0x26, 0x04);               // automatic gain control
  loraWrite(0x20, 0x00);               // preamble: 8 symbols
  loraWrite(0x21, 0x08);
  loraWrite(0x39, 0x12);               // sync word: private network
  if (dBm < 2)  dBm = 2;
  if (dBm > 17) dBm = 17;
  loraWrite(0x09, 0x80 | (dBm - 2));   // PA_BOOST pin, 2 to 17 dBm
  loraWrite(0x01, LORA_STANDBY);
  return true;
}

// Starts a transmission. It takes about 41 ms for 8 bytes at these
// settings. loraSent() says when it is over.
inline void loraSend(const uint8_t *data, uint8_t len) {
  loraWrite(0x01, LORA_STANDBY);
  loraWrite(0x0D, 0x00);               // pointer to the start of the buffer
  for (uint8_t i = 0; i < len; i++) loraWrite(0x00, data[i]);
  loraWrite(0x22, len);
  loraWrite(0x12, 0xFF);               // clear every flag
  loraWrite(0x01, LORA_TX);
}
inline bool loraSent() {
  if (!(loraRead(0x12) & 0x08)) return false;          // TxDone
  loraWrite(0x12, 0x08);
  return true;
}
inline void loraListen() {
  loraWrite(0x12, 0xFF);
  loraWrite(0x01, LORA_RX);            // receive until told otherwise
}

// Returns the length of a packet, 0 if none is waiting, or -1 if one
// arrived damaged (the radio's own CRC failed).
inline int loraReceive(uint8_t *buf, uint8_t max) {
  uint8_t flags = loraRead(0x12);
  if (!(flags & 0x40)) return 0;                       // RxDone
  loraWrite(0x12, flags);
  if (flags & 0x20) return -1;                         // PayloadCrcError
  uint8_t len = loraRead(0x13);
  if (len > max) len = max;
  loraWrite(0x0D, loraRead(0x10));     // where this packet starts
  for (uint8_t i = 0; i < len; i++) buf[i] = loraRead(0x00);
  return len;
}
// Of the packet just received. RSSI in dBm, for the 868 and 915 MHz
// bands. SNR in dB.
inline int loraRssi() { return (int)loraRead(0x1A) - 157; }
inline float loraSnr() { return (int8_t)loraRead(0x19) / 4.0; }

#endif
