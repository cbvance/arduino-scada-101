// logic.h - control logic blocks for 101 Arduino SCADA Projects.
// Introduced in Project 43. Include after inputs.h and outputs.h.
// Each block is a struct that holds its own memory and a function that
// is called once a scan. Blocks and the project that explains them:
//   Pump       state machine for one pump           Project 43
//   Ton, Tof   on-delay and off-delay timers        Project 44
//   Duty       lead and lag alternation             Project 45
//   Pid        PID controller                       Projects 46, 47
//   AnaAlarm   alarm with deadband and delay        Project 50
//   Totalizer  a total that does not lose counts    Project 51
#ifndef LOGIC_H
#define LOGIC_H
#include <Arduino.h>

// --------------------------------------------------------------- timers
// Times are in milliseconds. Subtracting two unsigned times gives the
// right answer even when millis() rolls over after 49.7 days.
struct Ton {                 // on-delay: q after in has been true for preset
  uint32_t preset;
  uint32_t start;
  bool     timing;
  bool     q;
};

inline bool tonUpdate(Ton &t, bool in) {
  if (!in) {
    t.timing = false;
    t.q      = false;
  } else if (!t.timing) {
    t.timing = true;
    t.start  = millis();
    t.q      = (t.preset == 0);
  } else if (!t.q && millis() - t.start >= t.preset) {
    t.q = true;
  }
  return t.q;
}

struct Tof {                 // off-delay: q stays true for preset after in
  uint32_t preset;
  uint32_t start;
  bool     timing;
  bool     q;
};

inline bool tofUpdate(Tof &t, bool in) {
  if (in) {
    t.q      = true;
    t.timing = false;
  } else if (t.q && !t.timing) {
    t.timing = true;
    t.start  = millis();
  } else if (t.q && millis() - t.start >= t.preset) {
    t.q      = false;
    t.timing = false;
  }
  return t.q;
}

// ----------------------------------------------------------------- pump
enum PumpState : uint8_t { P_STOPPED, P_STARTING, P_RUNNING, P_STOPPING, P_FAULT };
enum PumpFault : uint8_t { PF_NONE, PF_FAIL_TO_START, PF_RUN_LOST, PF_FAIL_TO_STOP, PF_TRIP };

const uint32_t PUMP_PROOF_MS = 2000;   // time allowed for the feedback

struct Pump {
  const char *name;
  PumpState   state;
  PumpFault   fault;
  bool        request;       // what the logic wants: true = run
  uint32_t    since;         // when the present state was entered
};

inline void pumpEnter(Pump &p, PumpState s) {
  p.state = s;
  p.since = millis();
}

inline void pumpFail(Pump &p, PumpFault f) {
  p.fault   = f;
  p.request = false;                   // a fault cancels the request
  pumpEnter(p, P_FAULT);
}

// Call every 100 ms with the run feedback. Returns the output command.
inline bool pumpStep(Pump &p, bool running) {
  bool late = millis() - p.since >= PUMP_PROOF_MS;
  switch (p.state) {
    case P_STOPPED:
      if (p.request) pumpEnter(p, P_STARTING);
      break;
    case P_STARTING:
      if (!p.request)   pumpEnter(p, P_STOPPING);
      else if (running) pumpEnter(p, P_RUNNING);
      else if (late)    pumpFail(p, PF_FAIL_TO_START);
      break;
    case P_RUNNING:
      if (!p.request)    pumpEnter(p, P_STOPPING);
      else if (!running) pumpFail(p, PF_RUN_LOST);
      break;
    case P_STOPPING:
      if (!running)  pumpEnter(p, P_STOPPED);
      else if (late) pumpFail(p, PF_FAIL_TO_STOP);
      break;
    case P_FAULT:
      p.request = false;               // stays here until pumpReset
      break;
  }
  return p.state == P_STARTING || p.state == P_RUNNING;
}

inline void pumpTrip(Pump &p) {
  if (p.state != P_FAULT) pumpFail(p, PF_TRIP);
}

inline void pumpReset(Pump &p) {
  if (p.state == P_FAULT) {
    p.fault = PF_NONE;
    pumpEnter(p, P_STOPPED);
  }
}

inline void pumpPrint(const Pump &p) {
  Serial.print(p.name);
  switch (p.state) {
    case P_STOPPED:  Serial.print(F(" STOPPED"));  break;
    case P_STARTING: Serial.print(F(" STARTING")); break;
    case P_RUNNING:  Serial.print(F(" RUNNING"));  break;
    case P_STOPPING: Serial.print(F(" STOPPING")); break;
    case P_FAULT:    Serial.print(F(" FAULT"));    break;
  }
  switch (p.fault) {
    case PF_NONE:          break;
    case PF_FAIL_TO_START: Serial.print(F(" FAIL TO START")); break;
    case PF_RUN_LOST:      Serial.print(F(" RUN LOST"));      break;
    case PF_FAIL_TO_STOP:  Serial.print(F(" FAIL TO STOP"));  break;
    case PF_TRIP:          Serial.print(F(" TRIPPED"));       break;
  }
  Serial.println();
}

