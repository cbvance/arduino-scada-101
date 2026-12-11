// p002-board-id: reports the board, logic voltage, and clock.
// 101 Arduino SCADA Projects, Project 2.
#include "board.h"

void setup() {
  Serial.begin(115200);
  while (!Serial && millis() < 3000) { }   // native USB boards
  Serial.print(F("board  "));  Serial.println(F(BOARD_NAME));
  Serial.print(F("logic  "));  Serial.print(LOGIC_MV);
  Serial.println(F(" mV"));
  Serial.print(F("clock  "));  Serial.print(F_CPU / 1000000UL);
  Serial.println(F(" MHz"));
}

void loop() { }
