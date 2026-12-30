# KNETWERK

A sculpting sampler for the browser and as a plug-in (VST3, AU, standalone; macOS and Windows).
It follows the idea of a modern four-track sculpting sampler, with its own name, design, sounds and code. It is not affiliated with Torso Electronics.

![KNETWERK](docs/screenshot.png)

- **4 tracks**, each with Source (Tape, Poly, Input) > Grain > Filter > Color > Space > Mixer
- **4 modulators per track** (LFOs, random, drift, envelope, follower) on 35 targets
- **Sequencer per track** with 16 steps, direction, chance and gate
- **Key Lock** with root key and 18 scales; sequences, keys, pitch, grain pitch and resonator follow it
- **Master BPM and Host**: in the DAW, Host follows tempo and transport; in the browser it follows MIDI clock (Chrome, Edge)
- **1024 presets** in 16 categories, previous / next, search, own sounds
- **RANDOM** for everything, a small dice in every section, undo and redo
- 64 built-in sounds, all synthesised; load your own files or record input and master (16 s per track)
- Plug-in: mix output plus four track outputs, 351 automatable parameters

## Build
`Web/build.sh` builds the page (needs `pip install ziglang`). Plug-in: `cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --config Release`.
The presets come from hand-written recipes in `Source/Presets.h`; `Source/Trims.h` holds their measured levels (`EngineTest trims`).

## Licence
AGPL v3, see `LICENSE` (JUCE is used under the AGPL). Fonts: SIL Open Font Licence, see `Web/fonts`.
