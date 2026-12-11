#!/usr/bin/env python3
"""mqtt.py - a small MQTT 3.1.1 client for the bench. Nothing to install.
101 Arduino SCADA Projects, Part VII.

  python mqtt.py sub BROKER [FILTER]        print every message (default #)
  python mqtt.py pub BROKER TOPIC TEXT      publish once   (--retain to retain)
Project 95 adds, to any command:  --cafile ca.crt --user NAME --password WORD
  (with --cafile the port becomes 8883 and the broker's certificate is checked)
  python mqtt.py spb BROKER                 print Sparkplug B, decoded
  python mqtt.py rebirth BROKER             ask the edge node for a rebirth
  python mqtt.py dcmd BROKER DEVICE NAME VALUE    write a metric of a device

BROKER is the address of the PC that runs the broker, port 1883.
Options: --group PecanFlat  --node GW1  --port 1883
"""
import argparse
import socket
import struct
import sys
import time

# ----------------------------------------------------------------- MQTT
def mq_len(n):
    out = b""
    while True:
        b, n = n & 0x7F, n >> 7
        out += bytes([b | 0x80 if n else b])
        if not n:
            return out


def mq_str(s):
    s = s.encode()
    return struct.pack(">H", len(s)) + s


def packet(kind, body):
    return bytes([kind]) + mq_len(len(body)) + body


class Client:
    def __init__(self, host, port, client_id, cafile=None, user=None, password=None):
        self.sock = socket.create_connection((host, port), timeout=5)
        if cafile:                       # Project 95: inside TLS, broker checked
            import ssl
            ctx = ssl.create_default_context(cafile=cafile)
            try:
                self.sock = ctx.wrap_socket(self.sock, server_hostname=host)
            except ssl.SSLError as e:
                sys.exit("TLS: the broker was not accepted: %s" % (getattr(e, "verify_message", "") or e.reason or e))
        flags = 0x02 | (0x80 if user else 0) | (0x40 if user and password else 0)
        body = mq_str("MQTT") + bytes([4, flags]) + struct.pack(">H", 60) + mq_str(client_id)
        if user:
            body += mq_str(user)
            if password:
                body += mq_str(password)
        self.sock.sendall(packet(0x10, body))
        try:
            kind, data = self.read()
        except OSError:
            sys.exit("the broker closed the connection without answering")
        if kind != 0x20 or data[1] != 0:
            why = {4: "bad name or password", 5: "not authorized"}.get(data[1], repr(data))
            sys.exit("the broker refused the connection: %s" % why)
        self.sock.settimeout(20)
        self.pid = 0

    def read(self):
        head = self.need(1)[0]
        length, shift = 0, 0
        while True:
            b = self.need(1)[0]
            length |= (b & 0x7F) << shift
            shift += 7
            if not b & 0x80:
                break
        return head, self.need(length)

    def need(self, n):
        data = b""
        while len(data) < n:
            chunk = self.sock.recv(n - len(data))
            if not chunk:
                sys.exit("the broker closed the connection")
            data += chunk
        return data

    def publish(self, topic, payload, retain=False):
        self.sock.sendall(packet(0x31 if retain else 0x30, mq_str(topic) + payload))

    def subscribe(self, topic_filter):
        self.pid += 1
        self.sock.sendall(packet(0x82, struct.pack(">H", self.pid) + mq_str(topic_filter) + b"\x00"))

    def messages(self):
        """Yields (topic, payload, retained) for ever."""
        while True:
            try:
                kind, data = self.read()
            except socket.timeout:
                self.sock.sendall(b"\xC0\x00")          # PINGREQ
                continue
            if kind & 0xF0 == 0x30:
                n = struct.unpack(">H", data[:2])[0]
                yield data[2:2 + n].decode(), data[2 + n:], bool(kind & 1)

    def close(self):
        self.sock.sendall(b"\xE0\x00")                  # DISCONNECT
        self.sock.close()


# ------------------------------------------- Protocol Buffers, by hand
def varint(v):
    out = b""
    while v >= 0x80:
        out += bytes([v & 0x7F | 0x80])
        v >>= 7
    return out + bytes([v])


def fields(data):
    """Yields (field number, wire type, value) for each field of a message."""
    at = 0
    while at < len(data):
        key, shift = 0, 0
        while True:
            b = data[at]
            at += 1
            key |= (b & 0x7F) << shift
            shift += 7
            if not b & 0x80:
                break
        num, wire = key >> 3, key & 7
        if wire == 0:
            v, shift = 0, 0
            while True:
                b = data[at]
                at += 1
                v |= (b & 0x7F) << shift
                shift += 7
                if not b & 0x80:
                    break
        elif wire == 1:
            v, at = data[at:at + 8], at + 8
        elif wire == 5:
            v, at = data[at:at + 4], at + 4
        elif wire == 2:
            n, shift = 0, 0
            while True:
                b = data[at]
                at += 1
                n |= (b & 0x7F) << shift
                shift += 7
                if not b & 0x80:
                    break
            v, at = data[at:at + n], at + n
        else:
            raise ValueError("wire type %d" % wire)
        yield num, wire, v


TYPES = {1: "Int8", 2: "Int16", 3: "Int32", 4: "Int64", 5: "UInt8", 6: "UInt16", 7: "UInt32",
         8: "UInt64", 9: "Float", 10: "Double", 11: "Boolean", 12: "String", 13: "DateTime", 14: "Text"}


