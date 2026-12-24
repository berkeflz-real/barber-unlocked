#!/usr/bin/env bash
# Needs MinGW-w64 (g++ with C++20) on PATH. ./build.sh        builds build/barber_unlocked.asi
#                                           ./build.sh test   also builds build/test.dll (run_tests)
set -euo pipefail
cd "$(dirname "$0")"; mkdir -p build
M=third_party/minhook
F="-O2 -std=c++20 -DWIN32_LEAN_AND_MEAN -DNOMINMAX -D_WIN32_WINNT=0x0A00 -Isrc -Ithird_party/vise -I$M/include -shared -static -s"
for s in hook buffer trampoline hde/hde64; do gcc -O2 -w -I$M/include -c $M/src/$s.c -o build/mh_$(basename $s).o; done
g++ $F -Wall -Wextra src/barber_unlocked.cpp src/game_image.cpp build/mh_*.o -o build/barber_unlocked.asi -Wl,--kill-at -Wl,--no-insert-timestamp
if [ "${1:-}" = test ]; then g++ $F -w tests/test.cpp src/game_image.cpp build/mh_*.o -o build/test.dll; fi
