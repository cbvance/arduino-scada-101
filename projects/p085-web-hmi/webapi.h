// webapi.h - the JSON addresses of Project 76, for the web screens
// of Part VIII. 101 Arduino SCADA Projects. Include after httpd.h,
// clock.h, and edge.h.
//   GET /api/v1/health               is it alive, and what can it reach
//   GET /api/v1/tags                 every tag
//   GET /api/v1/tags/LT_100          one tag
//   PUT /api/v1/tags/SP_LeadStart    body {"value": 8.5}
#ifndef WEBAPI_H
#define WEBAPI_H

char lastWrite[64] = "none";

inline void addTag(uint8_t i) {
  char num[16];
  tagText(tag[i], num, sizeof(num));
  add("{\"name\":\"");     add(tag[i].name);
  add("\",\"device\":\""); add(dev[tag[i].dev].name);
  add("\",\"value\":");
  add(tag[i].kind == K_BOOL ? (tag[i].value != 0 ? "true" : "false") : num);
  add(",\"stale\":");      add(deviceStale(dev[tag[i].dev]) ? "true" : "false");
  add(tag[i].writeReg >= 0 ? ",\"writable\":true}" : ",\"writable\":false}");
}
// Every tag, with the time and the fate of the last write.
inline void addAll() {
  char when[21];
  clockFormat(clockNow(), when);
  add("{\"time\":\"");         add(clockValid ? when : "not set");
  add("\",\"last_write\":\""); add(lastWrite);
  add("\",\"tags\":[");
  for (uint8_t i = 0; i < TAG_N; i++) {
    if (i) add(",");
    addTag(i);
  }
  add("]}");
}

// Hook to edgeWriteDone.
inline void apiWriteDone(uint8_t i, RtuResult r, uint8_t exception) {
  const char *how = r == RTU_OK ? "accepted" : r == RTU_EXCEPTION ? "refused by the station" : "not sent";
  snprintf(lastWrite, sizeof(lastWrite), "%s %s", tag[i].name, how);
  Serial.println(lastWrite);
}

// True if the address was one of these, and has been answered.
inline bool apiRoute(const char *method, char *path, const char *body) {
  bool get = strcmp(method, "GET") == 0, put = strcmp(method, "PUT") == 0;
  if (strcmp(path, "/api/v1/health") == 0) {
    if (!get) { fail(405, "Method Not Allowed", "GET only"); return true; }
    char up[12];
    numText(up, sizeof(up), millis() / 1000, 0);
    add("{\"device\":\"" SITE_NAME "\",\"firmware\":\"" FW_NAME " " FW_VERSION "\",\"uptime_s\":");
    add(up);
    add(",\"clock\":\"");        add(clockSource);
    add("\",\"RTU1\":\"");       add(deviceStale(dev[STATION]) ? "stale" : "online");
    add("\",\"VFD101\":\"");     add(deviceStale(dev[DRIVE]) ? "stale" : "online");
    add("\",\"last_write\":\""); add(lastWrite);
    add("\"}");
    send(200, "OK", out);
    return true;
  }
  if (strcmp(path, "/api/v1/tags") == 0) {
    if (!get) { fail(405, "Method Not Allowed", "GET only"); return true; }
    addAll();
    // If the list has outgrown the buffer, say so. Never send half.
    if (outFull()) fail(500, "Internal Server Error", "reply too large");
    else           send(200, "OK", out);
    return true;
  }
  if (strncmp(path, "/api/v1/tags/", 13) != 0) return false;
  int8_t i = tagFind(path + 13);
  double value = 0;
  if (i < 0)                          fail(404, "Not Found", "no such tag");
  else if (get)                       { addTag(i); send(200, "OK", out); }
  else if (!put)                      fail(405, "Method Not Allowed", "GET or PUT");
  else if (tag[i].writeReg < 0)       fail(405, "Method Not Allowed", "this tag is read only");
  else if (!jsonValue(body, value))   fail(400, "Bad Request", "body must be {\\\"value\\\": number}");
  else if (deviceStale(dev[STATION])) fail(503, "Service Unavailable", "station not answering");
  else if (!edgeWrite(i, value))      fail(409, "Conflict", "busy, or out of range");
  else {
    // Accepted for delivery. The station decides.
    add("{\"name\":\""); add(tag[i].name); add("\",\"status\":\"sent to the station\"}");
    send(202, "Accepted", out);
  }
  return true;
}

#endif
