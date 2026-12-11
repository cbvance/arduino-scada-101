// p069-mqtt-publish: GW-1 reports Pecan Flat to an MQTT broker. It
// polls the station and the drive as before, and publishes a value
// only when the value has changed by more than its deadband.
// 101 Arduino SCADA Projects, Project 69. Board: Uno R4 WiFi.
// Wiring: RS-485 as Project 55. The station runs p057-rtu-server and
//   the Nano runs p059-drive-sim.
// Topics:  pecanflat/RTU1/LT_100     the value, as text, retained
//          pecanflat/RTU1/status     "online" or "stale", retained
//          pecanflat/GW1/status      "online", and by the will "offline"
// Set MQTT_HOST in config.h and the network in secrets.h.
// Console: "st"; "tags".
// Copy bench.h, modbus.h, mbrtu.h, poller.h, net.h, secrets.h,
// mqtt.h, and edge.h from lib/Bench.
#include "config.h"
#include "bench.h"
#include "modbus.h"
#include "mbrtu.h"
#include "poller.h"
#include "net.h"
#include "mqtt.h"
#include "edge.h"

Mqtt mqtt;
bool wasStale[DEV_N] = { true, true };
bool announced[DEV_N] = { false, false };
uint16_t reports = 0;

void topicFor(char *buf, uint8_t size, const char *device, const char *leaf) {
  snprintf(buf, size, "pecanflat/%s/%s", device, leaf);
}

void onConnect() {
  mqttPublish(mqtt, "pecanflat/GW1/status", "online", 1, true);
  for (uint8_t d = 0; d < DEV_N; d++) {
    announced[d] = false;              // say everything again
    tagForget(d);
  }
}

// After each pass: the status of each device, then whatever moved.
void report() {
  char topic[48], text[16];
  for (uint8_t d = 0; d < DEV_N; d++) {
    bool stale = deviceStale(dev[d]);
    if (stale != wasStale[d] || !announced[d]) {
      topicFor(topic, sizeof(topic), dev[d].name, "status");
      if (mqttPublish(mqtt, topic, stale ? "stale" : "online", 1, true)) {
        wasStale[d]  = stale;
        announced[d] = true;
      }
    }
  }
  for (uint8_t i = 0; i < TAG_N; i++) {
    Tag &t = tag[i];
    if (deviceStale(dev[t.dev]) || !tagChanged(t)) continue;
    topicFor(topic, sizeof(topic), dev[t.dev].name, t.name);
    tagText(t, text, sizeof(text));
    if (!mqttPublish(mqtt, topic, text, 0, true)) return;   // broker away
    tagMark(t);                        // reported: remember what was said
    reports++;
  }
}

bool appCommand(char *c) {
  if (strcmp(c, "st") == 0) {
    mqttPrint(mqtt);
    Serial.print(F("reports "));
    Serial.println(reports);
    return true;
  }
  if (strcmp(c, "tags") == 0) { edgePrint(); return true; }
  return false;
}

void setup() {
  edgeBegin();
  benchAppCommand = appCommand;
  benchBegin();
  netBegin();
  mqtt.host       = MQTT_HOST;
  mqtt.port       = 1883;
  mqtt.clientId   = "pecanflat-gw1";
  mqtt.keepAlive  = 30;
  mqtt.willTopic  = "pecanflat/GW1/status";
  mqtt.willData   = (const uint8_t *)"offline";
  mqtt.willLen    = 7;
  mqtt.willQos    = 1;
  mqtt.willRetain = true;
  mqtt.onConnect  = onConnect;
}

void loop() {
  edgeStep();
  mqttLoop(mqtt);
  if (edgeFresh) {
    edgeFresh = false;
    if (mqtt.state == MQ_UP) report();
  }
  pollConsole();
}
