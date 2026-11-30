#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build
"${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -g \
  -I libraries/HVRH/src tests/test_framework.cpp -o build/test_framework
ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0}" ./build/test_framework

"${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -g -I libraries/HVRH/src tests/test_motion.cpp -o build/test_motion
ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0}" ./build/test_motion
python3 -m unittest discover -s tests -p "test_srvr.py"
