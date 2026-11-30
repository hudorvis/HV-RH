#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
CLI="${ARDUINO_CLI:-arduino-cli}"
"$CLI" core list | awk '$1=="esp32:esp32" && $2=="3.3.8" {found=1} END {exit !found}' || {
  echo 'Install esp32:esp32@3.3.8 before building.' >&2; exit 1;
}
for node in CTRL RH CTRL_TS; do
  fqbn="esp32:esp32:Edgebox-ESP-100"
  if [[ "$node" == CTRL_TS ]]; then fqbn="esp32:esp32:esp32s3:CDCOnBoot=cdc"; fi
  "$CLI" compile --fqbn "$fqbn" --libraries "$PWD/libraries" \
    --build-property "compiler.cpp.extra_flags=-DHVRH_EDGEBOX_ESP100_CONFIRMED=${EDGEBOX_PROFILE_CONFIRMED:-1}" \
    --warnings all --build-path "$PWD/build/$node" --output-dir "$PWD/dist/$node" "$PWD/firmware/$node"
done

python3 scripts/make_manifest.py
