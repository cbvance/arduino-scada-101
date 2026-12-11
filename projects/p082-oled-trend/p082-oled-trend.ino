// p082-oled-trend: a small OLED on GW-1 draws the level in the wet
// well over the last few minutes, with the start and stop levels
// drawn across it.
// 101 Arduino SCADA Projects, Project 82. Board: Uno R4 WiFi.
// Wiring: RS-485 as Project 55. OLED on A4 (SDA), A5 (SCL).
//   The station runs p057-rtu-server.
// Console: "st"; "tags"; "dump" prints the picture as text.
// Copy bench.h, modbus.h, mbrtu.h, poller.h, edge.h, font5x7.h,
// ssd1306.h, and trend.h from lib/Bench.
#include "config.h"
#include "bench.h"
#include "modbus.h"
#include "mbrtu.h"
#include "poller.h"
#include "edge.h"
#include "ssd1306.h"
#include "trend.h"

Trend    level;
uint32_t sampleMs = 0;
const int16_t PLOT_X = 30, PLOT_TOP = 10, PLOT_BOTTOM = 62;

// One sample each period, whatever happens. If there is nothing
// good to store, the sample says so. Time on the trend never stops.
void sample() {
  if (millis() - sampleMs < TREND_PERIOD_MS) return;
  sampleMs += TREND_PERIOD_MS;
  bool good = !deviceStale(dev[STATION]) && stn[7] == 192;
  trendAdd(level, tag[T_LT].value, good);
}

void draw() {
  char num[8], line[22];
  bool old = deviceStale(dev[STATION]);
  oledClear();
  // Top line: the tag, the value now, and its state, in words.
  if (old) snprintf(line, sizeof(line), "LT-100 ----- ft  OLD");
  else {
    numText(num, sizeof(num), tag[T_LT].value, 2);
    snprintf(line, sizeof(line), "LT-100 %5s ft  %s", num, stn[7] == 192 ? "" : "BAD");
  }
  oledText(0, 0, line);
  // The scale, at the left: top, bottom, and the frame.
  numText(num, sizeof(num), TREND_HI, 0);
  oledText(0, PLOT_TOP, num);
  numText(num, sizeof(num), TREND_LO, 0);
  oledText(0, PLOT_BOTTOM - 7, num);
  oledText(0, 32, "ft");
  oledVLine(PLOT_X - 2, PLOT_TOP, PLOT_BOTTOM - PLOT_TOP + 1);
  oledHLine(PLOT_X - 2, PLOT_BOTTOM + 1, TREND_N + 2);
  // The setpoints, dotted, so the trace can be read against them.
  if (!old) {
    oledHLine(PLOT_X, trendRow(level, tag[T_SPLEAD].value, PLOT_TOP, PLOT_BOTTOM), TREND_N, 4);
    oledHLine(PLOT_X, trendRow(level, tag[T_SPSTOP].value, PLOT_TOP, PLOT_BOTTOM), TREND_N, 4);
  }
  trendDraw(level, PLOT_X, PLOT_TOP, PLOT_BOTTOM);
  oledShow();
}

bool appCommand(char *c) {
  if (strcmp(c, "st") == 0) {
    Serial.print(F("oled "));        Serial.print(oledOk ? F("ok") : F("NOT ANSWERING"));
    Serial.print(F("  pictures "));  Serial.print(oledFrames);
    Serial.print(F("  errors "));    Serial.print(oledErrors);
    Serial.print(F("  samples "));   Serial.print(level.count);
    Serial.print(F("  gaps "));      Serial.println(level.gaps);
    return true;
  }
  if (strcmp(c, "tags") == 0) { edgePrint(); return true; }
  if (strcmp(c, "dump") == 0) {        // two rows of dots to a line of text
    for (uint8_t y = 0; y < OLED_H; y += 2) {
      for (uint8_t x = 0; x < OLED_W; x++) {
        bool a = oled[(y / 8) * OLED_W + x] & (1 << (y % 8));
        bool b = oled[((y + 1) / 8) * OLED_W + x] & (1 << ((y + 1) % 8));
        Serial.print(a && b ? ':' : a ? '\'' : b ? '.' : ' ');
      }
      Serial.println();
    }
    return true;
  }
  return false;
}

void setup() {
  edgeBegin();
  benchAppCommand = appCommand;
  benchBegin();
  oledBegin();
  trendBegin(level, TREND_LO, TREND_HI);
  sampleMs = millis();
}

void loop() {
  edgeStep();
  sample();
  if (edgeFresh && !oledBusy()) {      // a new picture after each pass
    edgeFresh = false;
    draw();
  }
  oledStep();                          // send one strip of it
  pollConsole();
}
