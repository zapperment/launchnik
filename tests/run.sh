#!/bin/sh
# Builds and runs the tests for the rules, without Reason or the SDK.
set -e
cd "$(dirname "$0")"
mkdir -p build
clang++ -std=c++17 -Wall -Wextra -o build/LauncherTest LauncherTest.cpp ../Launcher.cpp
clang++ -std=c++17 -Wall -Wextra -o build/PressTest PressTest.cpp ../Press.cpp ../Launcher.cpp
clang++ -std=c++17 -Wall -Wextra -o build/BigDisplayTest BigDisplayTest.cpp ../BigDisplay.cpp ../Launcher.cpp
clang++ -std=c++17 -Wall -Wextra -o build/NameDefaultsTest NameDefaultsTest.cpp ../NameDefaults.cpp ../BigDisplay.cpp ../Launcher.cpp
clang++ -std=c++17 -Wall -Wextra -o build/LabelsTest LabelsTest.cpp ../Labels.cpp ../Launcher.cpp
# Live.h uses Blamsoft's PolyCV.h, which needs the SDK's JukeboxTypes.h.
clang++ -std=c++17 -Wall -Wextra -I../../../API -o build/LiveTest LiveTest.cpp ../Live.cpp ../PolyCV.cpp
./build/LauncherTest
./build/PressTest
./build/BigDisplayTest
./build/NameDefaultsTest
./build/LiveTest
cd ..
./tests/build/LabelsTest
luajit tools/check-names.lua
# NameAreas.h must be up to date with device_2D.lua, and the C++ code must
# show the defaults exactly where gui_functions.lua shows the names.
luajit tools/make-name-areas.lua --check
luajit tools/make-name-areas.lua --visibility > tests/build/visibility-lua.txt
./tests/build/NameDefaultsTest --visibility > tests/build/visibility-cpp.txt
cmp tests/build/visibility-lua.txt tests/build/visibility-cpp.txt
echo "Name visibility: Lua and C++ agree"
# The realtime code finds a name by the tag of its property.
luajit tools/check-names.lua --name-tags > tests/build/name-tags-lua.txt
./tests/build/NameDefaultsTest --name-tags > tests/build/name-tags-cpp.txt
cmp tests/build/name-tags-lua.txt tests/build/name-tags-cpp.txt
echo "Name tags: Lua and C++ agree"
