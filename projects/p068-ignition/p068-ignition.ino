// p068-ignition: the gateway of Project 66 and the client of Project
// 67 in one program, sharing the cable. Ignition reaches every device
// through it. In between, it carries the speed reference to the
// drive and carries the SCADA heartbeat to the station.
// 101 Arduino SCADA Projects, Project 68. Board: Uno R4 WiFi.
// Units for Ignition: 1 the station, 2 the drive, 255 this gateway.
// The SCADA heartbeat: Ignition writes a changing number to holding
//   register 0 of unit 255. The gateway copies it to holding
//   register 6 of the station. If Ignition stops, the number stops,
//   and the station knows within its watch time.
// Tags for Ignition are in tags.json in this folder.
// Console: "st"; "trace 1", "trace 0".
// Copy bench.h, modbus.h, net.h, secrets.h, gwmap.h, mbserver.h,
// mbtcp.h, mbrtu.h, and poller.h from lib/Bench.
#include "config.h"
#include "bench.h"
#include "modbus.h"
#include "net.h"
#include "gwmap.h"
#include "mbserver.h"
#include "mbtcp.h"
#include "mbrtu.h"
#include "poller.h"

NetServer  server(MB_TCP_PORT);
TcpSession session;
RtuPort    port;
RtuClient  client = { &port, 300, RTU_IDLE };
bool       onSerial = false, trace = false, gatewayTurn = false;

enum { STATION, DRIVE, DEV_N };
Device dev[DEV_N] = {
  { 1, "RTU-1"   },
  { 2, "VFD-101" },
};
uint16_t stn[30], drv[7], cmd[2];
PollItem items[] = {
  { STATION,  FC_READ_INPUT,   0,  30,  stn,     true },
  { DRIVE,    FC_READ_INPUT,   0,  7,   drv,     true },
  { DRIVE,    FC_WRITE_REGS,   0,  2,   cmd,     true },
  { STATION,  FC_WRITE_REGS,   6,  1,   gwHold,  true },   // the heartbeat
};

void onPass() {
  uint16_t speed = stn[28];
  bool run = !deviceStale(dev[STATION]) && speed > 0;
  cmd[0] = run ? 1 : 0;
  cmd[1] = run ? speed : 0;
}

Poller poller = { &client, dev, items, 4, 1000, 5, onPass };

// As Project 66, except that the cable is shared with the poller.
// It starts a serial transaction only when cable is true.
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

Task tasks[] = { { 1000, 0, gwEverySecond } };

bool appCommand(char *c) {
  if (strcmp(c, "st") == 0) {
    Serial.print(netUp() ? F("network up") : F("network DOWN"));
    Serial.print(F("  tcp "));           Serial.print(gwTcpOk);
    Serial.print(F("  serial good "));   Serial.print(gwRtuOk);
    Serial.print(F("  serial failed ")); Serial.println(gwRtuFail);
    pollerPrint(poller, DEV_N);
    return true;
  }
  if (strncmp(c, "trace ", 6) == 0) { trace = atoi(c + 6); return true; }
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

// One cable, two users. Whoever is in the middle of a transaction
// finishes it. Otherwise they take turns, so that neither a busy
// SCADA nor a long poll list can shut the other out.
void loop() {
  runTasks(tasks, 1);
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
  pollConsole();
}
