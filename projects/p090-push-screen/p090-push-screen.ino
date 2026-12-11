// p090-push-screen: the web screen of Project 85, turned round. The
// browser asks once and keeps the connection open. GW-1 sends each
// value when it changes, and otherwise only a short "still here".
// This is report by exception, carried to the glass.
// 101 Arduino SCADA Projects, Project 90. Board: Uno R4 WiFi.
// Wiring: RS-485 as Project 55. Nothing else.
// Open http://<address of GW-1>/ in a browser. To see the stream
// itself:  curl -N http://<address>/api/v1/stream
// Console: "st"; "tags"; "time".
// Copy bench.h, modbus.h, mbrtu.h, poller.h, net.h, secrets.h,
// clock.h, edge.h, httpd.h, and webapi.h from lib/Bench.
#include "config.h"
#include "bench.h"
#include "modbus.h"
#include "mbrtu.h"
#include "poller.h"
#include "net.h"
#include "clock.h"
#include "edge.h"
#include "httpd.h"
#include "webapi.h"
#include "page.h"

NetClient stream[STREAM_N];
bool      streamOn[STREAM_N];
bool      wasStale[DEV_N] = { true, true };
uint32_t  beatMs = 0, streamBytes = 0;
uint16_t  streamEvents = 0, streamOpened = 0, streamClosed = 0;

// One event on the stream: a name, a line of data, a blank line.
void emit(uint8_t s, const char *event, const char *data) {
  char head[24];
  snprintf(head, sizeof(head), "event: %s\ndata: ", event);
  stream[s].write((const uint8_t *)head, strlen(head));
  for (uint16_t at = 0, n = strlen(data); at < n; at += 512) {
    stream[s].write((const uint8_t *)data + at, n - at > 512 ? 512 : n - at);
  }
  stream[s].write((const uint8_t *)"\n\n", 2);
  streamBytes += strlen(head) + strlen(data) + 2;
  streamEvents++;
}
void emitAll(const char *event, const char *data) {
  for (uint8_t s = 0; s < STREAM_N; s++) if (streamOn[s]) emit(s, event, data);
}

// A browser has asked to listen. Answer with a header that never
// ends, then everything once, so it starts with the whole picture.
void openStream() {
  int8_t s = -1;
  for (uint8_t i = 0; i < STREAM_N; i++) if (!streamOn[i]) { s = i; break; }
  if (s < 0) { fail(503, "Service Unavailable", "too many listeners"); return; }
  const char *head = "HTTP/1.1 200 OK\r\nContent-Type: text/event-stream\r\n"
                     "Cache-Control: no-store\r\nConnection: keep-alive\r\n\r\n"
                     "retry: 3000\n\n";
  caller.write((const uint8_t *)head, strlen(head));
  stream[s] = caller;                  // the connection is the stream's now
  streamOn[s] = true;
  streamOpened++;
  httpKeep();
  addAll();
  emit(s, "all", out);
}

// After each pass: what moved goes to every listener. A device that
// stops or starts answering changes every one of its tags at once,
// so everything is sent again.
void report() {
  bool again = false;
  for (uint8_t d = 0; d < DEV_N; d++) {
    bool stale = deviceStale(dev[d]);
    if (stale != wasStale[d]) again = true;
    wasStale[d] = stale;
  }
  if (again) {
    out[0] = '\0';
    addAll();
    emitAll("all", out);
    beatMs = millis();
  }
  for (uint8_t i = 0; i < TAG_N; i++) {
    if (deviceStale(dev[tag[i].dev]) || !tagChanged(tag[i])) continue;
    out[0] = '\0';
    addTag(i);
    emitAll("tag", out);
    tagMark(tag[i]);
    beatMs = millis();
  }
}

// The station's answer to a write is news too.
void onWriteDone(uint8_t i, RtuResult r, uint8_t exception) {
  apiWriteDone(i, r, exception);
  emitAll("write", lastWrite);
}

void streams() {
  for (uint8_t s = 0; s < STREAM_N; s++) {
    if (streamOn[s] && !stream[s].connected()) {   // the browser has gone
      stream[s].stop();
      streamOn[s] = false;
      streamClosed++;
    }
  }
  // Silence must mean something. With nothing to say, say so.
  if (millis() - beatMs >= STREAM_BEAT_MS) {
    char when[21];
    beatMs = millis();
    clockFormat(clockNow(), when);
    emitAll("beat", clockValid ? when : "not set");
  }
}

void route(const char *method, char *path, const char *body) {
  bool get = strcmp(method, "GET") == 0;
  if (strcmp(path, "/") == 0) {
    if (get) sendPage(PAGE);
    else fail(405, "Method Not Allowed", "GET only");
    return;
  }
  if (strcmp(path, "/api/v1/stream") == 0) {
    if (get) openStream();
    else fail(405, "Method Not Allowed", "GET only");
    return;
  }
  if (!apiRoute(method, path, body)) fail(404, "Not Found", "no such address");
}

bool appCommand(char *c) {
  if (strcmp(c, "st") == 0) {
    uint8_t n = 0;
    for (uint8_t s = 0; s < STREAM_N; s++) if (streamOn[s]) n++;
    Serial.print(F("listeners "));       Serial.print(n);
    Serial.print(F("  opened "));        Serial.print(streamOpened);
    Serial.print(F("  closed "));        Serial.print(streamClosed);
    Serial.print(F("  events "));        Serial.print(streamEvents);
    Serial.print(F("  stream bytes "));  Serial.print(streamBytes);
    Serial.print(F("  other bytes "));   Serial.println(httpBytes);
    return true;
  }
  if (strcmp(c, "tags") == 0) { edgePrint(); return true; }
  if (strcmp(c, "time") == 0) { clockPrint(); return true; }
  return false;
}

void setup() {
  edgeBegin();
  edgeWriteDone = onWriteDone;
  benchAppCommand = appCommand;
  benchBegin();
  netBegin();
  ntpBegin();
  web.begin();
}

void loop() {
  edgeStep();
  if (edgeFresh) {
    edgeFresh = false;
    report();
  }
  streams();
  ntpLoop();
  http();
  pollConsole();
}
