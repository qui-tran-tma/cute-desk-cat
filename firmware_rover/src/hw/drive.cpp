#include "hw/drive.h"

#include <driver/gpio.h>

#include "config.h"
#include "pins.h"

#ifndef NO_MOTORS
static const uint8_t CH_ML_A = 0, CH_ML_B = 1, CH_MR_A = 2, CH_MR_B = 3;  // timers 0, 1
static const uint32_t MOTOR_HZ = 20000;
static const uint8_t PINS[4] = {PIN_ML_A, PIN_ML_B, PIN_MR_A, PIN_MR_B};
#endif

Drive drive;

const Step MOVE_WIGGLE[] = {{-130, 130, 130}, {130, -130, 260}, {-130, 130, 130}, {0, 0, 0}};
const Step MOVE_BOUNCE[] = {{150, 150, 110}, {-150, -150, 110}, {0, 0, 90},
                            {150, 150, 110}, {-150, -150, 110}, {0, 0, 0}};
const Step MOVE_SPIN[] = {{220, -220, SPIN_MS}, {0, 0, 250}, {-220, 220, SPIN_MS}, {0, 0, 0}};
const Step MOVE_WOBBLE[] = {{-100, 100, 150}, {100, -100, 300}, {-100, 100, 150}, {0, 0, 0}};
const Step MOVE_GRUMPY[] = {{-170, 170, 70}, {170, -170, 140}, {-170, 170, 140}, {170, -170, 140},
                            {-170, 170, 70}, {0, 0, 150},      {-170, -170, 200}, {0, 0, 500},
                            {150, 150, 230}, {0, 0, 0}};
const Step MOVE_SWAY[] = {{-90, 90, 300}, {90, -90, 600}, {-90, 90, 600},
                          {90, -90, 600}, {-90, 90, 300}, {0, 0, 0}};
const Step MOVE_HOP_BACK[] = {{-170, -170, 170}, {0, 0, 150}, {150, 150, 190}, {0, 0, 0}};
const Step MOVE_NOD[] = {{90, 90, 90}, {-90, -90, 90}, {0, 0, 0}};
const Step MOVE_LOOK_L[] = {{-120, 120, 220}, {0, 0, 900}, {120, -120, 220}, {0, 0, 0}};
const Step MOVE_LOOK_R[] = {{120, -120, 220}, {0, 0, 900}, {-120, 120, 220}, {0, 0, 0}};

#ifndef NO_MOTORS
static int ramp(int cur, int tgt, int step) {
  if (cur < tgt) return min(tgt, cur + step);
  if (cur > tgt) return max(tgt, cur - step);
  return cur;
}

static void out(uint8_t chA, uint8_t chB, int v, int trim) {
  int mag = abs(v);
  int duty = mag == 0 ? 0 : MIN_PWM + (mag * (255 - MIN_PWM)) / 255;
  duty = max(0, duty - trim);
  // MX1508: PWM on one input, the other low (coast between pulses)
  ledcWrite(chA, v > 0 ? duty : 0);
  ledcWrite(chB, v < 0 ? duty : 0);
}

void Drive::holdLow() {
  for (uint8_t p : PINS) {
    pinMode(p, OUTPUT);
    digitalWrite(p, LOW);
  }
}

void Drive::begin() {
  for (uint8_t ch = 0; ch < 4; ch++) {
    gpio_hold_dis((gpio_num_t)PINS[ch]);
    ledcSetup(ch, MOTOR_HZ, 8);
    ledcAttachPin(PINS[ch], ch);
    ledcWrite(ch, 0);
  }
}

void Drive::play(const Step* seq) {
  seq_ = seq;
  idx_ = 0;
  t0_ = millis();
  setTarget(seq[0].l, seq[0].r);
}

void Drive::remote(int l, int r) {
  seq_ = nullptr;
  remoteAt_ = millis();
  remoteOn_ = true;
  setTarget(l, r);
}

void Drive::stop() {
  seq_ = nullptr;
  remoteOn_ = false;
  setTarget(0, 0);
}

void Drive::update() {
  uint32_t now = millis();
  if (seq_) {
    if (now - t0_ >= seq_[idx_].ms) {
      idx_++;
      t0_ = now;
      if (seq_[idx_].ms == 0) {
        seq_ = nullptr;
        setTarget(0, 0);
      } else {
        setTarget(seq_[idx_].l, seq_[idx_].r);
      }
    }
  }
  if (remoteOn_ && now - remoteAt_ > REMOTE_TIMEOUT_MS) {
    remoteOn_ = false;
    setTarget(0, 0);
  }
  int dt = int(now - last_);
  last_ = now;
  curL_ = ramp(curL_, tgtL_, dt * RAMP_PER_MS);
  curR_ = ramp(curR_, tgtR_, dt * RAMP_PER_MS);
  out(CH_ML_A, CH_ML_B, INVERT_LEFT ? -curL_ : curL_, TRIM > 0 ? TRIM : 0);
  out(CH_MR_A, CH_MR_B, INVERT_RIGHT ? -curR_ : curR_, TRIM < 0 ? -TRIM : 0);
}

void Drive::park() {
  for (uint8_t p : PINS) {
    ledcDetachPin(p);
    pinMode(p, OUTPUT);
    digitalWrite(p, LOW);
    gpio_hold_en((gpio_num_t)p);
  }
  gpio_deep_sleep_hold_en();
}

void Drive::setTarget(int l, int r) {
  tgtL_ = constrain(l, -limit_, limit_);
  tgtR_ = constrain(r, -limit_, limit_);
}

#else  // NO_MOTORS: no driver fitted. Moves are skipped; the moods still time out on their own.
void Drive::holdLow() {}
void Drive::begin() {}
void Drive::play(const Step*) {}
void Drive::remote(int, int) {}
void Drive::stop() {}
void Drive::update() {}
void Drive::park() {}
void Drive::setTarget(int, int) {}
#endif
