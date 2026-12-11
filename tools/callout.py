#!/usr/bin/env python3
"""callout.py - the dialer of Project 100, and the way to answer it.
101 Arduino SCADA Projects, Part X. Needs mqtt.py in the same folder.

  python callout.py run BROKER --roster roster.txt [--notify COMMAND]
      Listens to GW-1. When GW-1 says CALL, works down the roster:
      calls the first person, waits the time given, calls the next,
      and when the list is used up starts again at the top. Stops when
      GW-1 says IDLE. If GW-1 goes offline, that is a callout too.
  python callout.py ack BROKER NAME
      Acknowledges, as NAME. Every alarm at GW-1 is acknowledged.

Add to either:  --cafile ca.crt --user dialer --password WORD

On the bench a "call" is a line printed in this window. With --notify,
the command given is also run for each call, with the person's name
and the message as its last two arguments: that is the place to put
whatever sends a text or an email at your site.
"""
import argparse
import select
import subprocess
import sys
import time

from mqtt import Client


def read_roster(path):
    roster = []
    for line in open(path):
        w = line.split("#")[0].split()
        if len(w) >= 2:
            roster.append((w[0], float(w[1]) * 60.0))
    if not roster:
        sys.exit("the roster is empty: %s" % path)
    return roster


def stamp():
    return time.strftime("%H:%M:%S")


class Dialer:
    def __init__(self, roster, notify):
        self.roster, self.notify = roster, notify
        self.active = False        # a callout is running
        self.why = ""
        self.number = None         # GW-1's number for the callout
        self.at = 0                # place on the roster
        self.round = 1
        self.next_s = 0.0          # when the next person is called
        self.gw_online = None

    def call(self):
        name, wait = self.roster[self.at]
        print("%s CALLING %s (round %d): %s" % (stamp(), name, self.round, self.why))
        sys.stdout.flush()
        if self.notify:
            try:
                subprocess.run(self.notify.split() + [name, self.why], timeout=20)
            except (OSError, subprocess.SubprocessError) as e:
                print("%s NOTIFY FAILED: %s" % (stamp(), e))
        self.next_s = time.time() + wait

    def start(self, why, number):
        if self.active and number == self.number:
            self.why = why         # the same callout, said again
            return
        self.active, self.why, self.number = True, why, number
        self.at, self.round = 0, 1
        self.call()

    def stop(self, how):
        if self.active:
            print("%s STOPPED: %s" % (stamp(), how))
            sys.stdout.flush()
        self.active = False

    def tick(self):
        if not self.active or time.time() < self.next_s:
            return
        self.at += 1
        if self.at >= len(self.roster):
            self.at = 0
            self.round += 1
        self.call()

    def message(self, topic, text, retained):
        if topic == "pecanflat/GW1/callout":
            w = text.split(None, 2)
            if len(w) < 2:
                return
            if w[0] == "CALL":
                self.start(w[2] if len(w) > 2 else "alarm", "gw-" + w[1])
            elif w[0] == "IDLE" and self.number != "offline":
                self.stop(w[2] if len(w) > 2 else "no alarm is waiting")
        elif topic == "pecanflat/GW1/status":
            online = text == "online"
            if online and self.gw_online is False and self.number == "offline":
                self.stop("GW-1 is back online")
            if not online:
                # GW-1 cannot ask for help when it is the thing that
                # has failed. Its silence is the callout.
                self.start("GW-1 OFFLINE: the site is not being watched",
                           "offline")
            self.gw_online = online
        elif topic == "pecanflat/GW1/ack" and self.number == "offline" and not retained:
            self.stop("acknowledged by %s" % text.strip())


def pending(sock):
    return getattr(sock, "pending", lambda: 0)() > 0


def main():
    ap = argparse.ArgumentParser(description="Alarm callout for the bench.")
    ap.add_argument("command", choices=["run", "ack"])
    ap.add_argument("broker")
    ap.add_argument("name", nargs="?")
    ap.add_argument("--port", type=int, default=1883)
    ap.add_argument("--roster", default="roster.txt")
    ap.add_argument("--notify")
    ap.add_argument("--cafile")
    ap.add_argument("--user")
    ap.add_argument("--password")
    a = ap.parse_args()
    if a.cafile and a.port == 1883:
        a.port = 8883
    c = Client(a.broker, a.port, "dialer-%d" % (time.time() * 1000 % 100000),
               a.cafile, a.user, a.password)
    if a.command == "ack":
        if not a.name:
            sys.exit("give your name: python callout.py ack BROKER NAME")
        c.publish("pecanflat/GW1/ack", a.name.encode())
        print("acknowledged as", a.name)
        time.sleep(0.2)
        c.close()
        return
    d = Dialer(read_roster(a.roster), a.notify)
    c.subscribe("pecanflat/GW1/#")
    print("%s dialer running, %d on the roster" % (stamp(), len(d.roster)))
    sys.stdout.flush()
    beat_s = 0.0
    while True:
        if time.time() - beat_s >= 10:
            beat_s = time.time()
            c.publish("pecanflat/DIALER/beat", str(int(beat_s)).encode())
        if pending(c.sock) or select.select([c.sock], [], [], 0.5)[0]:
            kind, data = c.read()
            if kind & 0xF0 == 0x30:
                n = int.from_bytes(data[:2], "big")
                d.message(data[2:2 + n].decode(), data[2 + n:].decode(errors="replace"), bool(kind & 1))
        d.tick()


if __name__ == "__main__":
    main()
