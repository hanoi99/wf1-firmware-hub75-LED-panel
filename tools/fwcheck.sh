#!/bin/bash
# Syntax/type check of the firmware files the simulator does not cover (WiFi, web server,
# FreeRTOS task, RTC) against small stub headers. Does NOT replace a real PlatformIO build,
# but catches typos and wrong interfaces between the project's own classes.
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
rc=0
python3 "$ROOT/tools/check_includes.py" || rc=1
for f in main.cpp network/WebController.cpp network/NetworkService.cpp \
         services/TimeService.cpp services/SolarCalc.cpp storage/SettingsStore.cpp; do
  out=$(g++ -std=c++17 -fsyntax-only -Wall -Wextra -Wno-unused-parameter -DARDUINO=100 -DWF1=1 \
      -include "$ROOT/tools/sim/stubs/freertos_stub.h" \
      -I"$ROOT/src" -I"$ROOT/tools/sim/stubs" -I"$ROOT/tools/sim/shim" -I"$ROOT/lib/Adafruit-GFX-Library" \
      -I"$ROOT/lib/I2C_BM8563/src" "$ROOT/src/$f" 2>&1 | grep -E "error|warning")
  if [ -n "$out" ]; then echo "== $f"; echo "$out" | head -10; rc=1; fi
done
[ $rc -eq 0 ] && echo "fwcheck: OK"
exit $rc
