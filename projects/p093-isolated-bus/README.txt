p093-isolated-bus
101 Arduino SCADA Projects, Project 93

There is no sketch in this folder. The station runs
p092-brownout-station and GW-1 runs any sketch of Part VI to VIII,
unchanged. The work is in the wiring: the station's RS-485
transceiver is replaced by an isolated one.

Station side of the new module, as before:
  RO -> A2, DI -> D13, DE and RE -> D11, VCC -> 5 V, GND -> 0 V

Bus side of the new module:
  A and B to the cable, as before
  the module's isolated common to the third wire of the cable,
  which joins the commons of the other transceivers

Nothing in the software knows the difference. That is the point.
