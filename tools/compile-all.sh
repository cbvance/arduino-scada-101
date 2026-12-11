#!/usr/bin/env bash
# compile-all.sh - compile every project for every board on its Boards
# line. Stops, and exits non-zero, at the first failure.
set -euo pipefail
cd "$(dirname "$0")/.."

# secrets.h is not in the repository. Where a project needs one and has
# none, start it from the example so a fresh clone and the CI build compile.
for dir in projects/*/; do
  if [ -f "${dir}secrets.example.h" ] && [ ! -f "${dir}secrets.h" ]; then
    cp "${dir}secrets.example.h" "${dir}secrets.h"
  fi
done

build() {
  echo "== $1  ($2)"
  arduino-cli compile --warnings default --fqbn "$2" "projects/$1"
}

build p001-blink                 arduino:avr:uno
build p002-board-id              arduino:avr:uno
build p002-board-id              arduino:renesas_uno:unor4wifi
build p002-board-id              arduino:avr:nano
build p002-board-id              esp32:esp32:esp32
build p003-console               arduino:avr:uno
build p004-scan                  arduino:avr:uno
build p005-supply                arduino:avr:uno
build p006-levels                arduino:avr:uno
build p007-io-check              arduino:avr:uno
build p008-template              arduino:avr:uno
build p008-template              arduino:renesas_uno:unor4wifi
build p008-template              arduino:avr:nano
build p008-template              esp32:esp32:esp32
build p009-dry-contact           arduino:avr:uno
build p010-debounce              arduino:avr:uno
build p011-opto-input            arduino:avr:uno
build p012-prox                  arduino:avr:uno
build p013-pulse-count           arduino:avr:uno
build p014-failsafe              arduino:avr:uno
build p015-encoder               arduino:avr:uno
build p016-hoa                   arduino:avr:uno
build p017-estop                 arduino:avr:uno
build p018-shift-in              arduino:avr:uno
build p019-scale                 arduino:avr:uno
build p020-loop-shunt            arduino:avr:uno
build p021-ads1115               arduino:avr:uno
build p022-loop-sim              arduino:avr:uno
build p023-rtd                   arduino:avr:uno
build p024-thermocouple          arduino:avr:uno
build p025-pressure              arduino:avr:uno
build p026-ultrasonic            arduino:avr:uno
build p027-load-cell             arduino:avr:uno
build p028-filter                arduino:avr:uno
build p029-quality               arduino:avr:uno
build p030-calibrate             arduino:avr:uno
build p031-relay                 arduino:avr:uno
build p032-mosfet                arduino:avr:uno
build p033-ssr                   arduino:avr:uno
build p034-ao-current            arduino:avr:uno
build p035-ao-volts              arduino:avr:uno
build p036-solenoid              arduino:avr:uno
build p037-servo-valve           arduino:avr:uno
build p038-stepper               arduino:avr:uno
build p039-motor-start           arduino:avr:uno
build p040-speed-ref             arduino:avr:uno
build p041-stack-light           arduino:avr:uno
build p042-fail-states           arduino:avr:uno
build p043-pump-state            arduino:avr:uno
build p044-timers                arduino:avr:uno
build p045-lead-lag              arduino:avr:uno
build p046-pid-level             arduino:avr:uno
build p047-pid-temp              arduino:avr:uno
build p048-interlocks            arduino:avr:uno
build p049-first-out             arduino:avr:uno
build p050-alarms                arduino:avr:uno
build p051-totalizer             arduino:avr:uno
build p052-runtime               arduino:avr:uno
build p053-hoa-modes             arduino:avr:uno
build p054-fail-safe             arduino:avr:uno
build p055-rs485-echo            arduino:avr:uno
build p055-rs485-echo            arduino:avr:nano
build p055-rs485-ping            arduino:renesas_uno:unor4wifi
build p056-register-map          arduino:avr:uno
build p057-rtu-server            arduino:avr:uno
build p058-rtu-client            arduino:renesas_uno:unor4wifi
build p059-drive-sim             arduino:avr:nano
build p059-drive-sim             arduino:avr:uno
build p059-poll-two              arduino:renesas_uno:unor4wifi
build p060-workbench             arduino:renesas_uno:unor4wifi
build p061-exceptions            arduino:renesas_uno:unor4wifi
build p062-word-order            arduino:avr:nano
build p062-word-order            arduino:avr:uno
build p063-sniffer               esp32:esp32:esp32
build p064-tcp-server            arduino:renesas_uno:unor4wifi
build p065-tcp-client            esp32:esp32:esp32
build p066-gateway               arduino:renesas_uno:unor4wifi
build p067-comm-loss             arduino:renesas_uno:unor4wifi
build p068-ignition              arduino:renesas_uno:unor4wifi
build p069-mqtt-publish          arduino:renesas_uno:unor4wifi
build p070-mqtt-commands         arduino:renesas_uno:unor4wifi
build p071-spb-birth             arduino:renesas_uno:unor4wifi
build p072-spb-data              arduino:renesas_uno:unor4wifi
build p073-store-forward         arduino:renesas_uno:unor4wifi
build p074-ntp                   arduino:renesas_uno:unor4wifi
build p075-rtc                   arduino:renesas_uno:unor4wifi
build p076-rest                  arduino:renesas_uno:unor4wifi
build p077-can-tank              arduino:avr:nano
build p077-can-tank              arduino:avr:uno
build p077-can-base              arduino:renesas_uno:unor4wifi
build p078-lora-tank             arduino:avr:nano
build p078-lora-tank             arduino:avr:uno
build p078-lora-base             arduino:renesas_uno:unor4wifi
build p079-sd-log                arduino:renesas_uno:unor4wifi
build p080-i2c-bus               arduino:renesas_uno:unor4wifi
build p081-lcd-faceplate         arduino:renesas_uno:unor4wifi
build p082-oled-trend            arduino:renesas_uno:unor4wifi
build p083-tft-hmi               esp32:esp32:esp32
build p084-keypad-setpoint       arduino:renesas_uno:unor4wifi
build p085-web-hmi               arduino:renesas_uno:unor4wifi
build p086-alarm-summary         arduino:renesas_uno:unor4wifi
build p087-retain-station        arduino:avr:uno
build p087-retain-edge           arduino:renesas_uno:unor4wifi
build p088-event-log             arduino:renesas_uno:unor4wifi
build p090-push-screen           arduino:renesas_uno:unor4wifi
build p091-watchdog-station      arduino:avr:uno
build p092-brownout-station      arduino:avr:uno
build p094-access-levels         arduino:renesas_uno:unor4wifi
build p094-web-password          arduino:renesas_uno:unor4wifi
build p095-mqtt-tls              arduino:renesas_uno:unor4wifi
build p096-pump-station          arduino:avr:uno
build p097-tank-rtu              arduino:avr:uno
build p098-polling-master        arduino:renesas_uno:unor4wifi
build p100-callout               arduino:renesas_uno:unor4wifi

echo "All 114 builds passed."
