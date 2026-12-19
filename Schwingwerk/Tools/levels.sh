#!/bin/bash
# Gleicht die Lautstärke aller Klänge an und baut die Daten neu
set -e; cd "$(dirname "$0")/.."; rm -f Tools/levels.json; python3 Tools/build.py
T=$(mktemp -d); ${CXX:-c++} -std=c++17 -O3 -ffast-math -fno-finite-math-only Tests/EngineTest.cpp -o "$T/t"; "$T/t" levels > "$T/l.json"; mv "$T/l.json" Tools/levels.json; python3 Tools/build.py
