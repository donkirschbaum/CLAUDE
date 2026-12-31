# R1000

Drum machine with ten tracks, a synth and a sample layer per track, and a step sequencer. VST3, AU and standalone for macOS (Apple Silicon and Intel), VST3 and standalone for Windows (64 bit), and a browser version with the same engine.

**Download:** [R1000-Mac-Windows.zip](https://github.com/donkirschbaum/CLAUDE/releases/download/r1000-latest/R1000-Mac-Windows.zip) (everything) · [R1000-macOS.zip](https://github.com/donkirschbaum/CLAUDE/releases/download/r1000-latest/R1000-macOS.zip) · [R1000-Windows.zip](https://github.com/donkirschbaum/CLAUDE/releases/download/r1000-latest/R1000-Windows.zip) · [R1000-Web.html](https://github.com/donkirschbaum/CLAUDE/releases/download/r1000-latest/R1000-Web.html)

![R1000](docs/screenshot.png)

- **1152 presets** in 36 styles, each with a kit, eight patterns, a chain and effects, plus **768 single sounds** and your own presets
- **Master BPM, Master Tune, Master Random**, a dice for every section, undo and redo; dark and light look
- **48 synth models** and 335 factory samples, all computed in code
- **Own sample library:** import WAV, AIFF, FLAC, OGG and MP3, folders, preview; saved permanently and stored inside DAW projects
- **Sequencer:** 8 patterns up to 64 steps, chance, rolls, timing, conditions, step locks, motion recording, length, rate and direction per track, Euclidean fill, chain
- **Per track:** filter, drive, crush, six insert effects, punch, LFO, ducking, sends. **Master:** delay, reverb, filter, drive, compressor, lo-fi, roll, eight snapshots with morph
- **Export:** mix, all stems, single tracks and MIDI; in the plugin by dragging onto DAW tracks

Installation and controls: [Mac](INSTALL.txt), [Windows](packaging/INSTALL-Windows.txt)

## Structure
- `Source/Params.h`, `Voice.h`, `Factory.h`, `Engine.h`: parameters, synth models, samples, engine (C++17, no dependencies); `Source/Plugin*`: plugin shell (JUCE)
- `Tools/gen.js`: styles, presets and random; `Tools/check.js`: renders and measures them (`Web/build.sh full` checks all)
- `Web/build.sh`: builds `Web/index.html`, which also runs inside the plugin
- `Tests/`: engine, plugin shell, browser version

Inspired by the feature set of current hardware drum machines such as the Roland TR-1000. Code, sounds, patterns and interface are original; no affiliation with Roland and no circuit emulation. Font: Saira Semi Condensed (SIL OFL 1.1).
