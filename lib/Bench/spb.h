// spb.h - the Sparkplug B payload, written and read by hand. The
// payload is a Google Protocol Buffers message. This file encodes the
// part of it an edge node needs and decodes the part a command uses.
// Explained in Projects 71 and 72. No library.
//
// Protocol Buffers in one paragraph: a message is a run of fields.
// Each field starts with a key, (field number << 3) | wire type.
// Wire type 0 is a varint: 7 bits to a byte, low bits first, top bit
// set on every byte but the last. Type 5 is 4 bytes, type 1 is 8
// bytes, both low byte first. Type 2 is a length (a varint) and then
// that many bytes: a string, or another message inside this one.
//
// The Sparkplug B payload:
//   1 timestamp (varint)   2 metric (message, repeated)   3 seq (varint)
// A metric:
//   1 name (string)   2 alias   3 timestamp   4 datatype   5 is_historical
//   10 int_value   11 long_value   12 float_value (4 bytes)
//   13 double_value (8 bytes)   14 boolean_value   15 string_value
#ifndef SPB_H
#define SPB_H

// Sparkplug data types used here.
const uint8_t SPB_INT32 = 3, SPB_INT64 = 4, SPB_FLOAT = 9, SPB_BOOLEAN = 11, SPB_STRING = 12;

struct PbBuf {
  uint8_t *p;
  uint16_t len, cap;
  bool     overflow;
};

inline void pbByte(PbBuf &b, uint8_t v) {
  if (b.len < b.cap) b.p[b.len++] = v;
  else               b.overflow = true;
}
inline void pbVarint(PbBuf &b, uint64_t v) {
  while (v >= 0x80) {
    pbByte(b, (uint8_t)v | 0x80);
    v >>= 7;
  }
  pbByte(b, (uint8_t)v);
}
inline void pbKey(PbBuf &b, uint8_t field, uint8_t wire) {
  pbVarint(b, ((uint16_t)field << 3) | wire);
}
inline void pbUint(PbBuf &b, uint8_t field, uint64_t v) {
  pbKey(b, field, 0);
  pbVarint(b, v);
}
inline void pbFloat(PbBuf &b, uint8_t field, float f) {
  uint32_t u;
  memcpy(&u, &f, 4);
  pbKey(b, field, 5);
  for (uint8_t i = 0; i < 4; i++) pbByte(b, u >> (8 * i));   // low byte first
}
inline void pbString(PbBuf &b, uint8_t field, const char *s) {
  uint16_t n = strlen(s);
  pbKey(b, field, 2);
  pbVarint(b, n);
  for (uint16_t i = 0; i < n; i++) pbByte(b, s[i]);
}

// ------------------------------------------------------------ encoding
struct SpbMetric {
  const char *name;          // null in a DATA message: the alias is enough
  uint16_t    alias;         // 0 = none
  uint64_t    timestamp;     // ms since 1970 UTC
  uint8_t     datatype;
  bool        historical;
  double      number;        // for INT32, INT64, FLOAT, BOOLEAN
  const char *text;          // for STRING
};

inline void spbBegin(PbBuf &b, uint8_t *storage, uint16_t cap, uint64_t timestamp) {
  b.p = storage;
  b.cap = cap;
  b.len = 0;
  b.overflow = false;
  pbUint(b, 1, timestamp);
}

// A metric is a message inside the payload, so it is built in its own
// small buffer first: its length has to be written in front of it.
inline void spbAdd(PbBuf &b, const SpbMetric &m) {
  uint8_t tmp[96];
  PbBuf   t = { tmp, 0, sizeof(tmp), false };
  if (m.name)       pbString(t, 1, m.name);
  if (m.alias)      pbUint(t, 2, m.alias);
  pbUint(t, 3, m.timestamp);
  pbUint(t, 4, m.datatype);
  if (m.historical) pbUint(t, 5, 1);
  switch (m.datatype) {
    // A negative Int32 travels as its 32-bit two's complement.
    case SPB_INT32:   pbUint(t, 10, (uint32_t)(int32_t)m.number); break;
    case SPB_INT64:   pbUint(t, 11, (uint64_t)(int64_t)m.number); break;
    case SPB_FLOAT:   pbFloat(t, 12, (float)m.number);            break;
    case SPB_BOOLEAN: pbUint(t, 14, m.number != 0 ? 1 : 0);       break;
    case SPB_STRING:  pbString(t, 15, m.text ? m.text : "");      break;
  }
  if (t.overflow) { b.overflow = true; return; }
  pbKey(b, 2, 2);
  pbVarint(b, t.len);
  for (uint16_t i = 0; i < t.len; i++) pbByte(b, tmp[i]);
}

