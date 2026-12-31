# GEZEITEN

Stereo filter effect with step sequencer (VST3, AU, standalone) for macOS and Windows.

![Interface](docs/screenshot.png)

- two multimode filters (low-pass, band-pass, high-pass, notch) with separate Q and resonance, 2x oversampling, in-tune self-oscillation
- five routings: stereo, serial, parallel and two with feedback, also through the effect
- per filter one LFO with 64 shapes, envelope and envelope follower
- sequencer with 32 steps, 7 lanes and 8 patterns
- sequencer, LFOs, delays and effect modulation locked to the DAW's tempo and song position
- 15 effects before or after the filter, noise and metal source, VCA with drive
- XY pad that records into the steps
- 256 presets in 16 styles, random for everything or per section

GEZEITEN is an independent plug-in with its own code and design. The idea of "two filters plus sequencer plus fed-back effect" is inspired by hardware filter boxes; there is no connection to their makers.

Build: `cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --config Release`

Sound test: `c++ -std=c++17 -O3 -ISource Tests/EngineTest.cpp -o engine-test && ./engine-test`

Font: Familjen Grotesk (SIL Open Font License, see `Fonts`).
