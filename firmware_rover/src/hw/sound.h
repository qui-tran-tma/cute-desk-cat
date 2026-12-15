// Passive piezo on PIN_BUZZER, LEDC channel 4 (timer 2). Plays glide sequences without blocking.
#pragma once
#include <Arduino.h>

struct Glide {
  uint16_t f0, f1, ms;  // f0 == 0 -> rest, ms == 0 -> end
};

class Sound {
 public:
  void begin();
  void play(const Glide* seq, bool loop = false);
  void stop();
  void update();

 private:
  const Glide* seq_ = nullptr;
  bool loop_ = false;
  uint8_t idx_ = 0;
  uint32_t t0_ = 0;
};

extern Sound sound;

// System sounds, the same for every persona.
extern const Glide SND_SETUP_ON[];
extern const Glide SND_SETUP_OFF[];
extern const Glide SND_OK[];
