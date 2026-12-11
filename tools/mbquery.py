#!/usr/bin/env python3
"""mbquery.py - one Modbus RTU request from the PC, through a USB to
RS-485 adapter. 101 Arduino SCADA Projects, Project 57.

A second, independent client. A server tested only against the client
its own author wrote can pass with the same mistake in both.

Needs pyserial:   pip install pyserial

  python mbquery.py PORT ID FUNCTION ADDRESS VALUE [VALUE ...]

  python mbquery.py COM5 1 4 0 30         read 30 input registers
  python mbquery.py COM5 1 3 0 8          read 8 holding registers
  python mbquery.py COM5 1 2 0 8          read 8 discrete inputs
  python mbquery.py COM5 1 6 5 500        write holding register 5 = 500
  python mbquery.py COM5 1 5 1 1          write coil 1 on
  python mbquery.py COM5 1 16 0 800 1000  write registers 0 and 1

PORT is COM5 on Windows, /dev/ttyUSB0 on Linux. Addresses start at 0.
Options: --baud 9600   --timeout 0.5
"""
import argparse
import struct
import sys
import time

EXCEPTIONS = {1: "01 ILLEGAL FUNCTION", 2: "02 ILLEGAL DATA ADDRESS",
              3: "03 ILLEGAL DATA VALUE", 4: "04 SERVER FAILURE",
              10: "0A GATEWAY PATH", 11: "0B GATEWAY TARGET"}


def crc16(data):
    crc = 0xFFFF
    for byte in data:
        crc ^= byte
        for _ in range(8):
            crc = (crc >> 1) ^ 0xA001 if crc & 1 else crc >> 1
    return crc


def build_pdu(function, address, values):
    if function in (1, 2, 3, 4):
        return struct.pack(">BHH", function, address, values[0])
    if function == 5:
        return struct.pack(">BHH", 5, address, 0xFF00 if values[0] else 0)
    if function == 6:
        return struct.pack(">BHH", 6, address, values[0])
    if function == 16:
        body = b"".join(struct.pack(">H", v) for v in values)
        return struct.pack(">BHHB", 16, address, len(values), len(body)) + body
    sys.exit("function must be 1, 2, 3, 4, 5, 6 or 16")


def show(label, data):
    print(label, " ".join("%02X" % b for b in data))


def explain(function, pdu):
    """Prints what a reply PDU means."""
    if pdu[0] & 0x80:
        print("REFUSED:", EXCEPTIONS.get(pdu[1], "exception %d" % pdu[1]))
    elif function in (3, 4):
        count = pdu[1] // 2
        print(" ".join(str(v) for v in struct.unpack(">%dH" % count, pdu[2:2 + 2 * count])))
    elif function in (1, 2):
        bits = "".join(str((pdu[2 + i // 8] >> (i % 8)) & 1) for i in range(pdu[1] * 8))
        print(bits, " (first address on the left)")
    else:
        print("accepted")


def main():
    ap = argparse.ArgumentParser(description="One Modbus RTU request.")
    ap.add_argument("port")
    ap.add_argument("id", type=int)
    ap.add_argument("function", type=int)
    ap.add_argument("address", type=int)
    ap.add_argument("values", type=int, nargs="+")
    ap.add_argument("--baud", type=int, default=9600)
    ap.add_argument("--timeout", type=float, default=0.5)
    a = ap.parse_args()

    import serial                       # pyserial
    frame = bytes([a.id]) + build_pdu(a.function, a.address, a.values)
    frame += struct.pack("<H", crc16(frame))       # CRC: low byte first
    with serial.Serial(a.port, a.baud, timeout=0.05) as port:
        port.reset_input_buffer()
        show("TX", frame)
        start = time.time()
        port.write(frame)
        reply = b""
        quiet = 0
        while time.time() - start < a.timeout:
            chunk = port.read(64)
            if chunk:
                reply += chunk
                quiet = 0
            elif reply:
                quiet += 1
                if quiet >= 2:          # 100 ms of silence: frame is over
                    break
    if not reply:
        sys.exit("NO ANSWER in %.1f s" % a.timeout)
    show("RX", reply)
    if len(reply) < 5 or crc16(reply[:-2]) != struct.unpack("<H", reply[-2:])[0]:
        sys.exit("BAD CRC")
    explain(a.function, reply[1:-2])


if __name__ == "__main__":
    main()
