#!/usr/bin/env python3
"""mbtcp.py - one Modbus TCP request from the PC. Nothing to install.
101 Arduino SCADA Projects, Projects 64 and 66.

  python mbtcp.py HOST UNIT FUNCTION ADDRESS VALUE [VALUE ...]

  python mbtcp.py 192.168.1.50 255 4 0 11     the gateway's own registers
  python mbtcp.py 192.168.1.50 1 4 0 30       the station, through it
  python mbtcp.py 192.168.1.50 2 16 0 1 450   drive: run at 45.0 Hz
  python mbtcp.py 192.168.1.50 255 5 0 1      the lamp on the board

Addresses start at 0. Options: --port 502   --timeout 2
"""
import argparse
import socket
import struct
import sys
import time

EXCEPTIONS = {1: "01 ILLEGAL FUNCTION", 2: "02 ILLEGAL DATA ADDRESS",
              3: "03 ILLEGAL DATA VALUE", 4: "04 SERVER FAILURE",
              10: "0A GATEWAY PATH", 11: "0B GATEWAY TARGET"}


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


def receive(sock, count):
    data = b""
    while len(data) < count:
        chunk = sock.recv(count - len(data))
        if not chunk:
            sys.exit("CONNECTION CLOSED by the server")
        data += chunk
    return data


def main():
    ap = argparse.ArgumentParser(description="One Modbus TCP request.")
    ap.add_argument("host")
    ap.add_argument("unit", type=int)
    ap.add_argument("function", type=int)
    ap.add_argument("address", type=int)
    ap.add_argument("values", type=int, nargs="+")
    ap.add_argument("--port", type=int, default=502)
    ap.add_argument("--timeout", type=float, default=2.0)
    a = ap.parse_args()

    pdu = build_pdu(a.function, a.address, a.values)
    transaction = int(time.time()) & 0xFFFF
    # transaction, protocol 0, bytes that follow, unit
    frame = struct.pack(">HHHB", transaction, 0, len(pdu) + 1, a.unit) + pdu
    try:
        sock = socket.create_connection((a.host, a.port), timeout=a.timeout)
    except OSError as err:
        sys.exit("NO CONNECTION: %s" % err)
    with sock:
        show("TX", frame)
        start = time.time()
        sock.sendall(frame)
        try:
            head = receive(sock, 7)
            got, protocol, follow, unit = struct.unpack(">HHHB", head)
            reply = receive(sock, follow - 1)
        except socket.timeout:
            sys.exit("NO ANSWER in %.1f s" % a.timeout)
    show("RX", head + reply)
    print("%.0f ms" % ((time.time() - start) * 1000))
    if got != transaction or protocol != 0:
        sys.exit("BAD REPLY: not the answer to this request")
    explain(a.function, reply)


if __name__ == "__main__":
    main()