// ----------------------------------------------------------------- duty
// Two pumps on one level. The lead starts at startLead, the lag joins
// at startLag, both stop at stopAll, and the lead changes each cycle.
struct Duty {
  float   startLead, startLag, stopAll;
  uint8_t lead;              // 0 or 1: which pump is lead this cycle
  bool    runLead, runLag;   // latched calls, cleared at stopAll
  Ton     leadDelay, lagDelay;
  bool    want[2];           // result: which pumps should run
};

inline void dutyStep(Duty &d, float level, bool avail0, bool avail1) {
  bool avail[2] = { avail0, avail1 };
  bool callLead = tonUpdate(d.leadDelay, level >= d.startLead);
  bool callLag  = tonUpdate(d.lagDelay,  level >= d.startLag);
  if (level <= d.stopAll) {
    if (d.runLead) d.lead = 1 - d.lead;      // alternate for next time
    d.runLead = false;
    d.runLag  = false;
  } else {
    if (callLead) d.runLead = true;
    if (callLag)  d.runLag  = true;
  }
  uint8_t first  = avail[d.lead] ? d.lead : (uint8_t)(1 - d.lead);
  uint8_t second = 1 - first;
  d.want[0] = false;
  d.want[1] = false;
  if (d.runLead && avail[first])  d.want[first]  = true;
  if (d.runLag  && avail[second]) d.want[second] = true;
}

// ------------------------------------------------------------------ pid
// Works in percent: sp and pv in percent of span, out in percent.
// reverse = false: output rises when pv is above sp (pump down a well).
// reverse = true:  output rises when pv is below sp (a heater).
// kc is gain, ti and td are in seconds. td = 0 gives a PI controller.
struct Pid {
  float kc, ti, td;
  bool  reverse;
  float outLo, outHi;
  bool  automatic;
  float integral;
  float lastPv;
  float out;
};

inline float pidUpdate(Pid &c, float sp, float pv, float dt) {
  float e = c.reverse ? (sp - pv) : (pv - sp);
  if (!c.automatic) {
    c.integral = c.out - c.kc * e;     // track: no bump on return to auto
    c.lastPv   = pv;
    return c.out;
  }
  float p   = c.kc * e;
  float dpv = (pv - c.lastPv) / dt;    // derivative on pv, not on error
  float d   = c.kc * c.td * (c.reverse ? -dpv : dpv);
  float inc = c.kc * e * dt / c.ti;
  float u   = p + c.integral + d;
  if (u > c.outHi) {
    u = c.outHi;
    if (inc < 0) c.integral += inc;    // at the limit: integrate only back
  } else if (u < c.outLo) {
    u = c.outLo;
    if (inc > 0) c.integral += inc;
  } else {
    c.integral += inc;
  }
  c.lastPv = pv;
  c.out    = u;
  return u;
}

// ---------------------------------------------------------------- alarm
struct AnaAlarm {
  const char *name;
  bool     high;             // true: alarm at or above limit
  float    limit;
  float    deadband;         // must come back this far to clear
  Ton      delay;            // must stay beyond the limit this long
  bool     active;
  uint16_t count;            // activations since cleared
};

inline bool alarmUpdate(AnaAlarm &a, float pv, bool pvGood) {
  if (!pvGood) {                       // never alarm on a bad value
    tonUpdate(a.delay, false);
    return a.active;                   // hold what it was
  }
  bool beyond  = a.high ? (pv >= a.limit) : (pv <= a.limit);
  bool cleared = a.high ? (pv < a.limit - a.deadband)
                        : (pv > a.limit + a.deadband);
  if (!a.active) {
    if (tonUpdate(a.delay, beyond)) {
      a.active = true;
      a.count++;
    }
  } else if (cleared) {
    a.active = false;
    tonUpdate(a.delay, false);
  }
  return a.active;
}

// ------------------------------------------------------------ totalizer
// Whole units in an integer, the fraction in a float. A single float
// stops counting small additions once the total is large.
struct Totalizer {
  uint32_t whole;
  float    part;
};

inline void totAdd(Totalizer &t, float amount) {
  t.part += amount;
  if (t.part >= 1.0) {
    uint32_t n = (uint32_t)t.part;
    t.whole += n;
    t.part  -= n;
  }
}

#endif
