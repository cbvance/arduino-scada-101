// p076-rest: GW-1 answers questions over HTTP. Anything that can open
// a web address can read Pecan Flat as JSON: a script, a report, a
// spreadsheet, a browser. One address also accepts a setpoint.
// 101 Arduino SCADA Projects, Project 76. Board: Uno R4 WiFi.
// Training build. Not a safety function. There is no password.
//   GET /api/v1/health               is it alive, and what can it reach
//   GET /api/v1/tags                 every tag
//   GET /api/v1/tags/LT_100          one tag
//   PUT /api/v1/tags/SP_LeadStart    body {"value": 8.5}
// Test with curl or a browser. Console: "st"; "tags"; "time".
// Copy bench.h, modbus.h, mbrtu.h, poller.h, net.h, secrets.h,
// clock.h, and edge.h from lib/Bench.
#include "config.h"
#include "bench.h"
#include "modbus.h"
#include "mbrtu.h"
#include "poller.h"
#include "net.h"
#include "clock.h"
#include "edge.h"

NetServer web(80);
NetClient caller;
bool      inRequest = false;
char      req[600];
uint16_t  reqLen = 0;
uint32_t  reqMs = 0;
char      out[1800];
uint16_t  served = 0, refused = 0;
char      lastWrite[64] = "none";

void send(int code, const char *reason, const char *json) {
  char head[160];
  snprintf(head, sizeof(head),
           "HTTP/1.1 %d %s\r\nContent-Type: application/json\r\n"
           "Content-Length: %u\r\nConnection: close\r\n\r\n",
           code, reason, (unsigned)strlen(json));
  caller.write((const uint8_t *)head, strlen(head));
  caller.write((const uint8_t *)json, strlen(json));
  caller.stop();
  inRequest = false;
  if (code < 300) served++;
  else            refused++;
}
void fail(int code, const char *reason, const char *why) {
  snprintf(out, sizeof(out), "{\"error\":\"%s\"}", why);
  send(code, reason, out);
}

// Appends to out. JSON is built by hand: it is only text.
void add(const char *s) {
  strncat(out, s, sizeof(out) - strlen(out) - 1);
}
void addTag(uint8_t i) {
  char num[16];
  tagText(tag[i], num, sizeof(num));
  add("{\"name\":\"");   add(tag[i].name);
  add("\",\"device\":\""); add(dev[tag[i].dev].name);
  add("\",\"value\":");
  add(tag[i].kind == K_BOOL ? (tag[i].value != 0 ? "true" : "false") : num);
  add(",\"stale\":");    add(deviceStale(dev[tag[i].dev]) ? "true" : "false");
  add(tag[i].writeReg >= 0 ? ",\"writable\":true}" : ",\"writable\":false}");
}

