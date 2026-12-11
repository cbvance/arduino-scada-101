// p098-polling-master: GW-1 as the master of the site. It polls the
// station, the tank, and the drive in turn on one cable. It carries
// one interlock between them: tank high, pumps inhibited (IL-1). It
// keeps the list of alarms for the whole site. And it is still the
// gateway of Project 68, so a SCADA system reaches all of it.
// 101 Arduino SCADA Projects, Project 98. Board: Uno R4 WiFi.
// Units for a SCADA client: 1 the station, 2 the drive, 3 the tank,
//   255 this master (its map is at the head of site.h).
// Console: "st"; "alarms"; "ack" or "ack <number>"; "bypass 1" and
//   "bypass 0"; "trace 1", "trace 0".
// Copy bench.h, modbus.h, net.h, secrets.h, mbserver.h, mbtcp.h,
// mbrtu.h, poller.h, and site.h from lib/Bench.
#include "config.h"
#include "bench.h"
#include "modbus.h"
#include "net.h"
#include "mbrtu.h"
#include "poller.h"
#include "site.h"
#include "mbserver.h"
#include "mbtcp.h"

NetServer  server(MB_TCP_PORT);
TcpSession session;
bool       onSerial = false, trace = false, gatewayTurn = false;

// The gateway of Project 68: a SCADA system reaches units 1, 2, and 3
// through it, and GW-1 itself as unit 255. It starts a serial
// transaction only when cable is true.
void gateway(bool cable) {
  uint8_t *pdu = session.buf + MBAP;
  if (onSerial) {
    RtuResult r = rtuClientPoll(client);
    if (r == RTU_WAIT) return;
    uint16_t n;
    if (r == RTU_OK || r == RTU_EXCEPTION) {
      n = client.rawLen - 3;
      memcpy(pdu, client.reply(), n);
      gwRtuOk++;
    } else {
      pdu[0] = client.fc | 0x80;
      pdu[1] = EX_GW_TARGET;
      n = 2;
      gwRtuFail++;
    }
    if (trace) {
      Serial.print(F("unit "));  Serial.print(session.buf[6]);
      Serial.print(F("  "));     rtuPrintResult(client);
      Serial.println();
    }
    tcpReply(session, n);
    gwTcpOk++;
    client.state  = RTU_IDLE;
    onSerial      = false;
    poller.idleMs = millis();                  // the cable was just used
    return;
  }
  if (!tcpRequestReady(server, session)) return;
  uint8_t  unit = session.buf[6];
  uint16_t n    = tcpPduLen(session);
  if (unit == 255 || unit == 0) {
    tcpReply(session, mbServe(pdu, n));
    gwTcpOk++;
  } else if (unit > 247) {
    pdu[0] |= 0x80;
    pdu[1]  = EX_GW_PATH;
    tcpReply(session, 2);
    gwTcpOk++;
  } else if (cable && millis() - poller.idleMs >= poller.gapMs) {
    rtuRequest(client, unit, pdu, n);
    onSerial = true;
  }
}

// One cable, two users, taking turns, as in Project 68.
void cableStep() {
  if (onSerial) {
    gateway(false);
  } else if (poller.busy) {
    pollerStep(poller);
    gateway(false);                            // unit 255 needs no cable
  } else if (gatewayTurn) {
    gateway(true);
    gatewayTurn = false;
  } else {
    pollerStep(poller);
    gatewayTurn = true;
  }
  gwTcpDrops = session.drops;
}

bool siteCommand(char *c) {
  if (strcmp(c, "st") == 0) {
    Serial.print(netUp() ? F("network up") : F("network DOWN"));
    Serial.print(F("  tcp "));           Serial.print(gwTcpOk);
    Serial.print(F("  serial good "));   Serial.print(gwRtuOk);
    Serial.print(F("  serial failed ")); Serial.println(gwRtuFail);
    sitePrint();
    return true;
  }
  if (strcmp(c, "alarms") == 0) { alarmPrint(); return true; }
  if (strcmp(c, "ack") == 0)    { if (!alarmAck(255)) Serial.println(F("nothing to acknowledge")); return true; }
  if (strncmp(c, "ack ", 4) == 0) {
    int n = atoi(c + 4);
    if (n < 1 || n > ALARM_N || !alarmAck(n - 1)) Serial.println(F("nothing to acknowledge"));
    return true;
  }
  if (strncmp(c, "bypass ", 7) == 0) {
    gwHold[1] = atoi(c + 7) ? 1 : 0;
    Serial.println(gwHold[1] ? F("IL-1 BYPASS SET at the console") : F("IL-1 BYPASS REMOVED at the console"));
    return true;
  }
  if (strncmp(c, "trace ", 6) == 0) { trace = atoi(c + 6); return true; }
  return false;
}

Task tasks[] = { { 1000, 0, siteEverySecond } };

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  siteBegin();
  benchAppCommand = siteCommand;
  benchBegin();
  netBegin();
  server.begin();
}

void loop() {
  runTasks(tasks, 1);
  cableStep();
  pollConsole();
}
