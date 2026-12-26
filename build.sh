#!/bin/sh
# Builds wawss.dll and wawss.exe (32 bit) with llvm-mingw. "sh build.sh test": with the test commands, in build/test only.
set -e
cd "$(dirname "$0")"
BIN=${LLVM_MINGW:-$(ls -d /c/Tools/llvm-mingw-* | head -1)}/bin
FLAGS="-std=c++20 -O2 -Wall -static -s"
OUT=build
[ "$1" = test ] && OUT=build/test && FLAGS="$FLAGS -DWAWSS_TEST"
mkdir -p "$OUT"
"$BIN/i686-w64-mingw32-clang++" $FLAGS -shared -o "$OUT/wawss.dll" src/wawss.cpp -luser32 -lhid -lsetupapi -lwinmm -lgdi32 -lole32 -luuid -lwindowscodecs
"$BIN/i686-w64-mingw32-clang++" $FLAGS -mwindows -municode -o "$OUT/wawss.exe" src/launcher.cpp -lshell32
ls -la "$OUT"
