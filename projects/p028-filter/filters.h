// filters.h - signal filters for 101 Arduino SCADA Projects.
// Introduced in Project 28. Include after bench.h.
#ifndef FILTERS_H
#define FILTERS_H
#include <Arduino.h>

// First-order filter. tau is the time constant and dt the sample
// interval, in the same units. The output covers 63 percent of a step
// in one tau, 95 percent in three.
struct Ema {
  float y;
  bool  primed;                        // false until the first sample
};

inline float emaUpdate(Ema &f, float x, float dt, float tau) {
  if (!f.primed) { f.y = x; f.primed = true; }
  else f.y += (x - f.y) * dt / (tau + dt);
  return f.y;
}

// Middle value of three. One wild sample can never be the middle one.
inline float median3(float a, float b, float c) {
  if (a > b) { float t = a; a = b; b = t; }
  if (b > c) { float t = b; b = c; c = t; }
  return (a > b) ? a : b;
}

struct Med3 {
  float   h[3];
  uint8_t n;                           // samples held so far
};

inline float med3Update(Med3 &m, float x) {
  m.h[2] = m.h[1];
  m.h[1] = m.h[0];
  m.h[0] = x;
  if (m.n < 3) { m.n++; return x; }
  return median3(m.h[0], m.h[1], m.h[2]);
}

#endif
