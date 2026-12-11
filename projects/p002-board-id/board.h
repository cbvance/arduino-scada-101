// board.h - what board is this sketch being built for?
#ifndef BOARD_H
#define BOARD_H

#if defined(ARDUINO_AVR_UNO)
  #define BOARD_NAME "Uno R3"
  #define LOGIC_MV   5000
#elif defined(ARDUINO_UNOR4_WIFI)
  #define BOARD_NAME "Uno R4 WiFi"
  #define LOGIC_MV   5000
#elif defined(ARDUINO_AVR_NANO)
  #define BOARD_NAME "Nano"
  #define LOGIC_MV   5000
#elif defined(ARDUINO_ARCH_ESP32)
  #define BOARD_NAME "ESP32"
  #define LOGIC_MV   3300
#else
  #error "Unknown board. Add it to board.h."
#endif

#endif
