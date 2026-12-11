#!/usr/bin/env python3
"""checkout.py - prints I/O checkout sheets from an I/O list.
101 Arduino SCADA Projects, Project 101. Nothing to install.

  python checkout.py iolist-site.csv [--out checkout-sheets.txt]

The list is a CSV file with a header line and these columns:
  tag, description, device, type, terminal, pin, range, test, expect
One sheet is written for each line, in the order of the list, and a
summary page at the end with a line for each point and a place for
the two signatures. A point is not done until both people have
initialled it: the one at the device and the one at the screen.
"""
import argparse
import csv
import sys

NEED = ["tag", "description", "device", "type", "terminal", "pin", "range", "test", "expect"]
KIND = {"DI": "discrete input", "DO": "discrete output", "AI": "analog input", "AO": "analog output"}


def main():
    ap = argparse.ArgumentParser(description="I/O checkout sheets from an I/O list.")
    ap.add_argument("iolist")
    ap.add_argument("--out", default="checkout-sheets.txt")
    a = ap.parse_args()
    with open(a.iolist, newline="") as f:
        rows = list(csv.DictReader(f))
    if not rows:
        sys.exit("the list is empty: %s" % a.iolist)
    missing = [c for c in NEED if c not in rows[0]]
    if missing:
        sys.exit("the list has no column named: %s" % ", ".join(missing))
    seen, bad = set(), []
    for n, r in enumerate(rows, 2):
        if not r["tag"].strip():
            bad.append("line %d: no tag" % n)
        if r["tag"] in seen:
            bad.append("line %d: tag %s appears twice" % (n, r["tag"]))
        seen.add(r["tag"])
        if r["type"] not in KIND:
            bad.append("line %d: type %s is not DI, DO, AI, or AO" % (n, r["type"]))
        if not r["test"].strip() or not r["expect"].strip():
            bad.append("line %d: %s has no test or no expected result" % (n, r["tag"]))
    if bad:
        sys.exit("the list was not used:\n  " + "\n  ".join(bad))
    rule = "-" * 72
    out = []
    for n, r in enumerate(rows, 1):
        out += [rule, "POINT %d OF %d    %s" % (n, len(rows), r["tag"]), rule,
                "Description   %s" % r["description"],
                "Device        %s      Type  %s (%s)" % (r["device"], r["type"], KIND[r["type"]]),
                "Terminal      %s      Pin  %s" % (r["terminal"], r["pin"]),
                "Range         %s" % r["range"], "",
                "Test          %s" % r["test"],
                "Expect        %s" % r["expect"], "",
                "Reading       ______________________________________________",
                "Result        PASS / FAIL        Punch list item  ________",
                "At the device ________    At the screen ________    Date ________", ""]
    out += [rule, "SUMMARY", rule, "%-14s %-8s %-6s %-10s %s" % ("Tag", "Device", "Type", "Terminal", "Result")]
    for r in rows:
        out.append("%-14s %-8s %-6s %-10s ________" % (r["tag"], r["device"], r["type"], r["terminal"]))
    count = dict((k, sum(1 for r in rows if r["type"] == k)) for k in KIND)
    out += ["", "%d points: %d DI, %d DO, %d AI, %d AO" % (len(rows), count["DI"], count["DO"], count["AI"], count["AO"]),
            "", "Checked by  ____________________   Witnessed by  ____________________",
            "Date        ____________________"]
    with open(a.out, "w") as f:
        f.write("\n".join(out) + "\n")
    print("%d sheets written to %s" % (len(rows), a.out))


if __name__ == "__main__":
    main()
