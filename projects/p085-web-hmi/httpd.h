// httpd.h - the small HTTP server of Project 76, moved to a file so
// that the web projects of Part VIII can share it.
// 101 Arduino SCADA Projects, Part VIII. Include after net.h.
//
// One caller at a time. The sketch supplies
//     void route(const char *method, char *path, const char *body);
// and answers with send(), fail(), or sendPage(). To keep a caller
// connected, as Project 90 does, the sketch copies "caller" and
// calls httpKeep() instead.
#ifndef HTTPD_H
#define HTTPD_H

#ifndef HTTP_OUT_MAX
#define HTTP_OUT_MAX 1800
#endif

NetServer web(80);
NetClient caller;
bool      inRequest = false;
char      req[600];
const char *reqHeaders = "";         // the header lines of the request in hand
uint16_t  reqLen = 0;
uint32_t  reqMs = 0;
char      out[HTTP_OUT_MAX];
uint16_t  served = 0, refused = 0;
uint32_t  httpBytes = 0;               // sent, bodies and headers

void route(const char *method, char *path, const char *body);

inline void httpWrite(const char *p, uint16_t n) {
  while (n) {                          // in pieces a small radio accepts
    uint16_t part = n > 512 ? 512 : n;
    caller.write((const uint8_t *)p, part);
    p += part;
    n -= part;
    httpBytes += part;
  }
}
inline void httpHead(int code, const char *reason, const char *type, uint16_t length) {
  char head[200];
  snprintf(head, sizeof(head),
           "HTTP/1.1 %d %s\r\nContent-Type: %s\r\nContent-Length: %u\r\n"
           "Cache-Control: no-store\r\nConnection: close\r\n\r\n",
           code, reason, type, (unsigned)length);
  httpWrite(head, strlen(head));
}
inline void httpDone(int code) {
  caller.stop();
  inRequest = false;
  if (code < 300) served++;
  else            refused++;
}
inline void send(int code, const char *reason, const char *json) {
  httpHead(code, reason, "application/json", strlen(json));
  httpWrite(json, strlen(json));
  httpDone(code);
}
inline void fail(int code, const char *reason, const char *why) {
  snprintf(out, sizeof(out), "{\"error\":\"%s\"}", why);
  send(code, reason, out);
}
inline void sendPage(const char *html) {
  httpHead(200, "OK", "text/html; charset=utf-8", strlen(html));
  httpWrite(html, strlen(html));
  httpDone(200);
}
// The caller stays connected and now belongs to the sketch.
inline void httpKeep() {
  inRequest = false;
  served++;
}

// Appends to out. JSON is built by hand: it is only text.
inline void add(const char *s) {
  strncat(out, s, sizeof(out) - strlen(out) - 1);
}
inline bool outFull() { return strlen(out) >= sizeof(out) - 1; }

// A request is the first line, some headers, a blank line, and for
// PUT a body whose length a header gives. Call every scan.
inline void http() {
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
  reqHeaders = sp2 + 1;
  out[0] = '\0';
  route(req, sp1 + 1, body);
}

// Project 94. True if the request carries "Authorization: Basic"
// with exactly the expected text, which is name:password in base64.
// Every character is compared, even after a mismatch, so that the
// time taken does not tell a guesser how many were right.
inline bool httpAuthorized(const char *expected) {
  const char *h = strstr(reqHeaders, "Authorization: Basic ");
  if (!h) return false;
  h += 21;
  uint8_t diff = 0;
  uint16_t n = strlen(expected);
  for (uint16_t i = 0; i < n; i++) {
    char c = h[i];
    if (c == '\0' || c == '\r') return false;       // too short
    diff |= c ^ expected[i];
  }
  return diff == 0 && (h[n] == '\r' || h[n] == '\n' || h[n] == '\0');
}
// 401: the browser will ask for a name and password and try again.
inline void sendUnauthorized() {
  const char *json = "{\"error\":\"name and password required\"}";
  char head[220];
  snprintf(head, sizeof(head),
           "HTTP/1.1 401 Unauthorized\r\nWWW-Authenticate: Basic realm=\"Pecan Flat\"\r\n"
           "Content-Type: application/json\r\nContent-Length: %u\r\nConnection: close\r\n\r\n",
           (unsigned)strlen(json));
  httpWrite(head, strlen(head));
  httpWrite(json, strlen(json));
  httpDone(401);
}

// {"value": 8.5} -> 8.5. False if there is no number there.
inline bool jsonValue(const char *body, double &value) {
  const char *v = strstr(body, "\"value\"");
  v = v ? strchr(v, ':') : nullptr;
  if (!v) return false;
  char *end = nullptr;
  value = strtod(v + 1, &end);
  return end != v + 1;
}

#endif
