@echo off
setlocal
cd /d "%~dp0"
if not defined ZIG set "ZIG=zig"
if not exist "..\build\plugins" mkdir "..\build\plugins"
"%ZIG%" cc -target x86_64-windows-gnu -x c++ -std=c++17 -fms-extensions -fexceptions -O2 -Wall -c VanIty.cpp -o ../build/plugin.o
if errorlevel 1 exit /b 1
"%ZIG%" cc -target x86_64-windows-gnu -shared -s ../build/plugin.o -luser32 -lgdi32 -o ../build/plugins/VanIty.asi
if errorlevel 1 exit /b 1
echo Build complete: ..\build\plugins\VanIty.asi
