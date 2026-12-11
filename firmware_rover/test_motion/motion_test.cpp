// Kitten Rover bench test: touch pad, piezo and both wheels. No OLED needed.
//
// Tap the head pad, then wait. Taps are counted for 2 s from the first one, then:
//   1 tap  -> 1 buzz,   forward  1/4 wheel turn
//   2 taps -> 2 buzzes, backward 1/4 wheel turn
//   3 taps -> 3 buzzes, turn left  on the spot, each wheel 1/2 turn (about 100 deg)
//   4 taps -> 4 buzzes, turn right on the spot, each wheel 1/2 turn
//   5+     -> one long low buzz, nothing moves
// Every tap that registers gives a short high tick. Serial at 115200 logs each step.
//
// Build/flash:  pio run -e motiontest -t upload && pio device monitor
//
// N20s have no encoder, so moves are timed. Tune WHEEL_RPM until 1 tap rolls the wheel a quarter turn.

#include <Arduino.h>

#include "pins.h"

// ---------------------------------------------------------------- tuning
static const bool MOTORS_ON = true;       // false: buzz and log only, wheels stay still
static const float WHEEL_RPM = 120.0f;    // wheel speed at full duty on the LiPo (a 200 rpm @ 6 V N20 gives ~120 at 3.7 V)
static const float MOVE_REVS = 0.25f;     // forward / backward: wheel turns
static const float TURN_REVS = 0.50f;     // left / right: wheel turns, each wheel (opposite ways)
static const uint8_t SPEED = 255;         // full duty: the most repeatable speed for timed moves
static const bool INVERT_LEFT = false;    // keep in step with src/main.cpp
static const bool INVERT_RIGHT = true;   // the motors face each other, so one is reversed
static const uint32_t WINDOW_MS = 2000;   // tap counting window, from the first tap
static const uint32_t DEBOUNCE_MS = 40;

// ---------------------------------------------------------------- hardware
static const uint8_t CH_ML_A = 0, CH_ML_B = 1, CH_MR_A = 2, CH_MR_B = 3, CH_BUZZ = 4;
static const uint32_t MOTOR_HZ = 20000;
static const uint32_t BUZZ_HZ = 2700;     // near the resonance of most small piezos

static uint32_t revMs(float revs) { return uint32_t(revs * 60000.0f / WHEEL_RPM + 0.5f); }

static void motor(uint8_t chA, uint8_t chB, int speed) {
  ledcWrite(chA, speed > 0 ? speed : 0);
  ledcWrite(chB, speed < 0 ? -speed : 0);
}

static void wheels(int l, int r) {
  motor(CH_ML_A, CH_ML_B, INVERT_LEFT ? -l : l);
  motor(CH_MR_A, CH_MR_B, INVERT_RIGHT ? -r : r);
}

// Run both wheels for ms, then brake briefly (both MX1508 inputs high) so the move ends crisply.
static void roll(const char* name, int l, int r, uint32_t ms) {
  Serial.printf("  %s: wheels L=%d R=%d for %lu ms%s\n", name, l, r, (unsigned long)ms, MOTORS_ON ? "" : " (motors off)");
  if (!MOTORS_ON) return;
  wheels(l, r);
  delay(ms);
  ledcWrite(CH_ML_A, 255); ledcWrite(CH_ML_B, 255);
  ledcWrite(CH_MR_A, 255); ledcWrite(CH_MR_B, 255);
  delay(80);
  wheels(0, 0);
}

static void beep(uint32_t hz, uint32_t ms) {
  ledcWriteTone(CH_BUZZ, hz);
  delay(ms);
  ledcWriteTone(CH_BUZZ, 0);
}

static void buzz(int n) {
  for (int i = 0; i < n; i++) {
    beep(BUZZ_HZ, 150);
    delay(150);
  }
}

static void act(int taps) {
  Serial.printf("==> %d tap%s\n", taps, taps == 1 ? "" : "s");
  if (taps > 4) {
    Serial.println("  too many taps");
    beep(400, 600);
    return;
  }
  buzz(taps);
  delay(200);  // a beat between the sound and the move
  switch (taps) {
    case 1: roll("forward", SPEED, SPEED, revMs(MOVE_REVS)); break;
    case 2: roll("backward", -SPEED, -SPEED, revMs(MOVE_REVS)); break;
    case 3: roll("turn left", -SPEED, SPEED, revMs(TURN_REVS)); break;
    case 4: roll("turn right", SPEED, -SPEED, revMs(TURN_REVS)); break;
  }
}

void setup() {
  // MX1508 inputs float from reset until set, and the driver reads that as "run": hold them low first.
  for (int p : {PIN_ML_A, PIN_ML_B, PIN_MR_A, PIN_MR_B}) {
    pinMode(p, OUTPUT);
    digitalWrite(p, LOW);
  }
  Serial.begin(115200);
  pinMode(PIN_TOUCH, INPUT_PULLDOWN);  // TTP223 output is active high
  const uint8_t pins[4] = {PIN_ML_A, PIN_ML_B, PIN_MR_A, PIN_MR_B};
  for (uint8_t ch = 0; ch < 4; ch++) {
    ledcSetup(ch, MOTOR_HZ, 8);
    ledcAttachPin(pins[ch], ch);
    ledcWrite(ch, 0);
  }
  ledcSetup(CH_BUZZ, 2000, 10);
  ledcAttachPin(PIN_BUZZER, CH_BUZZ);
  ledcWriteTone(CH_BUZZ, 0);
  delay(500);
  Serial.printf("Motion test: touch GPIO%d, piezo GPIO%d, motors %s. 1/4 turn %lu ms, 1/2 turn %lu ms\n", PIN_TOUCH,
                PIN_BUZZER, MOTORS_ON ? "ON" : "OFF", (unsigned long)revMs(MOVE_REVS), (unsigned long)revMs(TURN_REVS));
  beep(1800, 80);  // ready
}

void loop() {
  static bool last = false;
  static uint32_t changedAt = 0, firstTap = 0;
  static int taps = 0;
  const uint32_t now = millis();

  const bool down = digitalRead(PIN_TOUCH) == HIGH;
  if (down != last && now - changedAt >= DEBOUNCE_MS) {
    last = down;
    changedAt = now;
    Serial.printf("%7lu ms  touch %s\n", (unsigned long)now, down ? "DOWN" : "up");
    if (down) {
      if (taps == 0) firstTap = now;
      taps++;
      beep(3500, 30);  // tick: the tap registered
    }
  }

  if (taps && now - firstTap >= WINDOW_MS && !last) {
    act(taps);
    taps = 0;
    last = digitalRead(PIN_TOUCH) == HIGH;  // a hand still on the pad must not count as a new tap
    changedAt = millis();
  }
  delay(2);
}
