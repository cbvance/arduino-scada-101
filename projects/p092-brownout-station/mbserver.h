// mbserver.h - answers one Modbus request. It knows the eight function
// codes and the rules for refusing. It knows nothing about the wire:
// the same function serves RTU (mbrtu.h) and TCP (mbtcp.h).
// Explained in Projects 57, 60, and 61. Include after modbus.h.
//
// The sketch owns the data. It supplies these six functions, which
// are the register map (for the station they are in stationmap.h):
bool    mbGetBit(MbTable t, uint16_t addr, bool &v);      // false: no
bool    mbGetReg(MbTable t, uint16_t addr, uint16_t &v);  // such address
void    mbBeginWrite();                    // a write request starts
uint8_t mbSetCoil(uint16_t addr, bool v);  // stage one value; returns
uint8_t mbSetReg(uint16_t addr, uint16_t v);   // 0 or an exception code
uint8_t mbCommit();                        // check the whole, then apply
#ifndef MBSERVER_H
#define MBSERVER_H

inline uint16_t mbRefuse(uint8_t *pdu, uint8_t code) {
  pdu[0] |= 0x80;                      // function code with the top bit
  pdu[1]  = code;
  return 2;
}

// pdu holds a request of n bytes. The reply is built in the same
// buffer and its length returned. The order of the checks is the
// order the specification gives: function, quantity, address, action.
inline uint16_t mbServe(uint8_t *pdu, uint16_t n) {
  uint8_t  fc   = pdu[0];
  uint16_t addr = (n >= 3) ? be16(pdu + 1) : 0;
  uint16_t qty  = (n >= 5) ? be16(pdu + 3) : 0;
  uint8_t  e    = EX_NONE;

  switch (fc) {
    case FC_READ_COILS:
    case FC_READ_DISCRETE: {
      if (n != 5 || qty < 1 || qty > MB_MAX_BITS) return mbRefuse(pdu, EX_VALUE);
      if ((uint32_t)addr + qty > 65536UL)         return mbRefuse(pdu, EX_ADDRESS);
      MbTable t     = (fc == FC_READ_COILS) ? T_COIL : T_DISCRETE;
      uint8_t bytes = (qty + 7) / 8;
      memset(pdu + 2, 0, bytes);
      for (uint16_t i = 0; i < qty; i++) {
        bool v;
        if (!mbGetBit(t, addr + i, v)) return mbRefuse(pdu, EX_ADDRESS);
        if (v) pdu[2 + i / 8] |= 1 << (i % 8);     // first bit is bit 0
      }
      pdu[1] = bytes;
      return 2 + bytes;
    }
    case FC_READ_HOLDING:
    case FC_READ_INPUT: {
      if (n != 5 || qty < 1 || qty > MB_MAX_REGS) return mbRefuse(pdu, EX_VALUE);
      if ((uint32_t)addr + qty > 65536UL)         return mbRefuse(pdu, EX_ADDRESS);
      MbTable t = (fc == FC_READ_HOLDING) ? T_HOLDING : T_INPUT;
      for (uint16_t i = 0; i < qty; i++) {
        uint16_t v;
        if (!mbGetReg(t, addr + i, v)) return mbRefuse(pdu, EX_ADDRESS);
        put16(pdu + 2 + 2 * i, v);
      }
      pdu[1] = qty * 2;
      return 2 + qty * 2;
    }
    case FC_WRITE_COIL:
      if (n != 5 || (qty != 0xFF00 && qty != 0x0000)) return mbRefuse(pdu, EX_VALUE);
      mbBeginWrite();
      e = mbSetCoil(addr, qty == 0xFF00);
      if (!e) e = mbCommit();
      return e ? mbRefuse(pdu, e) : 5;             // the reply is an echo
    case FC_WRITE_REG:
      if (n != 5) return mbRefuse(pdu, EX_VALUE);
      mbBeginWrite();
      e = mbSetReg(addr, qty);                     // bytes 3-4: the value
      if (!e) e = mbCommit();
      return e ? mbRefuse(pdu, e) : 5;
    case FC_WRITE_COILS: {
      if (n < 7 || qty < 1 || qty > MB_MAX_BITS || pdu[5] != (qty + 7) / 8
          || n != (uint16_t)(6 + pdu[5]))          return mbRefuse(pdu, EX_VALUE);
      if ((uint32_t)addr + qty > 65536UL)          return mbRefuse(pdu, EX_ADDRESS);
      mbBeginWrite();
      for (uint16_t i = 0; i < qty && !e; i++) {
        e = mbSetCoil(addr + i, pdu[6 + i / 8] & (1 << (i % 8)));
      }
      if (!e) e = mbCommit();
      return e ? mbRefuse(pdu, e) : 5;             // function, address, quantity
    }
    case FC_WRITE_REGS: {
      if (n < 8 || qty < 1 || qty > MB_MAX_WRITE || pdu[5] != qty * 2
          || n != (uint16_t)(6 + pdu[5]))          return mbRefuse(pdu, EX_VALUE);
      if ((uint32_t)addr + qty > 65536UL)          return mbRefuse(pdu, EX_ADDRESS);
      mbBeginWrite();
      for (uint16_t i = 0; i < qty && !e; i++) {
        e = mbSetReg(addr + i, be16(pdu + 6 + 2 * i));
      }
      if (!e) e = mbCommit();
      return e ? mbRefuse(pdu, e) : 5;
    }
    default:
      return mbRefuse(pdu, EX_FUNCTION);
  }
}

#endif
