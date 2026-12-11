# 101 Arduino SCADA Projects

The code for the book *101 Arduino SCADA Projects: Build the Field Devices,
Networks, and HMIs of a Working Control System* by Charles Vance.

Every project has its own folder, named as it is printed in the book, and
every folder builds on its own from the Arduino IDE or `arduino-cli` with no
library to install.

## Index of projects

### Part I: The Bench (Projects 1 to 8)

| No. | Title | Boards | Folder |
| ---: | --- | --- | --- |
| 1 | Install the Toolchain and Prove It | Uno R3 | [p001-blink](projects/p001-blink) |
| 2 | Choose the Board and Make It Identify Itself | Uno R3, Uno R4 WiFi, Nano, ESP32 | [p002-board-id](projects/p002-board-id) |
| 3 | A Diagnostic Console on the Serial Port | Uno R3 | [p003-console](projects/p003-console) |
| 4 | The Scan Loop That Never Blocks | Uno R3 | [p004-scan](projects/p004-scan) |
| 5 | 24 Volt Bench Power, Fused and Monitored | Uno R3 | [p005-supply](projects/p005-supply) |
| 6 | Cross Between 5 Volt and 3.3 Volt Logic | Uno R3 | [p006-levels](projects/p006-levels) |
| 7 | Build the Bench Panel and Its I/O List | Uno R3 | [p007-io-check](projects/p007-io-check) |
| 8 | The Code Repository and the Project Template | Uno R3, Uno R4 WiFi, Nano, ESP32 | [p008-template](projects/p008-template) |

### Part II: Discrete Inputs (Projects 9 to 18)

| No. | Title | Boards | Folder |
| ---: | --- | --- | --- |
| 9 | Read a Dry Contact | Uno R3 | [p009-dry-contact](projects/p009-dry-contact) |
| 10 | Debounce a Contact | Uno R3 | [p010-debounce](projects/p010-debounce) |
| 11 | An Opto-Isolated 24 Volt Input | Uno R3 | [p011-opto-input](projects/p011-opto-input) |
| 12 | Inductive Proximity Sensors, NPN and PNP | Uno R3 | [p012-prox](projects/p012-prox) |
| 13 | Count Flow Meter Pulses with an Interrupt | Uno R3 | [p013-pulse-count](projects/p013-pulse-count) |
| 14 | Float Switches and Fail-Safe Wiring | Uno R3 | [p014-failsafe](projects/p014-failsafe) |
| 15 | Read a Quadrature Encoder | Uno R3 | [p015-encoder](projects/p015-encoder) |
| 16 | Selector Switch: Hand, Off, Auto | Uno R3 | [p016-hoa](projects/p016-hoa) |
| 17 | The Emergency Stop Chain | Uno R3 | [p017-estop](projects/p017-estop) |
| 18 | An Eight Point Input Module with a Shift Register | Uno R3 | [p018-shift-in](projects/p018-shift-in) |

### Part III: Analog Inputs (Projects 19 to 30)

| No. | Title | Boards | Folder |
| ---: | --- | --- | --- |
| 19 | Read 0 to 5 Volts and Scale to Engineering Units | Uno R3 | [p019-scale](projects/p019-scale) |
| 20 | Read a 4-20 mA Loop Across a Shunt | Uno R3 | [p020-loop-shunt](projects/p020-loop-shunt) |
| 21 | A Precision Reference and the ADS1115 | Uno R3 | [p021-ads1115](projects/p021-ads1115) |
| 22 | A Loop-Powered Transmitter Simulator | Uno R3 | [p022-loop-sim](projects/p022-loop-sim) |
| 23 | RTD Temperature with the MAX31865 | Uno R3 | [p023-rtd](projects/p023-rtd) |
| 24 | Thermocouple Temperature with the MAX31855 | Uno R3 | [p024-thermocouple](projects/p024-thermocouple) |
| 25 | Read a Pressure Transducer | Uno R3 | [p025-pressure](projects/p025-pressure) |
| 26 | Ultrasonic Tank Level | Uno R3 | [p026-ultrasonic](projects/p026-ultrasonic) |
| 27 | Weigh with a Load Cell and the HX711 | Uno R3 | [p027-load-cell](projects/p027-load-cell) |
| 28 | Filter a Noisy Signal | Uno R3 | [p028-filter](projects/p028-filter) |
| 29 | Detect a Broken Wire and Flag Bad Quality | Uno R3 | [p029-quality](projects/p029-quality) |
| 30 | A Two Point Field Calibration | Uno R3 | [p030-calibrate](projects/p030-calibrate) |

