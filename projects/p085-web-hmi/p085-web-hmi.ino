// p085-web-hmi: GW-1 serves an operator screen to any browser on the
// network. No software is installed on the computer or the phone
// that shows it. The page reads the JSON addresses of Project 76
// once a second and can change the three setpoints.
// 101 Arduino SCADA Projects, Project 85. Board: Uno R4 WiFi.
// Wiring: RS-485 as Project 55. Nothing else.
// Open http://<address of GW-1>/ in a browser. There is no password.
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

void route(const char *method, char *path, const char *body) {
  if (strcmp(path, "/") == 0) {
    if (strcmp(method, "GET") == 0) sendPage(PAGE);
    else fail(405, "Method Not Allowed", "GET only");
    return;
  }
  if (!apiRoute(method, path, body)) fail(404, "Not Found", "no such address");
}

bool appCommand(char *c) {
  if (strcmp(c, "st") == 0) {
    Serial.print(F("served "));        Serial.print(served);
    Serial.print(F("  refused "));     Serial.print(refused);
    Serial.print(F("  bytes sent "));  Serial.print(httpBytes);
    Serial.print(F("  last write: ")); Serial.println(lastWrite);
    return true;
  }
  if (strcmp(c, "tags") == 0) { edgePrint(); return true; }
  if (strcmp(c, "time") == 0) { clockPrint(); return true; }
  return false;
}

void setup() {
  edgeBegin();
  edgeWriteDone = apiWriteDone;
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
