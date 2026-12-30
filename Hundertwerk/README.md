# HUNDERTWERK

Modular rack made only of modules that work like the 100 series of the 1960s, for house, dub, techno, tech house, tribal and rominimal. Every preset and every RANDOM rack is fully patched and plays at once. VST3, AU and standalone for macOS (Apple Silicon and Intel), VST3 and standalone for Windows (64 bit) and a browser version with the same sound engine.

**Download:** [HUNDERTWERK-macOS.zip](https://github.com/donkirschbaum/CLAUDE/releases/download/hundertwerk-latest/HUNDERTWERK-macOS.zip) · [HUNDERTWERK-Windows.zip](https://github.com/donkirschbaum/CLAUDE/releases/download/hundertwerk-latest/HUNDERTWERK-Windows.zip) · [HUNDERTWERK-Web.html](https://github.com/donkirschbaum/CLAUDE/releases/download/hundertwerk-latest/HUNDERTWERK-Web.html)

![HUNDERTWERK](docs/screenshot.png)

- **192 presets**, 32 per style, level matched
- **RANDOM** builds a new rack with 32 to 46 modules and 90 to 150 cables. Rhythm, Sound, Cables and each module can be rolled on their own
- **Rhythm by cable:** there are no drum modules. Drums are generators, noise, envelopes and gates, triggered by cables from the sequencer stages
- **HOST** button: tempo, position and start/stop from the DAW (browser: MIDI clock)
- **Export:** drag audio (seamless WAV loop) and MIDI (drums, bass, chords, lead) into the DAW, plus live MIDI out

Use and installation: [Mac](INSTALL.txt), [Windows](packaging/INSTALL-Windows.txt)

## Modules
| No. | Module | | No. | Module |
|---|---|---|---|---|
| 102 | Stereo Locator | | 156 | Control Voltage Processor |
| 106 | Six Channel Mixer | | 158 | Dual Sine Sawtooth |
| 107 | Voltage Controlled Mixer | | 160 | White Noise |
| 110 | Dual Gate | | 165 | Dual Random Voltage |
| 111 | Dual Ring Modulator | | 175 | Dual Equalizer |
| 112 | Touch Keyboard (MIDI in) | | 180 | Dual Attack Generator |
| 120 | Distributor | | 185 | Frequency Shifter |
| 123 | Sequential Voltage Source, 8 stages | | 190 | Dual Reverberation |
| 130 | Envelope Detector | | 191 | Sharp Cutoff Filter |
| 132 | Waveform Synthesizer | | 192 | Dual Low Pass |
| 140 | Timing Pulse Generator | | 194 | Bandpass Filter |
| 144 | Dual Square Wave | | 195 | Octave Formant Filter |
| 146 | Sequential Voltage Source, 16 stages | | 196 | Phase Shifter |
| 148 | Harmonic Generator | | – | Console: stereo output and tape echo |
| 155 | Dual Integrator | | | |

Differences from the historic modules: the timing generator follows the song clock and has swing, sequencer rows can snap to semitones, the sine/sawtooth generator has a sync input, the gates have an accent input. The series had no delay, so the echo is a tape machine in the output console.

## Layout
- `Source/Engine.h` – sound engine and patching (C++17, no JUCE), `Source/Export.h` – MIDI file
- `Source/Plugin*` – plugin shell (JUCE)
- `Tools/modules.js` – panels; `Tools/gen.js` – patch generator for the six styles
- `Tools/bank.js` – picks presets from measured patches; `Tools/check.js` – renders and measures all of them
- `Web/build.sh` – builds `Web/index.html`, which also runs in the plugin
- `Tests/` – sound engine and plugin shell

Inspired by the functions of the Buchla 100 series. Code, sounds, names and panels are original; this is not a circuit emulation and has no connection to Buchla. Font: Barlow (SIL OFL 1.1).