### Part IV: Outputs and Final Elements (Projects 31 to 42)

| No. | Title | Boards | Folder |
| ---: | --- | --- | --- |
| 31 | Drive a Relay | Uno R3 | [p031-relay](projects/p031-relay) |
| 32 | Switch a DC Load with a MOSFET | Uno R3 | [p032-mosfet](projects/p032-mosfet) |
| 33 | Switch with a Solid State Relay | Uno R3 | [p033-ssr](projects/p033-ssr) |
| 34 | Generate 4-20 mA | Uno R3 | [p034-ao-current](projects/p034-ao-current) |
| 35 | Generate 0 to 10 Volts | Uno R3 | [p035-ao-volts](projects/p035-ao-volts) |
| 36 | Fire a Solenoid Valve | Uno R3 | [p036-solenoid](projects/p036-solenoid) |
| 37 | Position a Valve with a Servo | Uno R3 | [p037-servo-valve](projects/p037-servo-valve) |
| 38 | Run a Stepper Motor | Uno R3 | [p038-stepper](projects/p038-stepper) |
| 39 | Motor Start, Stop, and Seal-In | Uno R3 | [p039-motor-start](projects/p039-motor-start) |
| 40 | Send a Speed Reference to a Drive | Uno R3 | [p040-speed-ref](projects/p040-speed-ref) |
| 41 | Stack Light and Horn | Uno R3 | [p041-stack-light](projects/p041-stack-light) |
| 42 | Output Fail States | Uno R3 | [p042-fail-states](projects/p042-fail-states) |

### Part V: Control Logic (Projects 43 to 54)

| No. | Title | Boards | Folder |
| ---: | --- | --- | --- |
| 43 | A State Machine for a Pump | Uno R3 | [p043-pump-state](projects/p043-pump-state) |
| 44 | On-Delay and Off-Delay Timers | Uno R3 | [p044-timers](projects/p044-timers) |
| 45 | Lead and Lag Pump Alternation | Uno R3 | [p045-lead-lag](projects/p045-lead-lag) |
| 46 | PID Level Control | Uno R3 | [p046-pid-level](projects/p046-pid-level) |
| 47 | PID Temperature Control | Uno R3 | [p047-pid-temp](projects/p047-pid-temp) |
| 48 | Permissives and Interlocks | Uno R3 | [p048-interlocks](projects/p048-interlocks) |
| 49 | First-Out Trip Capture | Uno R3 | [p049-first-out](projects/p049-first-out) |
| 50 | Alarms with Deadband and Delay | Uno R3 | [p050-alarms](projects/p050-alarms) |
| 51 | Totalize Flow | Uno R3 | [p051-totalizer](projects/p051-totalizer) |
| 52 | Runtime Hours and Start Counts | Uno R3 | [p052-runtime](projects/p052-runtime) |
| 53 | Hand, Off, Auto Mode Handling | Uno R3 | [p053-hoa-modes](projects/p053-hoa-modes) |
| 54 | Fail Safe on Fault | Uno R3 | [p054-fail-safe](projects/p054-fail-safe) |

### Part VI: Modbus (Projects 55 to 68)

