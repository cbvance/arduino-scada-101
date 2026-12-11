// watchdog.h - the watchdog timer inside the microcontroller.
// 101 Arduino SCADA Projects, Part IX. For the Uno R3 and Nano
// (ATmega328P) and the Uno R4.
//
// The watchdog is a timer that the program must reset before it runs
// out. If the program stops doing so, the timer resets the processor.
// Three rules make it worth having.
//   It is reset in one place, and only when every task that matters
//   has run since the last time. A watchdog reset from a timer
//   interrupt proves that interrupts work, and nothing else.
//   After a reset the program finds out why it started, and says.
//   A reset is counted. One a year is an event. One a day is a fault.
//
// On the ATmega328P the watchdog gives a warning first: an interrupt
// one period before the reset. The handler below uses it to leave a
// note in memory that start-up does not clear (".noinit"), saying
// that the watchdog bit and which task was running. The reset cause
// register, MCUSR, is also read, but the bootloader of many Uno R3
// boards clears it before the sketch starts, so it is not relied on.
#ifndef WATCHDOG_H
#define WATCHDOG_H

#if defined(__AVR__)
  #include <avr/wdt.h>
  #include <avr/interrupt.h>
#elif defined(ARDUINO_UNOR4_WIFI) || defined(ARDUINO_UNOR4_MINIMA)
  #include <WDT.h>
  #ifndef WD_TIMEOUT_MS
  #define WD_TIMEOUT_MS 4000         // the R4 allows up to 5592
  #endif
#endif

const uint32_t WD_MARK = 0x57444F47;   // "WDOG"
struct WdNote {
  uint32_t mark;             // WD_MARK: this memory has been set up
  uint32_t bitten;           // WD_MARK: the watchdog warning fired
  uint8_t  where;            // the task that was running
  uint8_t  bites;            // watchdog resets since power came on
};
#if defined(__AVR__) || defined(WD_TEST_NOINIT)
WdNote wdNote __attribute__((section(".noinit")));
#else
WdNote wdNote;               // cleared at every start on other boards
#endif

enum WdCause : uint8_t { WC_POWER, WC_WATCHDOG, WC_BROWNOUT, WC_RESET, WC_UNKNOWN };
const char *const WD_CAUSE[] = { "POWER ON", "WATCHDOG", "BROWNOUT", "RESET PIN", "UNKNOWN" };

WdCause  wdCause = WC_UNKNOWN;
uint8_t  wdWhere = 0;        // where the last bite found the program
bool     wdNoted = false;    // the warning left its note: wdWhere is known
uint8_t  wdNeed = 0, wdSeen = 0;
uint32_t wdResets = 0;       // times the timer has been reset: proof of life
bool     wdArmed = false;

#if defined(__AVR__)
// The warning, one period before the reset. Keep it to one line: the
// program is, by definition, not well.
ISR(WDT_vect) { wdNote.bitten = WD_MARK; }
#endif

// Call first in setup(): finds out why the program started.
inline void wdWhy() {
  uint8_t flags = 0;
#if defined(__AVR__)
  flags = MCUSR;
  MCUSR = 0;
  wdt_disable();                       // a bite leaves the timer running
#endif
  bool warm = wdNote.mark == WD_MARK;  // memory kept: power was not lost
  if (!warm) { wdNote.bites = 0; wdNote.where = 0; wdNote.bitten = 0; }
  if (warm && wdNote.bitten == WD_MARK) {
    wdCause = WC_WATCHDOG;
    wdNoted = true;
    wdWhere = wdNote.where;
    if (wdNote.bites < 255) wdNote.bites++;
  }
#if defined(__AVR__)
  else if (flags & (1 << WDRF))  wdCause = WC_WATCHDOG;
  else if (flags & (1 << BORF))  wdCause = WC_BROWNOUT;
  else if (flags & (1 << PORF))  wdCause = WC_POWER;
  else if (flags & (1 << EXTRF)) wdCause = WC_RESET;
  else                           wdCause = warm ? WC_RESET : WC_POWER;
#else
  else                           wdCause = WC_UNKNOWN;
#endif
  wdNote.mark = WD_MARK;
  wdNote.bitten = 0;
}

// Call last in setup(). need: one bit for each task that must run.
inline void wdArm(uint8_t need) {
  wdNeed = need;
  wdSeen = 0;
#if defined(__AVR__)
  wdt_enable(WDTO_1S);                 // warning at 1 s, reset at 2 s
  WDTCSR |= (1 << WDIE);
  wdArmed = true;
#elif defined(ARDUINO_UNOR4_WIFI) || defined(ARDUINO_UNOR4_MINIMA)
  wdArmed = WDT.begin(WD_TIMEOUT_MS);
#endif
}

// A task calls this when it starts, and wdDone() when it has finished.
inline void wdIn(uint8_t task)   { wdNote.where = task + 1; }
inline void wdDone(uint8_t task) { wdSeen |= (1 << task); wdNote.where = 0; }

// Call every scan. The timer is reset only if every needed task has
// finished since the last reset. One stuck task is enough to bite.
inline void wdKick() {
  if ((wdSeen & wdNeed) != wdNeed) return;
  wdSeen = 0;
  wdResets++;
#if defined(__AVR__)
  wdt_reset();
#elif defined(ARDUINO_UNOR4_WIFI) || defined(ARDUINO_UNOR4_MINIMA)
  if (wdArmed) WDT.refresh();
#endif
}

inline void wdPrint() {
  Serial.print(F("started by "));      Serial.print(WD_CAUSE[wdCause]);
  if (wdCause == WC_WATCHDOG && wdNoted) {
    Serial.print(F(", in task "));
    if (wdWhere) Serial.print(wdWhere - 1);
    else         Serial.print(F("none: between tasks"));
  }
  Serial.print(F("  bites since power on ")); Serial.print(wdNote.bites);
  Serial.print(F("  timer resets "));         Serial.print(wdResets);
  Serial.println(wdArmed ? F("  armed") : F("  NOT ARMED"));
}

#endif
