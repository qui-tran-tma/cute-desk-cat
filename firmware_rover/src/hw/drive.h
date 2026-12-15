// Two N20s on an MX1508, LEDC channels 0-3 at 20 kHz. Plays step sequences or remote speeds,
// ramped, with the trim / inversion / stall floor from config.h.
#pragma once
#include <Arduino.h>

#include "config.h"

struct Step {
  int16_t l, r;  // -255..255
  uint16_t ms;   // 0 -> end
};

class Drive {
 public:
  void holdLow();  // first thing in setup(): the MX1508 reads floating inputs as "run"
  void begin();
  void play(const Step* seq);
  void remote(int l, int r);
  void stop();
  bool busy() const { return seq_ != nullptr || remoteOn_ || curL_ || curR_; }
  bool remoteActive() const { return remoteOn_; }
  int turnSign() const { return (curL_ > curR_ + 40) ? 1 : (curR_ > curL_ + 40) ? -1 : 0; }
  void setLimit(int lim) { limit_ = lim; }
  void update();
  // Before deep sleep: all inputs low (MX1508 standby) and held there. Safe to call on a
  // timer wake too, where the pins are still held from the last sleep.
  void park();
  static bool fitted() {
#ifdef NO_MOTORS
    return false;
#else
    return true;
#endif
  }

 private:
  void setTarget(int l, int r);

  const Step* seq_ = nullptr;
  uint8_t idx_ = 0;
  uint32_t t0_ = 0, last_ = 0, remoteAt_ = 0;
  bool remoteOn_ = false;
  int tgtL_ = 0, tgtR_ = 0, curL_ = 0, curR_ = 0, limit_ = 255;
};

extern Drive drive;

// Shared desk-safe moves: each ends about where it started. Personas may add their own.
extern const Step MOVE_WIGGLE[];    // left-right-left
extern const Step MOVE_BOUNCE[];    // forward-back twice
extern const Step MOVE_SPIN[];      // one full turn (SPIN_MS), pause, and the same turn back
static const uint16_t MOVE_SPIN_MS = 2 * SPIN_MS + 250;  // how long MOVE_SPIN runs
extern const Step MOVE_WOBBLE[];    // slow wobble
extern const Step MOVE_GRUMPY[];    // shake, back off, come back
extern const Step MOVE_SWAY[];      // slow sway
extern const Step MOVE_HOP_BACK[];  // hop back and return
extern const Step MOVE_NOD[];       // tiny forward-back
extern const Step MOVE_LOOK_L[];    // turn left, pause, turn back
extern const Step MOVE_LOOK_R[];
