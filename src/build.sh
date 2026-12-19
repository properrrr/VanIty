#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p ../build/plugins
Z=${ZIG:-zig}
"$Z" cc -target x86_64-windows-gnu -x c++ -std=c++17 -fms-extensions -fexceptions -fasync-exceptions -O2 -Wall -c VanIty.cpp -o plugin.o
"$Z" cc -target x86_64-windows-gnu -shared -s plugin.o -luser32 -lgdi32 -o ../build/plugins/VanIty.asi
