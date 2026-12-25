# STUDIO HOUSE VOCAL 0.2

Cloud TTS + waveform/slice editor prototype, stored in the existing CLAUDE repository under /studio-house-vocal.

## Run locally
1. Install Node.js 20+
2. `cd studio-house-vocal && npm install`
3. Set `ELEVENLABS_API_KEY` in your server environment.
4. Start with `npm start` and open http://localhost:3000

Optional: set `PORT`.

## Cloud voice setup
The app calls the ElevenLabs Text-to-Speech API from the server. API credentials are never sent to the browser. Add a licensed ElevenLabs Voice ID in the UI. Do not use a voice without authorization/consent.

## Implemented
- Server-side cloud TTS adapter
- Generated MP3 decoded into Web Audio
- Real waveform rendering from decoded audio
- Estimated word slices with editable labels
- Reorder slices, add, split, duplicate, delete, reverse
- Playback with speed and pitch controls
- Export full edited sequence or selected slice as WAV
- BPM and loop-length UI controls

## Known limitations
- Word boundaries are estimated by character length, not forced alignment; refine via waveform markers / future alignment integration.
- Dragging reorders slice blocks; precision boundary editing is the next editor refinement.
- BPM/loop metadata are not yet time-stretch/beat-grid locked.
- FX rack is currently UI only; DSP effects are not wired.
- Host sync, AU/VST3 and DAW drag-and-drop are not implemented yet.
- The current service uses ElevenLabs multilingual_v2; provider plans, model availability, rate limits and pricing depend on the account.
