# KNURR

Mono bass synth with a 32-step sequencer: VST3, Audio Unit and app for macOS, VST3 and app for Windows, and one HTML file for the browser. All versions share the same C++ sound engine and interface.

**Download:** [KNURR.zip](https://github.com/donkirschbaum/CLAUDE/releases/download/knurr-latest/KNURR.zip)

- Two oscillators with FM, spread, sub and noise; six filter types including a vowel filter; four kinds of dirt; width, echo and room
- A wobble rate for every single step, plus accent, slide, repeats and chance
- 1024 presets in 16 categories, each rendered and level matched
- Random basslines in key (10 styles), sound mutation, undo, own presets
- Audio and MIDI export, by drag and drop in the plug-in

## Folders
- `Engine/` sound engine, parameter table, bassline generator, MIDI writer (plain C++17, no dependencies)
- `Source/` JUCE plug-in shell
- `Web/` interface and WebAssembly build. `python3 Web/build.py` writes `Web/index.html` (needs `pip install ziglang`)
- `Tools/` preset library: edit `presets.txt`, then `c++ -O3 Tools/make_presets.cpp -o mk && ./mk Tools/presets.txt Web/presets.json`

## Build
```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```
On Windows get the WebView2 package first, see `.github/workflows/build-knurr.yml`.

## Licenses
JUCE is used under AGPLv3. The font Familjen Grotesk is under the SIL Open Font License (`Web/font-LICENSE.txt`).
KNURR is an independent instrument and is not connected to any other product or maker.
