// p066-gateway: a Modbus TCP to RTU gateway. A request arrives on the
// network, the unit number in it picks a device on the RS-485 cable,
// and the answer goes back the way the request came.
// 101 Arduino SCADA Projects, Project 66. Board: Uno R4 WiFi.
// Units: 1 the station, 2 the drive, 1 to 247 anything on the cable.
//   255 and 0 are the gateway itself (gwmap.h).
// Wiring: RS-485 as Project 55. Network as Project 64.
// Console: "st"; "trace 1" print each transaction, "trace 0".
// Copy bench.h, modbus.h, net.h, secrets.h, gwmap.h, mbserver.h,
// mbtcp.h, and mbrtu.h from lib/Bench.
#include "config.h"
#include "bench.h"
#include "modbus.h"
#include "net.h"
#include "gwmap.h"
#include "mbserver.h"
#include "mbtcp.h"
#include "mbrtu.h"

NetServer  server(MB_TCP_PORT);
TcpSession session;
RtuPort    port;
RtuClient  client = { &port, 300, RTU_IDLE };
bool       onSerial = false, trace = false;
uint32_t   busFreeMs = 0;

void note(uint8_t unit, const __FlashStringHelper *how) {
  if (!trace) return;
  Serial.print(F("unit "));  Serial.print(unit);
  Serial.print(F("  fn "));  Serial.print(session.buf[MBAP] & 0x7F);
  Serial.print(F("  "));     Serial.println(how);
}

void gateway() {
  uint8_t *pdu = session.buf + MBAP;
  if (onSerial) {                              // waiting for the cable
    RtuResult r = rtuClientPoll(client);
    if (r == RTU_WAIT) return;
    uint16_t n;
    if (r == RTU_OK || r == RTU_EXCEPTION) {   // pass the answer through
      n = client.rawLen - 3;
      memcpy(pdu, client.reply(), n);
      gwRtuOk++;
      note(session.buf[6], r == RTU_OK ? F("answered") : F("refused by the device"));
    } else {                                   // no usable answer
      pdu[0] = client.fc | 0x80;
      pdu[1] = EX_GW_TARGET;
      n = 2;
      gwRtuFail++;
      note(session.buf[6], F("NO ANSWER: exception 0B"));
    }
    tcpReply(session, n);
    gwTcpOk++;
    client.state = RTU_IDLE;
    onSerial  = false;
    busFreeMs = millis();
    return;
  }
  if (!tcpRequestReady(server, session)) return;
  uint8_t  unit = session.buf[6];
  uint16_t n    = tcpPduLen(session);
  if (unit == 255 || unit == 0) {              // the gateway itself
    tcpReply(session, mbServe(pdu, n));
    gwTcpOk++;
  } else if (unit > 247) {                     // not a serial address
    pdu[0] |= 0x80;
    pdu[1]  = EX_GW_PATH;
    tcpReply(session, 2);
    gwTcpOk++;
  } else if (millis() - busFreeMs >= 5) {      // let the cable go quiet
    rtuRequest(client, unit, pdu, n);
    onSerial = true;
  }
}

Task tasks[] = { { 1000, 0, gwEverySecond } };

bool appCommand(char *cmd) {
  if (strcmp(cmd, "st") == 0) {
    Serial.print(netUp() ? F("network up") : F("network DOWN"));
    Serial.print(F("  tcp "));           Serial.print(gwTcpOk);
    Serial.print(F("  serial good "));   Serial.print(gwRtuOk);
    Serial.print(F("  serial failed ")); Serial.println(gwRtuFail);
    return true;
  }
  if (strncmp(cmd, "trace ", 6) == 0) { trace = atoi(cmd + 6); return true; }
  return false;
}

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  Serial1.begin(MB_BAUD);
  rtuBegin(port, Serial1, RS485_DE, MB_BAUD);
  benchAppCommand = appCommand;
  benchBegin();
  netBegin();
  server.begin();
}

void loop() {
  runTasks(tasks, 1);
  gateway();
  gwTcpDrops = session.drops;
  pollConsole();
}
