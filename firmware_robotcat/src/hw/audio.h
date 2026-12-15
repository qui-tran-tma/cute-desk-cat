// Little synth: the MAX98357A (I2S0, mono, AUDIO_RATE, src/hw/audio.cpp), or a passive piezo on
// PIN_BUZZER (src/hw/audio_piezo.cpp, square-wave tones; noise and purr are imitated).
// A background task plays note sequences; play() returns at once.
#pragma once
#include <Arduino.h>

enum class Wave : uint8_t {
  Sine,
  Tri,
  Square,
  Voice,  // sine + 2nd + 3rd harmonic: nasal, good for meows
  Noise,  // white noise (hiss). f ignored
  Purr,   // low rumble: filtered noise pulsing at f Hz (~25)
};

struct Note {
  uint16_t f0, f1, ms;  // glide f0 -> f1 Hz over ms. ms == 0 ends the sequence
  Wave wave;
  uint8_t vol;          // 0-100; 0 = rest
};

#define REST(ms) {0, 0, ms, Wave::Sine, 0}
#define END {0, 0, 0, Wave::Sine, 0}

namespace audio {
void begin();
void play(const Note* seq, bool loop = false);
void stop();
bool playing();
void end();  // before deep sleep: silence, stop the I2S clocks
}  // namespace audio
