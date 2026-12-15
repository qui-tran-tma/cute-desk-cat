#include "hw/sound.h"

#include "pins.h"

static const uint8_t CH_BUZZ = 4;  // LEDC channels 0-3 are the motors

Sound sound;

const Glide SND_SETUP_ON[] = {{660, 660, 80}, {0, 0, 20}, {880, 880, 80}, {0, 0, 20}, {1320, 1320, 140}, {0, 0, 0}};
const Glide SND_SETUP_OFF[] = {{1320, 1320, 80}, {0, 0, 20}, {880, 880, 80}, {0, 0, 20}, {660, 660, 140}, {0, 0, 0}};
const Glide SND_OK[] = {{1047, 1047, 90}, {0, 0, 20}, {1568, 1568, 160}, {0, 0, 0}};

void Sound::begin() {
  ledcSetup(CH_BUZZ, 2000, 10);
  ledcAttachPin(PIN_BUZZER, CH_BUZZ);
  ledcWriteTone(CH_BUZZ, 0);
}

void Sound::play(const Glide* seq, bool loop) {
  seq_ = seq;
  loop_ = loop;
  idx_ = 0;
  t0_ = millis();
}

void Sound::stop() {
  seq_ = nullptr;
  ledcWriteTone(CH_BUZZ, 0);
}

void Sound::update() {
  if (!seq_) return;
  const Glide& g = seq_[idx_];
  if (g.ms == 0) {
    if (loop_) {
      idx_ = 0;
      t0_ = millis();
      return;
    }
    stop();
    return;
  }
  uint32_t el = millis() - t0_;
  if (el >= g.ms) {
    idx_++;
    t0_ = millis();
    return;
  }
  if (g.f0 == 0) {
    ledcWriteTone(CH_BUZZ, 0);
  } else {
    ledcWriteTone(CH_BUZZ, g.f0 + (int32_t(g.f1) - int32_t(g.f0)) * int32_t(el) / int32_t(g.ms));
  }
}
