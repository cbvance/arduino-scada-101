#!/usr/bin/env bash
# sync-bench.sh - copy the shared files of lib/Bench into every project
# folder that uses them, so each folder builds on its own. Run it from
# anywhere, after any change to a file in lib/Bench.
set -euo pipefail
cd "$(dirname "$0")/.."

put() {
  local dir="projects/$1"
  shift
  for f in "$@"; do
    cp "lib/Bench/$f" "$dir/$f"
  done
}

put p005-supply bench.h
put p006-levels bench.h
put p007-io-check bench.h
put p008-template bench.h
put p009-dry-contact bench.h
put p010-debounce bench.h
put p011-opto-input bench.h inputs.h
put p012-prox bench.h inputs.h
put p013-pulse-count bench.h
put p014-failsafe bench.h inputs.h
put p015-encoder bench.h
put p016-hoa bench.h inputs.h
put p017-estop bench.h inputs.h
put p018-shift-in bench.h
put p019-scale bench.h analog.h
put p020-loop-shunt bench.h analog.h
put p021-ads1115 bench.h analog.h ads1115.h
put p022-loop-sim bench.h analog.h ads1115.h
put p023-rtd bench.h analog.h
put p024-thermocouple bench.h analog.h
put p025-pressure bench.h analog.h
put p026-ultrasonic bench.h analog.h
put p027-load-cell bench.h analog.h
put p028-filter bench.h analog.h filters.h
put p029-quality bench.h analog.h ads1115.h loop420.h
put p030-calibrate bench.h analog.h ads1115.h filters.h loop420.h
put p031-relay bench.h outputs.h
put p032-mosfet bench.h
put p033-ssr bench.h outputs.h
put p034-ao-current bench.h analog.h ads1115.h aout.h
put p035-ao-volts bench.h aout.h
put p036-solenoid bench.h outputs.h
put p037-servo-valve bench.h
put p038-stepper bench.h
put p039-motor-start bench.h inputs.h outputs.h
put p040-speed-ref bench.h outputs.h aout.h
put p041-stack-light bench.h inputs.h outputs.h
put p042-fail-states bench.h outputs.h aout.h
put p043-pump-state bench.h inputs.h outputs.h analog.h ads1115.h loop420.h logic.h station.h
put p044-timers bench.h inputs.h outputs.h analog.h ads1115.h loop420.h logic.h station.h
put p045-lead-lag bench.h inputs.h outputs.h analog.h ads1115.h loop420.h logic.h station.h
put p046-pid-level bench.h inputs.h outputs.h analog.h ads1115.h loop420.h logic.h station.h aout.h
put p047-pid-temp bench.h inputs.h outputs.h logic.h
put p048-interlocks bench.h inputs.h outputs.h analog.h ads1115.h loop420.h logic.h station.h
put p049-first-out bench.h inputs.h outputs.h analog.h ads1115.h loop420.h logic.h station.h
put p050-alarms bench.h inputs.h outputs.h analog.h ads1115.h loop420.h logic.h station.h
put p051-totalizer bench.h inputs.h outputs.h analog.h ads1115.h loop420.h logic.h station.h
put p052-runtime bench.h inputs.h outputs.h analog.h ads1115.h loop420.h logic.h station.h
put p053-hoa-modes bench.h inputs.h outputs.h analog.h ads1115.h loop420.h logic.h station.h
put p054-fail-safe bench.h inputs.h outputs.h analog.h ads1115.h loop420.h logic.h station.h
put p055-rs485-echo bench.h
put p055-rs485-ping bench.h
put p056-register-map bench.h inputs.h outputs.h analog.h ads1115.h loop420.h logic.h station.h pecanflat.h modbus.h stationmap.h
put p057-rtu-server bench.h inputs.h outputs.h analog.h ads1115.h loop420.h logic.h station.h pecanflat.h modbus.h stationmap.h mbserver.h mbrtu.h
put p058-rtu-client bench.h modbus.h mbrtu.h
put p059-drive-sim bench.h modbus.h mbserver.h mbrtu.h
put p059-poll-two bench.h modbus.h mbrtu.h poller.h
put p060-workbench bench.h modbus.h mbrtu.h
put p061-exceptions bench.h modbus.h mbrtu.h
put p062-word-order bench.h modbus.h mbserver.h mbrtu.h
put p063-sniffer bench.h modbus.h
put p064-tcp-server bench.h modbus.h net.h secrets.example.h gwmap.h mbserver.h mbtcp.h
put p065-tcp-client bench.h modbus.h net.h secrets.example.h mbtcp.h
put p066-gateway bench.h modbus.h net.h secrets.example.h gwmap.h mbserver.h mbtcp.h mbrtu.h
put p067-comm-loss bench.h modbus.h mbrtu.h poller.h
put p068-ignition bench.h modbus.h net.h secrets.example.h gwmap.h mbserver.h mbtcp.h mbrtu.h poller.h
put p069-mqtt-publish bench.h modbus.h mbrtu.h poller.h net.h secrets.example.h mqtt.h edge.h
put p070-mqtt-commands bench.h modbus.h mbrtu.h poller.h net.h secrets.example.h mqtt.h edge.h
put p071-spb-birth bench.h modbus.h mbrtu.h poller.h net.h secrets.example.h mqtt.h spb.h clock.h edge.h spbnode.h
put p072-spb-data bench.h modbus.h mbrtu.h poller.h net.h secrets.example.h mqtt.h spb.h clock.h edge.h spbnode.h
put p073-store-forward bench.h modbus.h mbrtu.h poller.h net.h secrets.example.h mqtt.h spb.h clock.h edge.h spbnode.h
put p074-ntp bench.h modbus.h mbrtu.h poller.h net.h secrets.example.h mqtt.h spb.h clock.h edge.h spbnode.h
put p075-rtc bench.h modbus.h mbrtu.h poller.h net.h secrets.example.h mqtt.h spb.h clock.h edge.h spbnode.h ds3231.h
put p076-rest bench.h modbus.h mbrtu.h poller.h net.h secrets.example.h clock.h edge.h
put p077-can-tank bench.h mcp2515.h
put p077-can-base bench.h mcp2515.h
put p078-lora-tank bench.h sx1276.h
put p078-lora-base bench.h sx1276.h
put p079-sd-log bench.h modbus.h mbrtu.h poller.h net.h secrets.example.h clock.h ds3231.h edge.h
put p080-i2c-bus bench.h net.h secrets.example.h clock.h ds3231.h
put p081-lcd-faceplate bench.h modbus.h mbrtu.h poller.h edge.h lcd2004.h screens.h
put p082-oled-trend bench.h modbus.h mbrtu.h poller.h edge.h font5x7.h ssd1306.h trend.h
put p083-tft-hmi bench.h net.h secrets.example.h mqtt.h font5x7.h ili9341.h xpt2046.h
put p084-keypad-setpoint bench.h modbus.h mbrtu.h poller.h edge.h lcd2004.h keypad.h entry.h screens.h
put p085-web-hmi bench.h modbus.h mbrtu.h poller.h net.h secrets.example.h clock.h edge.h httpd.h webapi.h
put p086-alarm-summary bench.h modbus.h mbrtu.h poller.h net.h secrets.example.h clock.h edge.h lcd2004.h keypad.h entry.h alarms.h screens.h
put p087-retain-station bench.h inputs.h outputs.h analog.h ads1115.h loop420.h logic.h station.h pecanflat.h modbus.h stationmap.h mbserver.h mbrtu.h retain.h
put p087-retain-edge bench.h modbus.h mbrtu.h poller.h net.h secrets.example.h mqtt.h spb.h clock.h edge.h spbnode.h ds3231.h retain.h
put p088-event-log bench.h modbus.h mbrtu.h poller.h net.h secrets.example.h clock.h edge.h lcd2004.h keypad.h entry.h alarms.h events.h screens.h
put p090-push-screen bench.h modbus.h mbrtu.h poller.h net.h secrets.example.h clock.h edge.h httpd.h webapi.h
put p091-watchdog-station bench.h inputs.h outputs.h analog.h ads1115.h loop420.h logic.h station.h pecanflat.h modbus.h stationmap.h mbserver.h mbrtu.h retain.h watchdog.h
put p092-brownout-station bench.h inputs.h outputs.h analog.h ads1115.h loop420.h logic.h station.h pecanflat.h modbus.h stationmap.h mbserver.h mbrtu.h retain.h watchdog.h powerfail.h
put p094-access-levels bench.h modbus.h mbrtu.h poller.h net.h secrets.example.h clock.h edge.h lcd2004.h keypad.h entry.h alarms.h events.h screens.h access.h watchdog.h
put p094-web-password bench.h modbus.h mbrtu.h poller.h net.h secrets.example.h clock.h edge.h httpd.h webapi.h
put p095-mqtt-tls bench.h modbus.h mbrtu.h poller.h net.h secrets.example.h mqtt.h edge.h
put p096-pump-station bench.h inputs.h outputs.h analog.h ads1115.h loop420.h logic.h station.h pecanflat.h modbus.h stationmap.h mbserver.h mbrtu.h retain.h watchdog.h powerfail.h
put p097-tank-rtu bench.h inputs.h analog.h logic.h modbus.h mbserver.h mbrtu.h retain.h watchdog.h tank.h tankmap.h
put p098-polling-master bench.h modbus.h net.h secrets.example.h mbserver.h mbtcp.h mbrtu.h poller.h site.h
put p100-callout bench.h modbus.h net.h secrets.example.h mbserver.h mbtcp.h mbrtu.h poller.h site.h mqtt.h callout.h

echo "lib/Bench copied into 99 project folders."
