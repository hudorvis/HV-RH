#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
CLI="${ARDUINO_CLI:-arduino-cli}"
version="$(cat VERSION.txt)"
"$CLI" core list | awk '$1=="esp32:esp32" && $2=="3.3.8" {found=1} END {exit !found}' || { echo 'ESP32 core 3.3.8 required'; exit 1; }
for node in CTRL RH CTRL_TS; do
  label="${node}_EDGEBOX"
  fqbn="esp32:esp32:Edgebox-ESP-100"
  if [[ "$node" == CTRL_TS ]]; then label=CTRL_TS; fqbn="esp32:esp32:esp32s3:CDCOnBoot=cdc"; fi
  sketch="$PWD/HV_RH_${label}_v${version}"
  "$CLI" compile --fqbn "$fqbn" --build-property "compiler.cpp.extra_flags=-DHVRH_EDGEBOX_ESP100_CONFIRMED=1" --warnings all --build-path "$PWD/build/$node" --output-dir "$PWD/dist/$node" "$sketch"
done
python3 tools/make_manifest.py
