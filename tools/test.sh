#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build
for suite in framework motion; do
 "${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -g -I tools/firmware_shared tools/test_${suite}.cpp -o build/test_${suite}
 ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0}" ./build/test_${suite}
done
python3 tools/check_release.py
python3 -m unittest discover -s tools -p 'test_*.py'
