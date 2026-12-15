// A persona is the character on the rover: its face, its voice and its moves.
// The hardware, gestures, sleep/clock and Wi-Fi setup are shared (src/main.cpp, src/hw, src/net).
//
// Exactly one persona is linked into a build; the PlatformIO env picks it (platformio.ini):
//   pio run -e cat     src/persona/cat.cpp
//   pio run -e dog     src/persona/dog.cpp
//   pio run -e walle   src/persona/walle.cpp
//
// A new persona: copy one of those files, fill in MOODS (one row per Mood, same order), FIDGETS
// and drawFace(), define PERSONA, and add an env that links it.
#pragma once
#include <Arduino.h>

#include "config.h"
#include "hw/drive.h"
#include "hw/sound.h"

// The mood slots every persona fills. Gestures pick them (main.cpp: onTaps, pollTouch):
//   1 tap Happy, 2 taps Excited, 3 taps Zoomies (then Dizzy), 4+ taps Grumpy,
//   hold Love (then Content), tap while napping Startled, waking Hello, no touch Sleepy.
// Clock is drawn by the shared code, not the persona.
enum class Mood : uint8_t { Idle, Happy, Excited, Zoomies, Dizzy, Grumpy, Love, Content, Startled, Hello, Sleepy, Clock, COUNT };

struct MoodDef {
  const Glide* snd;  // nullptr: silent
  bool loopSnd;
  const Step* move;  // nullptr: stand still. Keep moves desk-safe: end about where they started
  uint16_t ms;       // how long it lasts (Love: at least this long, and while held)
  Mood next;         // and what comes after (Sleepy: ignored, the clock follows)
};

// An idle fidget: a move, and where the eyes look meanwhile (-1 left, 0 unchanged, 1 right).
struct Fidget {
  const Step* move;
  int8_t look;
};

// Everything drawFace() needs for one frame. The buffer is already cleared; the shared code
// adds the battery icon and the hold bar on top and sends it.
struct Face {
  Mood mood;
  uint32_t now;  // millis()
  uint32_t in;   // ms since this mood started
  float lookX;   // -1..1, eased
  float lookY;   // -1..1, eased
  float open;    // 0..1, blink
};

struct Persona {
  const char* name;    // "Kitten Rover": serial log, setup page title
  const char* apSsid;  // setup access point name (password: AP_PASS in config.h)
  const MoodDef* moods;  // Mood::COUNT rows, indexed by Mood
  const Fidget* fidgets;
  uint8_t fidgetCount;
  void (*drawFace)(const Face& f);
};

extern const Persona PERSONA;

#define PERSONA_CHECK_MOODS(table) \
  static_assert(sizeof(table) / sizeof(table[0]) == (size_t)Mood::COUNT, "one MoodDef per Mood, in enum order")
