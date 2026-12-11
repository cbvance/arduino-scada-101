// p064-tcp-server: a Modbus TCP server on port 502. The requests are
// the ones Part VI has used all along; only the envelope is new.
// 101 Arduino SCADA Projects, Project 64. Board: Uno R4 WiFi.
// The map is in gwmap.h. No RS-485 wiring is used in this project.
// Before the first upload: copy secrets.example.h to secrets.h and
// put your network name and password in it.
// Test from the PC with tools/mbtcp.py.
// Console: "st".
// Copy bench.h, modbus.h, net.h, secrets.h, gwmap.h, mbserver.h, and
// mbtcp.h from lib/Bench.
#include "config.h"
#include "bench.h"
#include "modbus.h"
#include "net.h"
#include "gwmap.h"
#include "mbserver.h"
#include "mbtcp.h"

NetServer  server(MB_TCP_PORT);
TcpSession session;

void serve() {
  if (!tcpRequestReady(server, session)) return;
  // The unit byte is ignored: there is one device at this address.
  uint16_t n = mbServe(session.buf + MBAP, tcpPduLen(session));
  tcpReply(session, n);
  gwTcpOk++;
}

Task tasks[] = { { 1000, 0, gwEverySecond } };

bool appCommand(char *cmd) {
  if (strcmp(cmd, "st") == 0) {
    Serial.print(netUp() ? F("network up") : F("network DOWN"));
    Serial.print(F("  requests "));  Serial.print(gwTcpOk);
    Serial.print(F("  dropped "));   Serial.println(session.drops);
    return true;
  }
  return false;
}

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  benchAppCommand = appCommand;
  benchBegin();
  netBegin();
  server.begin();
}

void loop() {
  runTasks(tasks, 1);
  serve();
  gwTcpDrops = session.drops;
  pollConsole();
}
