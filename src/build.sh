#!/usr/bin/env sh
set -eu
cd "$(dirname "$0")"
: "${ZIG:=zig}"
mkdir -p ../build/plugins
"$ZIG" cc -target x86_64-windows-gnu -x c++ -std=c++17 -fms-extensions -fexceptions -O2 -Wall -c VanIty.cpp -o ../build/plugin.o
"$ZIG" cc -target x86_64-windows-gnu -shared -s ../build/plugin.o -luser32 -lgdi32 -o ../build/plugins/VanIty.asi
