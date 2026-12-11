p101-commissioning
101 Arduino SCADA Projects, Project 101

There is no sketch in this folder. The site runs the three programs
it will keep:

  RTU-1   Uno R3 (the first)    p096-pump-station
  RTU-2   Uno R3 (the second)   p097-tank-rtu
  GW-1    Uno R4 WiFi           p100-callout
  drive   Nano                  p059-drive-sim

iolist-site.csv is the I/O list of the finished site, one line for
each wired point. The checkout sheets are printed from it:

  python tools/checkout.py projects/p101-commissioning/iolist-site.csv

It writes checkout-sheets.txt: one block for each point, with a place
for the reading, the result, and two sets of initials. Print it, and
take it to the bench with a pen.

The site acceptance test itself, FAT-101, is in the book.
