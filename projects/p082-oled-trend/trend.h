// trend.h - the last TREND_N samples of one value, and a drawing of
// them on the OLED. 101 Arduino SCADA Projects, Part VIII.
// Include after ssd1306.h.
//
// A sample that was bad or old is stored as "no value" and drawn as
// a gap. A trend that draws a line through a time it knew nothing
// about is telling a lie.
#ifndef TREND_H
#define TREND_H

#ifndef TREND_N
#define TREND_N 96
#endif
const int16_t TREND_NONE = -32768;

struct Trend {
  int16_t  v[TREND_N];       // value x 100
  uint8_t  head;             // where the next sample goes
  uint8_t  count;
  float    lo, hi;           // the scale: fixed, never automatic
  uint16_t gaps;
};

inline void trendBegin(Trend &t, float lo, float hi) {
  t.head = t.count = 0;
  t.gaps = 0;
  t.lo = lo;
  t.hi = hi;
}
inline void trendAdd(Trend &t, float value, bool good) {
  t.v[t.head] = good ? (int16_t)(value * 100.0 + (value < 0 ? -0.5 : 0.5)) : TREND_NONE;
  if (!good) t.gaps++;
  t.head = (t.head + 1) % TREND_N;
  if (t.count < TREND_N) t.count++;
}
// Sample i, where 0 is the oldest held.
inline int16_t trendAt(const Trend &t, uint8_t i) {
  return t.v[(t.head + TREND_N - t.count + i) % TREND_N];
}
// A value to a row of dots, top..bottom, clamped to the scale.
inline int16_t trendRow(const Trend &t, float value, int16_t top, int16_t bottom) {
  float f = (value - t.lo) / (t.hi - t.lo);
  if (f < 0) f = 0;
  if (f > 1) f = 1;
  return bottom - (int16_t)(f * (bottom - top) + 0.5);
}
// The plot, with its right edge "now". x..x+TREND_N-1, rows top..bottom.
inline void trendDraw(const Trend &t, int16_t x, int16_t top, int16_t bottom) {
  int16_t px = -1, py = 0;
  int16_t first = x + TREND_N - t.count;           // newest at the right
  for (uint8_t i = 0; i < t.count; i++) {
    int16_t raw = trendAt(t, i);
    if (raw == TREND_NONE) { px = -1; continue; }  // a gap: lift the pen
    int16_t cx = first + i, cy = trendRow(t, raw / 100.0, top, bottom);
    if (px >= 0) oledLineTo(px, py, cx, cy);
    else         oledDot(cx, cy);
    px = cx;
    py = cy;
  }
}

#endif
