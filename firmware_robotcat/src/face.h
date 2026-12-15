// The cat: moods, their sounds and timing, and the face drawn for each on the round screen.
#pragma once
#include <Arduino.h>

#include "hw/audio.h"

// Gestures pick them (main.cpp: onTaps, pollTouch):
//   1 tap Happy, 2 taps Excited, 3 taps Zoomies (then Dizzy), 4+ taps Grumpy,
//   hold Love (then Content), tap while napping Startled, waking Hello, no touch Sleepy.
// Clock is drawn by the shared code (hw/display.cpp), not drawFace().
enum class Mood : uint8_t { Idle, Happy, Excited, Zoomies, Dizzy, Grumpy, Love, Content, Startled, Hello, Sleepy, Clock, COUNT };

struct MoodDef {
  const Note* snd;  // nullptr: silent
  bool loopSnd;
  uint16_t ms;      // how long it lasts (Love: at least this long, and while held)
  Mood next;        // and what comes after (Sleepy: ignored, the clock follows)
};

extern const MoodDef MOODS[(int)Mood::COUNT];

// Everything drawFace() needs for one frame. It fills the whole canvas; main adds the battery.
struct Face {
  Mood mood;
  uint32_t now;  // millis()
  uint32_t in;   // ms since this mood started
  float lookX;   // -1..1, eased
  float lookY;   // -1..1, eased
  float open;    // 0..1, blink
};

void drawFace(const Face& f);