| No. | Title | Boards | Folder |
| ---: | --- | --- | --- |
| 55 | Wire an RS-485 Network (far end) | Uno R3, Nano | [p055-rs485-echo](projects/p055-rs485-echo) |
| 55 | Wire an RS-485 Network (near end) | Uno R4 WiFi | [p055-rs485-ping](projects/p055-rs485-ping) |
| 56 | Design the Register Map | Uno R3 | [p056-register-map](projects/p056-register-map) |
| 57 | A Modbus RTU Server | Uno R3 | [p057-rtu-server](projects/p057-rtu-server) |
| 58 | A Modbus RTU Client | Uno R4 WiFi | [p058-rtu-client](projects/p058-rtu-client) |
| 59 | Poll Several Devices on One Cable (the drive) | Nano, Uno R3 | [p059-drive-sim](projects/p059-drive-sim) |
| 59 | Poll Several Devices on One Cable (the client) | Uno R4 WiFi | [p059-poll-two](projects/p059-poll-two) |
| 60 | Function Codes One at a Time | Uno R4 WiFi | [p060-workbench](projects/p060-workbench) |
| 61 | Exception Responses | Uno R4 WiFi | [p061-exceptions](projects/p061-exceptions) |
| 62 | Floats and Word Order | Nano, Uno R3 | [p062-word-order](projects/p062-word-order) |
| 63 | A Modbus Sniffer | ESP32 | [p063-sniffer](projects/p063-sniffer) |
| 64 | A Modbus TCP Server | Uno R4 WiFi | [p064-tcp-server](projects/p064-tcp-server) |
| 65 | A Modbus TCP Client | ESP32 | [p065-tcp-client](projects/p065-tcp-client) |
| 66 | An RTU to TCP Gateway | Uno R4 WiFi | [p066-gateway](projects/p066-gateway) |
| 67 | Handle Loss of Communication | Uno R4 WiFi | [p067-comm-loss](projects/p067-comm-loss) |
| 68 | Connect Ignition to the Bench | Uno R4 WiFi | [p068-ignition](projects/p068-ignition) |

### Part VII: Networks and IIoT (Projects 69 to 80)

| No. | Title | Boards | Folder |
| ---: | --- | --- | --- |
| 69 | Publish to MQTT | Uno R4 WiFi | [p069-mqtt-publish](projects/p069-mqtt-publish) |
| 70 | Take Commands over MQTT | Uno R4 WiFi | [p070-mqtt-commands](projects/p070-mqtt-commands) |
| 71 | Sparkplug B Birth and Death | Uno R4 WiFi | [p071-spb-birth](projects/p071-spb-birth) |
| 72 | Sparkplug B Data and Commands | Uno R4 WiFi | [p072-spb-data](projects/p072-spb-data) |
| 73 | Store and Forward | Uno R4 WiFi | [p073-store-forward](projects/p073-store-forward) |
| 74 | Timestamps from NTP | Uno R4 WiFi | [p074-ntp](projects/p074-ntp) |
| 75 | A Real Time Clock | Uno R4 WiFi | [p075-rtc](projects/p075-rtc) |
| 76 | A REST Endpoint | Uno R4 WiFi | [p076-rest](projects/p076-rest) |
| 77 | CAN Bus with the MCP2515 (the tank node) | Nano, Uno R3 | [p077-can-tank](projects/p077-can-tank) |
| 77 | CAN Bus with the MCP2515 (the base) | Uno R4 WiFi | [p077-can-base](projects/p077-can-base) |
| 78 | LoRa Telemetry Between Two Nodes (the tank node) | Nano, Uno R3 | [p078-lora-tank](projects/p078-lora-tank) |
| 78 | LoRa Telemetry Between Two Nodes (the base) | Uno R4 WiFi | [p078-lora-base](projects/p078-lora-base) |
| 79 | Log to an SD Card | Uno R4 WiFi | [p079-sd-log](projects/p079-sd-log) |
| 80 | A Sensor Bus on I2C | Uno R4 WiFi | [p080-i2c-bus](projects/p080-i2c-bus) |

### Part VIII: Local HMI and Data (Projects 81 to 90)

