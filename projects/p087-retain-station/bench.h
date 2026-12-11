// bench.h - shared bench code for 101 Arduino SCADA Projects.
// Board identity, pin roles, the diagnostic console, the scan scheduler,
// and the power-up banner. Header only. Include config.h first.
// tools/sync-bench.sh copies this file into every project that uses it,
// so each project folder builds on its own.
#ifndef BENCH_H
#define BENCH_H
#include <Arduino.h>

// ---------------------------------------------------------------- board
#if defined(ARDUINO_AVR_UNO)
  #define BOARD_NAME "Uno R3"
  #define LOGIC_MV   5000
  #define ADC_MAX    1023
#elif defined(ARDUINO_UNOR4_WIFI)
  #define BOARD_NAME "Uno R4 WiFi"
  #define LOGIC_MV   5000
  #define ADC_MAX    1023
#elif defined(ARDUINO_AVR_NANO)
  #define BOARD_NAME "Nano"
  #define LOGIC_MV   5000
  #define ADC_MAX    1023
#elif defined(ARDUINO_ARCH_ESP32)
  #define BOARD_NAME "ESP32"
  #define LOGIC_MV   3300
  #define ADC_MAX    4095
#else
  #error "Unknown board. Add it to bench.h."
#endif

// ------------------------------------------------------------ pin roles
// Uno R3, Uno R4, Nano: D0-D1 serial, D2-D7 inputs, D8-D13 outputs.
#if defined(ARDUINO_ARCH_ESP32)
  const uint8_t BENCH_AI[] = { 36, 39, 34, 35 };
  const uint8_t BENCH_DI[] = { 16, 17, 18, 19, 21, 22 };
  const uint8_t BENCH_DO[] = { 23, 25, 26, 27, 32, 33 };
#else
  const uint8_t BENCH_AI[] = { A0, A1, A2, A3 };
  const uint8_t BENCH_DI[] = { 2, 3, 4, 5, 6, 7 };
  const uint8_t BENCH_DO[] = { 8, 9, 10, 11, 12, 13 };
#endif
const uint8_t BENCH_AI_N = sizeof(BENCH_AI);
const uint8_t BENCH_DI_N = sizeof(BENCH_DI);
const uint8_t BENCH_DO_N = sizeof(BENCH_DO);

inline long toMillivolts(int raw) {
  return (long)raw * LOGIC_MV / ADC_MAX;
}

// ------------------------------------------------------------ scheduler
struct Task {
  uint32_t period;        // milliseconds between runs
  uint32_t last;          // when it last ran
  void (*run)();          // the job
};

uint32_t benchScanCount  = 0;   // scans in the current second
uint32_t benchScanMaxUs  = 0;   // longest scan in the current second
uint32_t benchScansPerS  = 0;   // last full second
uint32_t benchLastMaxUs  = 0;   // last full second
uint32_t benchStatsLast  = 0;
uint32_t benchScanStart  = 0;

// Call first in loop(). Runs every task that is due.
inline void runTasks(Task *tasks, uint8_t count) {
  benchScanStart = micros();
  uint32_t now = millis();
  for (uint8_t i = 0; i < count; i++) {
    if (now - tasks[i].last >= tasks[i].period) {
      tasks[i].last += tasks[i].period;
      tasks[i].run();
    }
  }
}

// Call last in loop(). Closes the scan and keeps the statistics.
inline void endScan() {
  benchScanCount++;
  uint32_t dt = micros() - benchScanStart;
  if (dt > benchScanMaxUs) benchScanMaxUs = dt;
  uint32_t now = millis();
  if (now - benchStatsLast >= 1000) {
    benchStatsLast += 1000;
    benchScansPerS = benchScanCount;
    benchLastMaxUs = benchScanMaxUs;
    benchScanCount = 0;
    benchScanMaxUs = 0;
  }
}

// --------------------------------------------------------------- banner
inline void banner() {
  Serial.println(F(SITE_NAME));
  Serial.println(F(FW_NAME "  v" FW_VERSION));
  Serial.println(F("built " __DATE__ " " __TIME__));
  Serial.print(F("board "));
  Serial.println(F(BOARD_NAME));
}

// -------------------------------------------------------------- console
// The sketch may add its own commands: write a function
//   bool appCommand(char *cmd)   returning true if it handled cmd,
// and set  benchAppCommand = appCommand;  in setup().
bool (*benchAppCommand)(char *cmd) = nullptr;

char    benchLine[32];
uint8_t benchLen = 0;

inline bool isBenchOutput(int pin) {
  for (uint8_t i = 0; i < BENCH_DO_N; i++) {
    if (BENCH_DO[i] == pin) return true;
  }
  return false;
}

inline void runCommand(char *cmd) {
  if (benchAppCommand && benchAppCommand(cmd)) return;
  if (strcmp(cmd, "ai") == 0) {
    for (uint8_t i = 0; i < BENCH_AI_N; i++) {
      Serial.print(F("AI"));  Serial.print(i);
      Serial.print('=');      Serial.print(analogRead(BENCH_AI[i]));
      Serial.print(F("  "));
    }
    Serial.println();
  } else if (strcmp(cmd, "di") == 0) {
    for (uint8_t i = 0; i < BENCH_DI_N; i++) {
      Serial.print('D');  Serial.print(BENCH_DI[i]);
      Serial.print('=');  Serial.print(digitalRead(BENCH_DI[i]));
      Serial.print(F("  "));
    }
    Serial.println();
  } else if (strncmp(cmd, "do ", 3) == 0) {
    int pin = 0, val = 0;
    bool ok = sscanf(cmd + 3, "%d %d", &pin, &val) == 2;
    if (ok && isBenchOutput(pin)) {
      pinMode(pin, OUTPUT);
      digitalWrite(pin, val ? HIGH : LOW);
    } else {
      Serial.println(F("usage: do <output pin> <0|1>"));
    }
  } else if (strcmp(cmd, "ver") == 0) {
    Serial.println(F(FW_NAME "  v" FW_VERSION));
  } else if (strcmp(cmd, "scan") == 0) {
    Serial.print(F("scans/s "));   Serial.print(benchScansPerS);
    Serial.print(F("  max us "));  Serial.println(benchLastMaxUs);
  } else if (cmd[0] != '\0') {
    Serial.println(F("commands: ai  di  do <pin> <0|1>  ver  scan"));
  }
}

// Call every scan. Never waits.
inline void pollConsole() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\r') continue;                 // ignore carriage return
    if (c == '\n') {                         // end of line: act on it
      benchLine[benchLen] = '\0';
      runCommand(benchLine);
      benchLen = 0;
      Serial.print(F("> "));
    } else if (benchLen < sizeof(benchLine) - 1) {
      benchLine[benchLen++] = c;             // room left: keep it
    }                                        // no room: drop it
  }
}

inline void benchBegin() {
  Serial.begin(115200);
  while (!Serial && millis() < 3000) { }     // native USB boards
  banner();
  Serial.print(F("> "));
}

#endif
