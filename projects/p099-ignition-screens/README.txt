p099-ignition-screens
101 Arduino SCADA Projects, Project 99

There is no sketch in this folder. GW-1 runs p098-polling-master (or
p100-callout, which contains it), and the work is done in Ignition.

tags-site.json is a tag export for the whole site. Import it in the
Designer's Tag Browser, into the provider used in Project 68. It
replaces the PecanFlat folder of that project. The device connection
is the one made in Project 68: a Modbus TCP device named PecanGW at
the address of GW-1, port 502.

  PecanFlat/RTU1    unit 1    the station, register map version 2
  PecanFlat/VFD101  unit 2    the drive stand-in
  PecanFlat/RTU2    unit 3    the tank
  PecanFlat/GW1     unit 255  the master: links, IL-1, alarms, callout

Some tags in the export are expression tags that pick one bit out of
a status or alarm word with getBit(). If your version of Ignition
does not accept them on import, delete them from the file and make
them by hand: they are listed below.

  RTU1/IL1_InForce        getBit({[.]Status}, 15)
  RTU2/LSHH_200           getBit({[.]Status}, 0)
  RTU2/LAH_200            getBit({[.]Alarms}, 0)
  GW1/Alarm_01 to _16     getBit({[.]AlarmsPresent}, 0) to (..., 15)
  GW1/Unacked_01 to _16   getBit({[.]AlarmsUnacked}, 0) to (..., 15)

The SCADA heartbeat is the gateway timer script of Project 68: every
two seconds it adds one to GW1/ScadaHeartbeat. GW-1 raises the alarm
SCADA NOT WATCHING when the number has stood still for 30 seconds.

The screens are described in the book, and listed in screens.txt.
No project file is given: a screen copied in teaches less than one
built, and the look of a screen belongs to the site that uses it.