void route(const char *method, char *path, const char *body) {
  bool get = strcmp(method, "GET") == 0, put = strcmp(method, "PUT") == 0;
  char when[21];
  clockFormat(clockNow(), when);
  out[0] = '\0';
  if (strcmp(path, "/api/v1/health") == 0) {
    if (!get) { fail(405, "Method Not Allowed", "GET only"); return; }
    char up[12];
    numText(up, sizeof(up), millis() / 1000, 0);
    add("{\"device\":\"" SITE_NAME "\",\"firmware\":\"" FW_NAME " " FW_VERSION "\",\"uptime_s\":");
    add(up);
    add(",\"time\":\"");       add(when);
    add("\",\"clock\":\"");    add(clockSource);
    add("\",\"RTU1\":\"");     add(deviceStale(dev[STATION]) ? "stale" : "online");
    add("\",\"VFD101\":\"");   add(deviceStale(dev[DRIVE]) ? "stale" : "online");
    add("\",\"last_write\":\""); add(lastWrite);
    add("\"}");
    send(200, "OK", out);
  } else if (strcmp(path, "/api/v1/tags") == 0) {
    if (!get) { fail(405, "Method Not Allowed", "GET only"); return; }
    add("{\"time\":\""); add(when); add("\",\"tags\":[");
    for (uint8_t i = 0; i < TAG_N; i++) {
      if (i) add(",");
      addTag(i);
    }
    add("]}");
    // If the list has outgrown the buffer, say so. Never send half.
    if (strlen(out) >= sizeof(out) - 1) { fail(500, "Internal Server Error", "reply too large"); return; }
    send(200, "OK", out);
  } else if (strncmp(path, "/api/v1/tags/", 13) == 0) {
    int8_t i = tagFind(path + 13);
    if (i < 0) { fail(404, "Not Found", "no such tag"); return; }
    if (get) {
      addTag(i);
      send(200, "OK", out);
      return;
    }
    if (!put)                      { fail(405, "Method Not Allowed", "GET or PUT"); return; }
    if (tag[i].writeReg < 0)       { fail(405, "Method Not Allowed", "this tag is read only"); return; }
    const char *v = strstr(body, "\"value\"");
    v = v ? strchr(v, ':') : nullptr;
    char *end = nullptr;
    double value = v ? strtod(v + 1, &end) : 0;
    if (!v || end == v + 1)        { fail(400, "Bad Request", "body must be {\\\"value\\\": number}"); return; }
    if (deviceStale(dev[STATION])) { fail(503, "Service Unavailable", "station not answering"); return; }
    if (!edgeWrite(i, value))      { fail(409, "Conflict", "busy, or out of range"); return; }
    // Accepted for delivery. The station decides. Read the tag back,
    // or read last_write in /health, to learn what it decided.
    add("{\"name\":\""); add(tag[i].name); add("\",\"status\":\"sent to the station\"}");
    send(202, "Accepted", out);
  } else {
    fail(404, "Not Found", "no such address");
  }
}

// One caller at a time. A request is the first line, some headers, a
// blank line, and for PUT a body whose length a header gives.
void http() {
  if (!inRequest) {
    caller = web.available();
    if (!caller) return;
    inRequest = true;
    reqLen = 0;
    reqMs = millis();
  }
  while (caller.available() && reqLen < sizeof(req) - 1) req[reqLen++] = caller.read();
  req[reqLen] = '\0';
  bool late = millis() - reqMs > 2000;
  char *blank = strstr(req, "\r\n\r\n");
  if (!blank) {
    if (late || reqLen >= sizeof(req) - 1) fail(400, "Bad Request", "request too long or too slow");
    return;
  }
  char *body = blank + 4;
  const char *cl = strstr(req, "Content-Length:");
  if (!cl) cl = strstr(req, "content-length:");
  uint16_t want = (cl && cl < blank) ? atoi(cl + 15) : 0;
  if (strlen(body) < want && !late) return;        // body still arriving
  char *sp1 = strchr(req, ' ');
  char *sp2 = sp1 ? strchr(sp1 + 1, ' ') : nullptr;
  if (!sp2) { fail(400, "Bad Request", "not HTTP"); return; }
  *sp1 = '\0';
  *sp2 = '\0';
  route(req, sp1 + 1, body);
}

void writeDone(uint8_t i, RtuResult r, uint8_t exception) {
  const char *how = r == RTU_OK ? "accepted" : r == RTU_EXCEPTION ? "refused by the station" : "not sent";
  snprintf(lastWrite, sizeof(lastWrite), "%s %s", tag[i].name, how);
  Serial.println(lastWrite);
}

bool appCommand(char *c) {
  if (strcmp(c, "st") == 0) {
    Serial.print(F("served "));     Serial.print(served);
    Serial.print(F("  refused "));  Serial.print(refused);
    Serial.print(F("  last write: ")); Serial.println(lastWrite);
    return true;
  }
  if (strcmp(c, "tags") == 0) { edgePrint(); return true; }
  if (strcmp(c, "time") == 0) { clockPrint(); return true; }
  return false;
}

void setup() {
  edgeBegin();
  edgeWriteDone = writeDone;
  benchAppCommand = appCommand;
  benchBegin();
  netBegin();
  ntpBegin();
  web.begin();
}

void loop() {
  edgeStep();
  edgeFresh = false;
  ntpLoop();
  http();
  pollConsole();
}
