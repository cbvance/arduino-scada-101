// p070-mqtt-commands: GW-1 takes setpoints from MQTT and passes them
// to the station, which may refuse them. It reports as Project 69.
// 101 Arduino SCADA Projects, Project 70. Board: Uno R4 WiFi.
// Training build. Not a safety function.
// Commands: publish a number to   pecanflat/RTU1/set/SP_LeadStart
//   (also SP_LagStart, SP_Stop). Not retained: a retained command
//   is refused.
// Results:  pecanflat/RTU1/result   one line of text for each command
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
  mqttSubscribe(mqtt, "pecanflat/RTU1/set/+", 1);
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

// ------------------------------------------------------------ commands
char pendingText[16];

void result(const char *name, const char *value, const char *outcome) {
  char text[80];
  snprintf(text, sizeof(text), "%s %s %s", name, value, outcome);
  mqttPublish(mqtt, "pecanflat/RTU1/result", text, 1, false);
  Serial.println(text);
}

// The station has answered the write, or has not.
void writeDone(uint8_t i, RtuResult r, uint8_t exception) {
  if (r == RTU_OK)             result(tag[i].name, pendingText, "accepted");
  else if (r == RTU_EXCEPTION) {
    char why[24];
    snprintf(why, sizeof(why), "refused, exception %02u", exception);
    result(tag[i].name, pendingText, why);
  } else                       result(tag[i].name, pendingText, "NOT SENT: no answer");
}

void onMessage(char *topic, uint8_t *data, uint16_t len, bool retained) {
  const char *prefix = "pecanflat/RTU1/set/";
  if (strncmp(topic, prefix, strlen(prefix)) != 0) return;
  const char *name = topic + strlen(prefix);
  char text[16];
  uint16_t n = len < sizeof(text) - 1 ? len : sizeof(text) - 1;
  memcpy(text, data, n);
  text[n] = '\0';
  // A retained message is delivered again at every connection. As a
  // command it would be carried out again each time. Refuse it.
  if (retained)                       { result(name, text, "REFUSED: retained"); return; }
  int8_t i = tagFind(name);
  if (i < 0 || tag[i].writeReg < 0)   { result(name, text, "REFUSED: not a setpoint"); return; }
  char *end;
  double value = strtod(text, &end);
  if (end == text || *end != '\0')    { result(name, text, "REFUSED: not a number"); return; }
  if (deviceStale(dev[STATION]))      { result(name, text, "REFUSED: station not answering"); return; }
  if (!edgeWrite(i, value))           { result(name, text, "REFUSED: busy or out of range"); return; }
  strcpy(pendingText, text);          // for the result, when it comes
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
  mqtt.onMessage  = onMessage;
  edgeWriteDone   = writeDone;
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
