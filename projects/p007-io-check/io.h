// io.h - the Pecan Flat discrete input list as it stands in Part I.
#ifndef IO_H
#define IO_H

struct DiPoint {
  const char *tag;
  uint8_t     pin;
  uint8_t     tb;        // TB1 terminal number
  bool        state;     // true = contact closed
};

DiPoint DI[] = {
  { "P101_RUN", 2, 1, false },   // Pump 1 running
  { "P102_RUN", 3, 2, false },   // Pump 2 running
  { "LSH_100",  4, 3, false },   // Wet well level high
  { "LSL_100",  5, 4, false },   // Wet well level low
  { "HS_100",   6, 5, false },   // Hand switch in AUTO
  { "ZS_100",   7, 6, false },   // Panel door open
};
const uint8_t DI_COUNT = sizeof(DI) / sizeof(DI[0]);

#endif
