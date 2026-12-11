// p051-totalizer: gallons pumped, from the flow signal and from the
// meter pulses, kept in a form that does not lose counts.
// 101 Arduino SCADA Projects, Project 51. Board: Uno R3.
// Bench: Part V wiring. The simulator on FT_100 sets the flow.
//   Jumper D11 to D2: D11 is the test pulse source for FQ_100.
// Console: "tot" prints the totals, "set <gallons>" presets them,
//   "gen <Hz>" starts the pulse source (0 stops it).
#include "config.h"
#include "bench.h"
#include "inputs.h"
#include "outputs.h"
#include "analog.h"
#include "ads1115.h"
#include "loop420.h"
#include "logic.h"
#include "station.h"

const uint8_t PIN_PULSE_IN     = 2;
const float   CUTOFF_GPM       = 10.0;     // 2 percent of range
const float   PULSES_PER_GAL   = 10.0;

Totalizer good    = { 0, 0.0 };            // the right way
float     naive   = 0.0;                   // one float, for comparison
bool      held    = false;                 // true while FT_100 is bad

volatile uint32_t pulses = 0;
uint32_t pulseBase = 0;                    // pulses at the last preset

void onPulse() {
  pulses++;
}

void control() {                       // 100 ms task
  stationAnalogs();
  held = !aiGood(FT);
  float gpm = AI[FT].value;
  if (held || gpm < CUTOFF_GPM) return;    // no flow, or no idea
  float gallons = gpm / 60.0 * 0.1;        // this tenth of a second
  totAdd(good, gallons);
  naive += gallons;
}

Task tasks[] = {
  {  10, 0, stationInputs },
  { 100, 0, control       },
  {   5, 0, stationAlive  },           // last: proof of life for KH
};
const uint8_t TASK_N = sizeof(tasks) / sizeof(tasks[0]);

bool appCommand(char *cmd) {
  if (strcmp(cmd, "tot") == 0) {
    noInterrupts();
    uint32_t c = pulses;
    interrupts();
    Serial.print(F("FQ_100 analog "));  Serial.print(good.whole);
    Serial.print(held ? F(" gal HELD") : F(" gal"));
    Serial.print(F("   float "));       Serial.print(naive, 0);
    Serial.print(F("   pulses "));
    Serial.print((uint32_t)((c - pulseBase) / PULSES_PER_GAL));
    Serial.println(F(" gal"));
    return true;
  }
  if (strncmp(cmd, "set ", 4) == 0) {
    good.whole = strtoul(cmd + 4, nullptr, 10);
    good.part  = 0.0;
    naive      = good.whole;
    noInterrupts();
    pulseBase = pulses;
    interrupts();
    return true;
  }
  if (strncmp(cmd, "gen ", 4) == 0) {
    int hz = atoi(cmd + 4);
    if (hz >= 31) tone(PIN_PULSE_OUT, hz);
    else          noTone(PIN_PULSE_OUT);
    return true;
  }
  return false;
}

void setup() {
  stationBegin();
  pinMode(PIN_PULSE_IN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_PULSE_IN), onPulse, FALLING);
  benchAppCommand = appCommand;
  benchBegin();
}

void loop() {
  runTasks(tasks, TASK_N);
  pollConsole();
  endScan();
}