// seq is written even when it is 0. A birth must carry seq 0, and a
// field left out is not the same as a field that says zero.
inline void spbEnd(PbBuf &b, uint8_t seq) {
  pbUint(b, 3, seq);
}

// ------------------------------------------------------------ decoding
// Enough to read a command: for each metric, its name or alias and
// its value as a number.
struct SpbValue {
  char     name[40];
  uint16_t alias;
  uint8_t  datatype;
  double   number;
  bool     hasValue;
};

struct PbIn {
  const uint8_t *p;
  uint16_t len, at;
  bool     bad;
};
inline uint64_t pbGetVarint(PbIn &in) {
  uint64_t v = 0;
  uint8_t  shift = 0;
  while (in.at < in.len && shift < 64) {
    uint8_t b = in.p[in.at++];
    v |= (uint64_t)(b & 0x7F) << shift;
    if (!(b & 0x80)) return v;
    shift += 7;
  }
  in.bad = true;
  return 0;
}
// Steps over a field this code does not use.
inline void pbSkip(PbIn &in, uint8_t wire) {
  uint32_t n = 0;
  if (wire == 0)      { pbGetVarint(in); return; }
  else if (wire == 1) n = 8;
  else if (wire == 5) n = 4;
  else if (wire == 2) n = pbGetVarint(in);
  else                in.bad = true;
  if (in.at + n > in.len) in.bad = true;
  else                    in.at += n;
}

inline void spbParseMetric(const uint8_t *p, uint16_t len, SpbValue &v) {
  PbIn in = { p, len, 0, false };
  memset(&v, 0, sizeof(v));
  while (in.at < in.len && !in.bad) {
    uint16_t key   = pbGetVarint(in);
    uint8_t  field = key >> 3, wire = key & 7;
    if (field == 1 && wire == 2) {
      uint16_t n = pbGetVarint(in);
      if (in.at + n > in.len) { in.bad = true; break; }
      uint16_t c = n < sizeof(v.name) - 1 ? n : sizeof(v.name) - 1;
      memcpy(v.name, in.p + in.at, c);
      in.at += n;
    } else if (field == 2 && wire == 0) {
      v.alias = pbGetVarint(in);
    } else if (field == 4 && wire == 0) {
      v.datatype = pbGetVarint(in);
    } else if ((field == 10 || field == 11 || field == 14) && wire == 0) {
      uint64_t u = pbGetVarint(in);
      v.number   = field == 10 ? (double)(int32_t)(uint32_t)u : (double)(int64_t)u;
      v.hasValue = true;
    } else if (field == 12 && wire == 5 && in.at + 4 <= in.len) {
      float f;
      memcpy(&f, in.p + in.at, 4);                 // low byte first, as here
      in.at += 4;
      v.number   = f;
      v.hasValue = true;
    } else if (field == 13 && wire == 1 && in.at + 8 <= in.len) {
      double d;
      memcpy(&d, in.p + in.at, 8);
      in.at += 8;
      v.number   = d;
      v.hasValue = true;
    } else {
      pbSkip(in, wire);
    }
  }
  if (in.bad) v.hasValue = false;
}

// Calls each(metric) for every metric in a payload. False if the
// bytes are not a well formed payload.
inline bool spbParse(const uint8_t *p, uint16_t len, void (*each)(const SpbValue &)) {
  PbIn in = { p, len, 0, false };
  SpbValue v;
  while (in.at < in.len && !in.bad) {
    uint16_t key   = pbGetVarint(in);
    uint8_t  field = key >> 3, wire = key & 7;
    if (field == 2 && wire == 2) {
      uint16_t n = pbGetVarint(in);
      if (in.at + n > in.len) return false;
      spbParseMetric(in.p + in.at, n, v);
      in.at += n;
      each(v);
    } else {
      pbSkip(in, wire);
    }
  }
  return !in.bad;
}

#endif
