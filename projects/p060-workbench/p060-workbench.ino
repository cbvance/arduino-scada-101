// p060-workbench: one Modbus request at a time, typed at the console,
// with every byte shown in both directions. The tool for learning the
// function codes, and for the first hour with any new device.
// 101 Arduino SCADA Projects, Project 60. Board: Uno R4 WiFi.
// Console (numbers are decimal; addresses start at 0):
//   r <id> <function 1-4> <address> <count>     read
//   c <id> <address> <0|1>                      write one coil (05)
//   w <id> <address> <value>                    write one register (06)
//   b <id> <address> <count> <bits>             write coils (15)
//   m <id> <address> <v1> [v2] [v3] [v4]        write registers (16)
//   f <id> <function 3|4> <address>             two registers as a
//                                               32-bit value (Project 62)
// Copy bench.h, modbus.h, and mbrtu.h from lib/Bench.
#include "config.h"
#include "bench.h"
#include "modbus.h"
#include "mbrtu.h"

RtuPort   port;
RtuClient client = { &port, 500, RTU_IDLE };
bool      as32 = false;

void send(uint8_t id, const uint8_t *pdu, uint16_t n) {
  rtuRequest(client, id, pdu, n);
  Serial.print(F("TX "));
  mbHex(port.buf, n + 3);                      // address + PDU + CRC
  Serial.println();
}

// The four ways two registers are turned into 32 bits.
void show32(uint16_t first, uint16_t second) {
  uint8_t a = first >> 8, b = first & 0xFF, c = second >> 8, d = second & 0xFF;
  Serial.print(F("  ABCD high word first      float "));
  Serial.print(mbFloat(first, second), 3);
  Serial.print(F("  integer "));
  Serial.println(mbU32(first, second));
  Serial.print(F("  CDAB low word first       float "));
  Serial.print(mbFloat(second, first), 3);
  Serial.print(F("  integer "));
  Serial.println(mbU32(second, first));
  uint16_t ba = (uint16_t)b << 8 | a, dc = (uint16_t)d << 8 | c;
  Serial.print(F("  BADC bytes swapped        float "));
  Serial.println(mbFloat(ba, dc), 3);
  Serial.print(F("  DCBA all reversed         float "));
  Serial.println(mbFloat(dc, ba), 3);
}

void finish() {
  RtuResult r = rtuClientPoll(client);
  if (r == RTU_WAIT || r == RTU_IDLE) return;
  if (client.rawLen) {
    Serial.print(F("RX "));
    mbHex(port.buf, client.rawLen);
    Serial.println();
  }
  rtuPrintResult(client);
  Serial.print(F("  "));
  Serial.print(client.tookMs);
  Serial.println(F(" ms"));
  uint8_t *p = client.reply();
  if (r == RTU_OK && client.id != 0 && (client.fc == 3 || client.fc == 4)) {
    uint8_t count = p[1] / 2;
    if (as32 && count == 2) {
      show32(be16(p + 2), be16(p + 4));
    } else {
      for (uint8_t i = 0; i < count; i++) {
        Serial.print(be16(p + 2 + 2 * i));
        Serial.print(' ');
      }
      Serial.println();
    }
  } else if (r == RTU_OK && client.id != 0 && client.fc <= 2) {
    for (uint8_t i = 0; i < p[1] * 8; i++) Serial.print((p[2 + i / 8] >> (i % 8)) & 1);
    Serial.println(F("  (first address on the left)"));
  }
  client.state = RTU_IDLE;
  Serial.print(F("> "));
}

bool appCommand(char *cmd) {
  unsigned id = 0, a = 0, b = 0, c = 0, d = 0, e = 0;
  uint8_t  pdu[16];
  if (client.state == RTU_WAIT) return true;   // one at a time
  as32 = false;
  if (sscanf(cmd, "r %u %u %u %u", &id, &a, &b, &c) == 4) {
    send(id, pdu, mbReadReq(pdu, a, b, c));
  } else if (sscanf(cmd, "f %u %u %u", &id, &a, &b) == 3) {
    as32 = true;
    send(id, pdu, mbReadReq(pdu, a, b, 2));
  } else if (sscanf(cmd, "c %u %u %u", &id, &a, &b) == 3) {
    send(id, pdu, mbWriteCoilReq(pdu, a, b != 0));
  } else if (sscanf(cmd, "w %u %u %u", &id, &a, &b) == 3) {
    send(id, pdu, mbWriteRegReq(pdu, a, b));
  } else if (sscanf(cmd, "b %u %u %u %u", &id, &a, &b, &c) == 4 && b >= 1 && b <= 8) {
    pdu[0] = FC_WRITE_COILS;
    put16(pdu + 1, a);
    put16(pdu + 3, b);
    pdu[5] = 1;                                // one byte holds up to 8
    pdu[6] = c;
    send(id, pdu, 7);
  } else {
    int n = sscanf(cmd, "m %u %u %u %u %u %u", &id, &a, &b, &c, &d, &e);
    if (n < 3) return false;
    uint16_t v[4] = { (uint16_t)b, (uint16_t)c, (uint16_t)d, (uint16_t)e };
    send(id, pdu, mbWriteRegsReq(pdu, a, n - 2, v));
  }
  return true;
}

void setup() {
  Serial1.begin(MB_BAUD);
  rtuBegin(port, Serial1, RS485_DE, MB_BAUD);
  benchAppCommand = appCommand;
  benchBegin();
}

void loop() {
  finish();
  pollConsole();
}