| No. | Title | Boards | Folder |
| ---: | --- | --- | --- |
| 81 | A 20 x 4 LCD Faceplate | Uno R4 WiFi | [p081-lcd-faceplate](projects/p081-lcd-faceplate) |
| 82 | An OLED Trend | Uno R4 WiFi | [p082-oled-trend](projects/p082-oled-trend) |
| 83 | A TFT Touch HMI | ESP32 | [p083-tft-hmi](projects/p083-tft-hmi) |
| 84 | Setpoint Entry by Keypad | Uno R4 WiFi | [p084-keypad-setpoint](projects/p084-keypad-setpoint) |
| 85 | A Web HMI | Uno R4 WiFi | [p085-web-hmi](projects/p085-web-hmi) |
| 86 | An Alarm Summary | Uno R4 WiFi | [p086-alarm-summary](projects/p086-alarm-summary) |
| 87 | Retain Setpoints Through a Power Loss (the station) | Uno R3 | [p087-retain-station](projects/p087-retain-station) |
| 87 | Retain Setpoints Through a Power Loss (the edge node) | Uno R4 WiFi | [p087-retain-edge](projects/p087-retain-edge) |
| 88 | A Time-Stamped Event Log | Uno R4 WiFi | [p088-event-log](projects/p088-event-log) |
| 89 | History in Ignition | No sketch | [p089-ignition-history](projects/p089-ignition-history) |
| 90 | Report by Exception to the Screen | Uno R4 WiFi | [p090-push-screen](projects/p090-push-screen) |

### Part IX: Hardening (Projects 91 to 95)

| No. | Title | Boards | Folder |
| ---: | --- | --- | --- |
| 91 | The Watchdog Timer | Uno R3 | [p091-watchdog-station](projects/p091-watchdog-station) |
| 92 | Ride Through a Brownout | Uno R3 | [p092-brownout-station](projects/p092-brownout-station) |
| 93 | Isolate the I/O | No sketch | [p093-isolated-bus](projects/p093-isolated-bus) |
| 94 | Access Levels (the panel) | Uno R4 WiFi | [p094-access-levels](projects/p094-access-levels) |
| 94 | Access Levels (the web page) | Uno R4 WiFi | [p094-web-password](projects/p094-web-password) |
| 95 | TLS on MQTT | Uno R4 WiFi | [p095-mqtt-tls](projects/p095-mqtt-tls) |

### Part X: Capstone: Pecan Flat (Projects 96 to 101)

| No. | Title | Boards | Folder |
| ---: | --- | --- | --- |
| 96 | The Pump Station RTU | Uno R3 | [p096-pump-station](projects/p096-pump-station) |
| 97 | The Tank RTU | Uno R3 | [p097-tank-rtu](projects/p097-tank-rtu) |
| 98 | The Polling Master | Uno R4 WiFi | [p098-polling-master](projects/p098-polling-master) |
| 99 | The Ignition Screens | No sketch | [p099-ignition-screens](projects/p099-ignition-screens) |
| 100 | Alarm Callout | Uno R4 WiFi | [p100-callout](projects/p100-callout) |
| 101 | I/O Checkout and Commissioning | No sketch | [p101-commissioning](projects/p101-commissioning) |

## Layout

- `projects/pNNN-short-name`: one folder for each project. Each has a README
  with its wiring, its console commands, and its compile and upload commands.
- `lib/Bench`: the shared header files. `tools/sync-bench.sh` copies them into
  the project folders that use them. Change a file there, then run the script.
- `tools`: the build scripts, and the PC-side programs the book uses.

## Build

```
arduino-cli core update-index
arduino-cli core install arduino:avr
arduino-cli core install arduino:renesas_uno
arduino-cli core install esp32:esp32 --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
./tools/sync-bench.sh
./tools/compile-all.sh
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p008-template
```

Board names: Uno R3 `arduino:avr:uno`, Uno R4 WiFi
`arduino:renesas_uno:unor4wifi`, Nano `arduino:avr:nano`, ESP32
`esp32:esp32:esp32`.

Some projects include `secrets.h`, which is not in the repository. Copy
`secrets.example.h` to `secrets.h` in the project folder and fill it in.
`tools/compile-all.sh` makes the copy where there is none.

## Licence

MIT. See [LICENSE](LICENSE).
