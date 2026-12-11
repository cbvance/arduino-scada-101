// p065-tcp-client: a Modbus TCP client. Once a second it reads the
// input registers of the Uno R4 WiFi over the network and prints
// them. It keeps one connection open and opens it again if it drops.
// 101 Arduino SCADA Projects, Project 65. Board: ESP32.
// The server runs p064-tcp-server. Set SERVER_IP in config.h.
// Console: "st"; "led 1" and "led 0" write coil 0 of the server.
// Copy bench.h, modbus.h, net.h, secrets.h, and mbtcp.h from
// lib/Bench.
#include "config.h"
#include "bench.h"
#include "modbus.h"
#include "net.h"
#include "mbtcp.h"

TcpClient client;
uint16_t  ir[11];
uint32_t  lastPoll = 0, good = 0, bad = 0;
int8_t    ledWrite = -1;               // a write waiting its turn
uint32_t  holdOff = 0;

void show() {
  Serial.print(F("device "));      Serial.print(ir[0]);
  Serial.print(F("  hb "));        Serial.print(ir[3]);
  Serial.print(F("  up "));        Serial.print(mbU32(ir[4], ir[5]));
  Serial.print(F(" s  signal "));  Serial.print((int16_t)ir[6]);
  Serial.print(F(" dBm  in "));    Serial.print(client.tookMs);
  Serial.println(F(" ms"));
}

void poll() {
  TcpResult r = tcpClientPoll(client);
  if (r == TCP_WAIT) return;
  if (r != TCP_IDLE) {
    if (r == TCP_OK && client.fc == FC_READ_INPUT) {
      for (uint8_t i = 0; i < 11; i++) ir[i] = be16(client.reply() + 2 + 2 * i);
      good++;
      show();
    } else if (r == TCP_OK) {
      Serial.println(F("written"));
    } else {
      bad++;
      tcpPrintResult(client);
      Serial.println();
      // A server that is not there costs seconds per try. Try less.
      if (r == TCP_NO_CONNECTION) holdOff = millis() + 5000;
    }
    client.state = TCP_IDLE;
  }
  if ((int32_t)(millis() - holdOff) < 0) return;
  uint8_t pdu[5];
  if (ledWrite >= 0) {
    tcpRequest(client, SERVER_UNIT, pdu, mbWriteCoilReq(pdu, 0, ledWrite));
    ledWrite = -1;
  } else if (millis() - lastPoll >= 1000) {
    lastPoll = millis();
    tcpRequest(client, SERVER_UNIT, pdu, mbReadReq(pdu, FC_READ_INPUT, 0, 11));
  }
}

bool appCommand(char *cmd) {
  if (strcmp(cmd, "st") == 0) {
    Serial.print(F("good "));         Serial.print(good);
    Serial.print(F("  bad "));        Serial.print(bad);
    Serial.print(F("  connections ")); Serial.println(client.connects);
    return true;
  }
  if (strncmp(cmd, "led ", 4) == 0) { ledWrite = atoi(cmd + 4) ? 1 : 0; return true; }
  return false;
}

void setup() {
  benchAppCommand = appCommand;
  benchBegin();
  netBegin();
  client.ip        = IPAddress(SERVER_IP);
  client.timeoutMs = 1000;
  client.state     = TCP_IDLE;
}

void loop() {
  poll();
  pollConsole();
}
