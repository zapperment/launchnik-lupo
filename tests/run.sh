#!/bin/sh
# Builds and runs the tests of what can be tested without Reason: reading
# the control input, which loop is selected, the timing of loops,
# writing into a layer, the lanes, their moonwalks and the playhead. PolyCV.h needs the SDK's
# JukeboxTypes.h: set JUKEBOX_SDK_DIR if the repository is not in the SDK's
# Examples folder, and CXX to use another compiler than clang++, and CXXFLAGS for flags it needs
# (on Windows with the SDK's clang 15 and a newer MSVC library,
# -D_CRT_USE_BUILTIN_OFFSETOF -D_ALLOW_COMPILER_AND_STL_VERSION_MISMATCH).
set -e
cd "$(dirname "$0")"
SDK="${JUKEBOX_SDK_DIR:-../../..}"
CXX="${CXX:-clang++}"
mkdir -p build
"$CXX" $CXXFLAGS -std=c++17 -Wall -Wextra -I"$SDK/API" -o build/ControlInputTest ControlInputTest.cpp ../ControlInput.cpp ../PolyCV.cpp
"$CXX" $CXXFLAGS -std=c++17 -Wall -Wextra -o build/LoopSelectionTest LoopSelectionTest.cpp ../LoopSelection.cpp
"$CXX" $CXXFLAGS -std=c++17 -Wall -Wextra -o build/LoopClockTest LoopClockTest.cpp ../LoopClock.cpp
"$CXX" $CXXFLAGS -std=c++17 -Wall -Wextra -o build/LayerWriterTest LayerWriterTest.cpp ../LayerWriter.cpp
"$CXX" $CXXFLAGS -std=c++17 -Wall -Wextra -o build/LanesTest LanesTest.cpp ../Lanes.cpp
"$CXX" $CXXFLAGS -std=c++17 -Wall -Wextra -o build/MoonwalkTest MoonwalkTest.cpp ../Moonwalk.cpp ../Lanes.cpp
"$CXX" $CXXFLAGS -std=c++17 -Wall -Wextra -o build/PlayheadTest PlayheadTest.cpp ../Playhead.cpp
./build/ControlInputTest
./build/LoopSelectionTest
./build/LoopClockTest
./build/LayerWriterTest
./build/LanesTest
./build/MoonwalkTest
./build/PlayheadTest
