#pragma once
/* What the native modules share with the host: tempo, MIDI and the stem taps. */
struct SamShared {
  double bpm = 122, ppq = 0; bool playing = false, restart = false, jump = false, host = false;
  int midi[128][3]; int mn = 0;
  float tap[34] = {}, peak[34] = {};
};
extern thread_local SamShared* sam_cur;
