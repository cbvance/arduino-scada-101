// p001-blink: proves the toolchain end to end.
// 101 Arduino SCADA Projects, Project 1. Board: Uno R3.
// This is the only sketch in the repository that uses delay().
const uint8_t PIN_HEARTBEAT = LED_BUILTIN;   // D13 on the Uno R3

void setup() {
  pinMode(PIN_HEARTBEAT, OUTPUT);
}

void loop() {
  digitalWrite(PIN_HEARTBEAT, HIGH);
  delay(100);                 // short flash
  digitalWrite(PIN_HEARTBEAT, LOW);
  delay(900);                 // once a second
}
