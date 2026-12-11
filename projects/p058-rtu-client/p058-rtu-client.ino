// p058-rtu-client: a Modbus RTU client. Once a second it reads the
// 30 input registers of the station in one request and prints what
// they mean. It never waits for the answer.
// 101 Arduino SCADA Projects, Project 58. Board: Uno R4 WiFi.
// Wiring: as Project 55. The station runs p057-rtu-server.
// Console: "st" counters; "raw 1" also print every frame, "raw 0".
// Copy bench.h, modbus.h, and mbrtu.h from lib/Bench.
#include "config.h"
#include "bench.h"
#include "modbus.h"
#include "mbrtu.h"

const uint8_t STATION = 1;
RtuPort   port;
RtuClient client = { &port, 300, RTU_IDLE };
uint16_t  ir[30];
bool      raw = false;
uint32_t  lastPoll = 0, good = 0, bad = 0;
uint16_t  slowest = 0;

void show() {
  Serial.print(F("hb "));         Serial.print(ir[3]);
  Serial.print(F("  LT_100 "));   Serial.print((int16_t)ir[6] / 100.0, 2);
  Serial.print(F(" ft q"));       Serial.print(ir[7]);
  Serial.print(F("  FT_100 "));   Serial.print((int16_t)ir[8] / 10.0, 1);
  Serial.print(F(" gpm q"));      Serial.print(ir[9]);
  Serial.print(F("  P101 "));     Serial.print(ir[10]);
  Serial.print(F("  P102 "));     Serial.print(ir[12]);
  Serial.print(F("  status 0x")); Serial.print(ir[4], HEX);
  Serial.print(F("  alarms 0x")); Serial.println(ir[5], HEX);
}

void poll() {
  RtuResult r = rtuClientPoll(client);
  if (r == RTU_WAIT) return;
  if (r != RTU_IDLE) {                         // a transaction just ended
    if (raw) {
      Serial.print(F("RX "));
      mbHex(port.buf, client.rawLen);
      Serial.println();
    }
    if (r == RTU_OK && client.reply()[1] == 60) {
      for (uint8_t i = 0; i < 30; i++) ir[i] = be16(client.reply() + 2 + 2 * i);
      good++;
      if (client.tookMs > slowest) slowest = client.tookMs;
      show();
    } else {
      bad++;
      rtuPrintResult(client);
      Serial.println();
    }
    client.state = RTU_IDLE;
  }
  if (millis() - lastPoll >= 1000) {
    lastPoll = millis();
    uint8_t pdu[5];
    mbReadReq(pdu, FC_READ_INPUT, 0, 30);
    rtuRequest(client, STATION, pdu, 5);
    if (raw) {
      Serial.print(F("TX "));
      mbHex(port.buf, 8);
      Serial.println();
    }
  }
}

bool appCommand(char *cmd) {
  if (strcmp(cmd, "st") == 0) {
    Serial.print(F("good "));          Serial.print(good);
    Serial.print(F("  bad "));         Serial.print(bad);
    Serial.print(F("  slowest ms "));  Serial.println(slowest);
    return true;
  }
  if (strncmp(cmd, "raw ", 4) == 0) { raw = atoi(cmd + 4); return true; }
  return false;
}

void setup() {
  Serial1.begin(MB_BAUD);
  rtuBegin(port, Serial1, RS485_DE, MB_BAUD);
  benchAppCommand = appCommand;
  benchBegin();
}

void loop() {
  poll();
  pollConsole();
}
