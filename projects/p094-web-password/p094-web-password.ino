// p094-web-password: the web screen of Project 85, with one change.
// Reading is still open to anyone on the network. Changing a setpoint
// now needs a name and a password, which the browser asks for.
// 101 Arduino SCADA Projects, Project 94. Board: Uno R4 WiFi.
// Wiring: RS-485 as Project 55. Nothing else.
// The name and password are in secrets.h as WEB_AUTH_B64.
// This is HTTP, not HTTPS: the password crosses the network where
// anyone on it can read it. It stops a mistake. It does not stop an
// attacker. See the book.
// Console: "st"; "tags"; "time".
// Copy the files of Project 85 from lib/Bench.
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

uint16_t denied = 0;

void route(const char *method, char *path, const char *body) {
  if (strcmp(path, "/") == 0) {
    if (strcmp(method, "GET") == 0) sendPage(PAGE);
    else fail(405, "Method Not Allowed", "GET only");
    return;
  }
  // Every request that would change something is asked who sent it.
  if (strcmp(method, "PUT") == 0 && !httpAuthorized(WEB_AUTH_B64)) {
    denied++;
    sendUnauthorized();
    return;
  }
  if (!apiRoute(method, path, body)) fail(404, "Not Found", "no such address");
}

bool appCommand(char *c) {
  if (strcmp(c, "st") == 0) {
    Serial.print(F("served "));        Serial.print(served);
    Serial.print(F("  refused "));     Serial.print(refused);
    Serial.print(F("  no password ")); Serial.print(denied);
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
