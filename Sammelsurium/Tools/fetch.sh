#!/bin/bash
# fetches the open-source module collections at pinned commits.  fetch.sh <target dir>
set -e; T="$(cd "$(dirname "$0")" && pwd)"; mkdir -p "$1/extra"; cd "$1"
try() { for i in 1 2 3 4; do "$@" && return 0; sleep $((i * 8)); done; return 1; }
get() { [ -d "$1/.git" ] && return 0; mkdir -p "$1"; git -C "$1" init -q; git -C "$1" remote add origin "$2"; try git -C "$1" fetch -q --depth 1 origin "$3"; git -C "$1" -c advice.detachedHead=false checkout -q FETCH_HEAD; }
python3 -c "import json;[print(k,*v) for k,v in json.load(open('$T/versions.json')).items()]" | while read -r d u c; do get "$d" "$u" "$c"; done
sub() { for m in $(git -C "$1" config -f .gitmodules --get-regexp path | awk '{print $2}'); do case "$1/$m" in Cardinal/deps/*) continue;; esac; case "$m" in carla|*HamptonHarmonics|*sonusmodular|*unless_modules|*surgext|*RTNeural|*ExpertSleepers*|*AriaModules|dep/pffft|dep/fuzzysearchdatabase|dep/speexdsp|dep/rtaudio|dep/rtmidi|metamodule*|*/metamodule*) continue;; esac; [ -n "$(ls -A "$1/$m" 2>/dev/null | grep -v '^.git$')" ] || try git -C "$1" submodule update -q --init --depth 1 "$m"; [ -f "$1/$m/.gitmodules" ] && sub "$1/$m"; done; return 0; }
sub Cardinal; sub extra/MADZINE-VCV
mkdir -p jansson-conf samplerate-conf speexdsp; cp "$T/conf/jansson_config.h" "$T/conf/jansson_private_config.h" jansson-conf/; cp "$T/conf/samplerate_config.h" samplerate-conf/config.h
cp -r speexdsp-git/include speexdsp/; cp speexdsp-git/libspeexdsp/resample.c speexdsp-git/libspeexdsp/*.h speexdsp/; cp "$T/conf/speexdsp_config_types.h" speexdsp/include/speex/
du -sh .
