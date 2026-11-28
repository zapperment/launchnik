#!/bin/sh
# Builds and runs the tests for the rules, without Reason or the SDK.
set -e
cd "$(dirname "$0")"
mkdir -p build
clang++ -std=c++17 -Wall -Wextra -o build/LauncherTest LauncherTest.cpp ../Launcher.cpp
clang++ -std=c++17 -Wall -Wextra -o build/PressTest PressTest.cpp ../Press.cpp ../Launcher.cpp
clang++ -std=c++17 -Wall -Wextra -o build/BigDisplayTest BigDisplayTest.cpp ../BigDisplay.cpp ../Launcher.cpp
# Live.h uses Blamsoft's PolyCV.h, which needs the SDK's JukeboxTypes.h.
clang++ -std=c++17 -Wall -Wextra -I../../../API -o build/LiveTest LiveTest.cpp ../Live.cpp ../PolyCV.cpp
./build/LauncherTest
./build/PressTest
./build/BigDisplayTest
./build/LiveTest
cd ..
luajit tools/check-names.lua