def decode(payload):
    """A Sparkplug B payload as a dict: timestamp, seq (None if absent), metrics."""
    out = {"timestamp": None, "seq": None, "metrics": []}
    for num, wire, v in fields(payload):
        if num == 1:
            out["timestamp"] = v
        elif num == 3:
            out["seq"] = v
        elif num == 2:
            m = {"name": None, "alias": None, "timestamp": None, "datatype": 0, "historical": False, "value": None}
            for n2, w2, v2 in fields(v):
                if n2 == 1:
                    m["name"] = v2.decode()
                elif n2 == 2:
                    m["alias"] = v2
                elif n2 == 3:
                    m["timestamp"] = v2
                elif n2 == 4:
                    m["datatype"] = v2
                elif n2 == 5:
                    m["historical"] = bool(v2)
                elif n2 == 10:
                    m["value"] = v2 - (1 << 32) if m["datatype"] in (1, 2, 3) and v2 >= 1 << 31 else v2
                elif n2 == 11:
                    m["value"] = v2 - (1 << 64) if m["datatype"] == 4 and v2 >= 1 << 63 else v2
                elif n2 == 12:
                    m["value"] = round(struct.unpack("<f", v2)[0], 4)
                elif n2 == 13:
                    m["value"] = struct.unpack("<d", v2)[0]
                elif n2 == 14:
                    m["value"] = bool(v2)
                elif n2 == 15:
                    m["value"] = v2.decode()
            out["metrics"].append(m)
    return out


def metric(name, datatype, value, now):
    body = b"\x0A" + varint(len(name)) + name.encode()            # 1: name
    body += b"\x18" + varint(now) + b"\x20" + varint(datatype)    # 3: time, 4: type
    if datatype == 11:
        body += b"\x70" + varint(1 if value else 0)               # 14: boolean
    else:
        body += b"\x65" + struct.pack("<f", value)                # 12: float
    return b"\x12" + varint(len(body)) + body                     # 2: metric


def stamp(ms):
    if ms is None:
        return "no time"
    return time.strftime("%Y-%m-%dT%H:%M:%S", time.gmtime(ms / 1000)) + ".%03dZ" % (ms % 1000)


# -------------------------------------------------------------- commands
def cmd_spb(c, a):
    c.subscribe("spBv1.0/#")
    last = {}
    for topic, payload, retained in c.messages():
        parts = topic.split("/")
        if len(parts) < 4 or parts[2] == "STATE":
            print(topic, payload.decode(errors="replace"))
            continue
        try:
            p = decode(payload)
        except Exception as err:
            print(topic, "NOT A SPARKPLUG PAYLOAD:", err)
            continue
        node, kind = (parts[1], parts[3]), parts[2]
        note = ""
        if kind != "NDEATH" and p["seq"] is not None:
            if kind == "NBIRTH":
                note = "" if p["seq"] == 0 else "   BIRTH SEQ IS NOT 0"
            elif node in last and p["seq"] != (last[node] + 1) % 256:
                note = "   SEQ GAP: expected %d" % ((last[node] + 1) % 256)
            last[node] = p["seq"]
        print("%s   seq %s   %s%s" % (topic, p["seq"], stamp(p["timestamp"]), note))
        for m in p["metrics"]:
            who = m["name"] if m["name"] else "alias %s" % m["alias"]
            if m["name"] and m["alias"] is not None:
                who += " (alias %d)" % m["alias"]
            print("    %-34s %-8s %-12s %s%s" % (who, TYPES.get(m["datatype"], m["datatype"]), m["value"],
                                               stamp(m["timestamp"]), "  HISTORICAL" if m["historical"] else ""))
        sys.stdout.flush()


def main():
    ap = argparse.ArgumentParser(description="MQTT for the bench.")
    ap.add_argument("command", choices=["sub", "pub", "spb", "rebirth", "dcmd"])
    ap.add_argument("broker")
    ap.add_argument("args", nargs="*")
    ap.add_argument("--port", type=int, default=1883)
    ap.add_argument("--group", default="PecanFlat")
    ap.add_argument("--node", default="GW1")
    ap.add_argument("--retain", action="store_true")
    ap.add_argument("--cafile", help="use TLS, and trust this CA certificate")
    ap.add_argument("--user")
    ap.add_argument("--password")
    a = ap.parse_args()
    if a.cafile and a.port == 1883:
        a.port = 8883
    c = Client(a.broker, a.port, "bench-%d" % (time.time() * 1000 % 100000),
               a.cafile, a.user, a.password)
    now = int(time.time() * 1000)
    if a.command == "sub":
        c.subscribe(a.args[0] if a.args else "#")
        for topic, payload, retained in c.messages():
            print(topic, payload.decode(errors="replace"), "[retained]" if retained else "")
            sys.stdout.flush()
    elif a.command == "pub":
        c.publish(a.args[0], a.args[1].encode(), a.retain)
        print("published")
    elif a.command == "spb":
        cmd_spb(c, a)
    elif a.command == "rebirth":
        body = b"\x08" + varint(now) + metric("Node Control/Rebirth", 11, True, now)
        c.publish("spBv1.0/%s/NCMD/%s" % (a.group, a.node), body)
        print("rebirth requested")
    elif a.command == "dcmd":
        device, name, value = a.args[0], a.args[1], float(a.args[2])
        body = b"\x08" + varint(now) + metric(name, 9, value, now)
        c.publish("spBv1.0/%s/DCMD/%s/%s" % (a.group, a.node, device), body)
        print("command sent")
    time.sleep(0.2)
    c.close()


if __name__ == "__main__":
    main()
