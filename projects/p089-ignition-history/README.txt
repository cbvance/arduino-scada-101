p089-ignition-history
101 Arduino SCADA Projects, Project 89

There is no sketch in this folder. GW-1 runs p068-ignition from
Part VI, unchanged, and the work is done in Ignition.

Settings used in the book, on the tags made in Project 68:

  Tag            History  Sample mode  Deadband        Max time
  LT_100         on       On Change    0.05 (Analog)   1 minute
  FT_100         on       On Change    5 (Analog)      1 minute
  P101_State     on       On Change    0 (Discrete)    1 hour
  P102_State     on       On Change    0 (Discrete)    1 hour
  Alarms         on       On Change    0 (Discrete)    1 hour
  SP_LeadStart   on       On Change    0 (Discrete)    1 day

Storage provider: on Ignition 8.3 the built-in Core Historian; on
8.1 a database connection, as the Ignition manual describes.

The deadbands are the ones GW-1 uses in edge.h, on purpose.
