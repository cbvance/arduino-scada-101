// p100-callout: the master of Project 98, and one thing more. When an
// alarm that matters has gone unacknowledged for a minute, it asks
// for a person, and keeps asking until one answers by name.
// This is the firmware of GW-1 as it goes to site.
// 101 Arduino SCADA Projects, Project 100. Board: Uno R4 WiFi.
// Needs the secure broker of Project 95, with tools/acl-site.txt as
//   its access list, and ca.h from make-certs.sh in this folder.
// On the PC: python callout.py run BROKER ... (see tools/callout.py).
// Console: the commands of Project 98, and "call".
// Copy the files of Project 98, and mqtt.h and callout.h, from
// lib/Bench.
#include "config.h"
#include "bench.h"
#include "modbus.h"
#include "net.h"
#include "mbrtu.h"
#include "poller.h"
#include "site.h"
#include "mbserver.h"
#include "mbtcp.h"
#include <WiFiSSLClient.h>
#define MQTT_SOCKET WiFiSSLClient
#include "mqtt.h"
#include "ca.h"
#include "callout.h"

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

Mqtt mqtt;

void onConnect() {
  mqttPublish(mqtt, "pecanflat/GW1/status", "online", 1, true);
  calloutOnConnect(mqtt);
}
void onMessage(char *topic, uint8_t *data, uint16_t len, bool retained) {
  calloutMessage(topic, data, len, retained);
}
void everySecond() {
  siteEverySecond();
  calloutStep(mqtt);
}
Task tasks[] = { { 1000, 0, everySecond } };

bool appCommand(char *c) {
  if (strcmp(c, "call") == 0) { calloutPrint(); mqttPrint(mqtt); return true; }
  return siteCommand(c);
}

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  siteBegin();
  benchAppCommand = appCommand;
  benchBegin();
  netBegin();
  server.begin();
  mqtt.host       = MQTT_HOST;
  mqtt.port       = MQTT_PORT;
  mqtt.username   = MQTT_USER;
  mqtt.password   = MQTT_PASS;
  mqtt.sock.setCACert(CA_CERT);
  mqtt.clientId   = "pecanflat-gw1";
  mqtt.keepAlive  = 30;
  mqtt.willTopic  = "pecanflat/GW1/status";
  mqtt.willData   = (const uint8_t *)"offline";
  mqtt.willLen    = 7;
  mqtt.willQos    = 1;
  mqtt.willRetain = true;
  mqtt.onConnect  = onConnect;
  mqtt.onMessage  = onMessage;
}

void loop() {
  runTasks(tasks, 1);
  cableStep();
  mqttLoop(mqtt);
  pollConsole();
}
