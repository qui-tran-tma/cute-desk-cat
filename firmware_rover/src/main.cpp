// Kitten Rover
// ESP32-C3 Super Mini + 1.3" SH1106 128x64 I2C OLED + MX1508 + 2x N20 gear motors
// + TTP223 touch pad + passive piezo + 1S LiPo through a TP4056 charger to the 5V pin.
// Wiring: include/pins.h. Tuning: include/config.h.
//
// Pat the head (taps closer than 0.45 s count as one gesture):
//   1 tap        Happy     ^ ^ eyes, meow,          wiggle left-right
//   2 taps       Excited   big sparkly eyes, trill,  bounce forward-back twice
//   3 taps       Zoomies   > < eyes, "whee",         one full spin, then Dizzy (spiral eyes, wobble)
//   4+ taps      Grumpy    angry lids, hiss + growl, shake, back off and return
//   hold 1 s     Love      heart eyes, purr while held, slow sway; let go -> Content
//   hold 10 s    Wi-Fi setup on / off (a bar fills from 4 s)
//   tap while it sleeps    Startled: chirp, hop back
//
// No touch for 30 s -> sleeping face for 15 s -> clock + date on the OLED and deep sleep.
// On USB power it shows the clock but stays awake (no deep sleep), so flashing and the monitor work.
// It wakes every minute to redraw the clock (no flicker: the OLED is not re-initialised),
// syncs internet time once a day over the home Wi-Fi, and a pat wakes the cat.
//
// Wi-Fi setup: hold the head 10 s, join "KittenRover" (password in config.h), and the
// setup page opens (or browse to http://192.168.4.1). It sets the home Wi-Fi, time zone and
// 12/24 h, and has the remote control. Closes with "Done" or another 10 s hold; after 2 min
// unused it closes and the cat goes to sleep.
//
// Every built-in move is a turn on the spot or a short hop that ends where it started, so the
// rover does not wander off the edge of the desk on its own. Remote driving can.

#include <Arduino.h>
#include <DNSServer.h>
#include <U8g2lib.h>
#include <WebServer.h>
#include <WiFi.h>
#include <Wire.h>
#include <driver/gpio.h>
#include <esp_sleep.h>
#include <esp_wifi.h>
#include <sys/time.h>

#include "config.h"
#include "pins.h"
#include "portal_page.h"
#include "timesync.h"

// ---------------------------------------------------------------- hardware
// No I2C pins in the constructor: setup() starts Wire on the right pins first. Giving U8g2 the
// pins too makes it switch them to plain GPIO outputs, which kills the already-running bus.
#ifdef OLED_SSD1306
U8G2_SSD1306_128X64_NONAME_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE);
#else
U8G2_SH1106_128X64_NONAME_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE);
#endif
WebServer server(80);
DNSServer dns;

// LEDC: channels 0-3 motors (timers 0,1 at 20 kHz), channel 4 piezo (timer 2)
static const uint8_t CH_ML_A = 0, CH_ML_B = 1, CH_MR_A = 2, CH_MR_B = 3, CH_BUZZ = 4;
static const uint32_t MOTOR_HZ = 20000;

// ================================================================ sound
struct Glide {
  uint16_t f0, f1, ms;  // f0 == 0 -> rest, ms == 0 -> end
};

static const Glide SND_MEOW[] = {{620, 950, 110}, {950, 520, 260}, {0, 0, 0}};
static const Glide SND_TRILL[] = {{800, 1200, 60}, {0, 0, 30},  {900, 1400, 70}, {0, 0, 90},
                                  {800, 1200, 60}, {0, 0, 30},  {900, 1500, 90}, {0, 0, 0}};
static const Glide SND_WHEE[] = {{500, 1600, 600}, {1600, 1200, 150}, {0, 0, 0}};
static const Glide SND_WOBBLE[] = {{900, 600, 150}, {600, 900, 150}, {900, 500, 200},
                                   {500, 700, 150}, {700, 300, 300}, {0, 0, 0}};
static const Glide SND_HISS[] = {  // a piezo cannot do noise: fast jumps between two high glides
    {3400, 2700, 25}, {2800, 3500, 25}, {3300, 2600, 25}, {2900, 3600, 25}, {3400, 2700, 25},
    {2800, 3500, 25}, {3300, 2600, 25}, {2900, 3600, 25}, {3400, 2700, 25}, {2800, 3500, 25},
    {0, 0, 60},       {230, 150, 350},  {0, 0, 0}};
static const Glide SND_PURR[] = {{190, 170, 45}, {0, 0, 35}, {200, 175, 45}, {0, 0, 35},
                                 {190, 170, 45}, {0, 0, 35}, {205, 180, 45}, {0, 0, 120}, {0, 0, 0}};
static const Glide SND_CHIRP[] = {{1300, 2000, 70}, {0, 0, 40}, {1500, 2200, 70}, {0, 0, 0}};
static const Glide SND_HELLO[] = {{880, 1320, 90}, {0, 0, 30}, {1320, 1760, 90}, {0, 0, 0}};
static const Glide SND_YAWN[] = {{700, 380, 450}, {0, 0, 0}};
static const Glide SND_SETUP_ON[] = {{660, 660, 80}, {0, 0, 20}, {880, 880, 80}, {0, 0, 20}, {1320, 1320, 140}, {0, 0, 0}};
static const Glide SND_SETUP_OFF[] = {{1320, 1320, 80}, {0, 0, 20}, {880, 880, 80}, {0, 0, 20}, {660, 660, 140}, {0, 0, 0}};
static const Glide SND_OK[] = {{1047, 1047, 90}, {0, 0, 20}, {1568, 1568, 160}, {0, 0, 0}};

class Sound {
 public:
  void play(const Glide* seq, bool loop = false) {
    seq_ = seq;
    loop_ = loop;
    idx_ = 0;
    t0_ = millis();
  }
  void stop() {
    seq_ = nullptr;
    ledcWriteTone(CH_BUZZ, 0);
  }
  void update() {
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

 private:
  const Glide* seq_ = nullptr;
  bool loop_ = false;
  uint8_t idx_ = 0;
  uint32_t t0_ = 0;
} sound;

// ================================================================ motors
struct Step {
  int16_t l, r;  // -255..255
  uint16_t ms;   // 0 -> end
};

// Each one ends about where it started.
static const Step MOVE_WIGGLE[] = {{-130, 130, 130}, {130, -130, 260}, {-130, 130, 130}, {0, 0, 0}};
static const Step MOVE_BOUNCE[] = {{150, 150, 110}, {-150, -150, 110}, {0, 0, 90},
                                   {150, 150, 110}, {-150, -150, 110}, {0, 0, 0}};
static const Step MOVE_SPIN[] = {{220, -220, SPIN_MS}, {0, 0, 0}};
static const Step MOVE_WOBBLE[] = {{-100, 100, 150}, {100, -100, 300}, {-100, 100, 150}, {0, 0, 0}};
static const Step MOVE_GRUMPY[] = {{-170, 170, 70}, {170, -170, 140}, {-170, 170, 140}, {170, -170, 140},
                                   {-170, 170, 70}, {0, 0, 150},      {-170, -170, 200}, {0, 0, 500},
                                   {150, 150, 230}, {0, 0, 0}};
static const Step MOVE_SWAY[] = {{-90, 90, 300}, {90, -90, 600}, {-90, 90, 600},
                                 {90, -90, 600}, {-90, 90, 300}, {0, 0, 0}};
static const Step MOVE_HOP_BACK[] = {{-170, -170, 170}, {0, 0, 150}, {150, 150, 190}, {0, 0, 0}};
static const Step MOVE_NOD[] = {{90, 90, 90}, {-90, -90, 90}, {0, 0, 0}};
static const Step MOVE_LOOK_L[] = {{-120, 120, 220}, {0, 0, 900}, {120, -120, 220}, {0, 0, 0}};
static const Step MOVE_LOOK_R[] = {{120, -120, 220}, {0, 0, 900}, {-120, 120, 220}, {0, 0, 0}};

class Drive {
 public:
  void begin() {
    const uint8_t pins[4] = {PIN_ML_A, PIN_ML_B, PIN_MR_A, PIN_MR_B};
    for (uint8_t ch = 0; ch < 4; ch++) {
      gpio_hold_dis((gpio_num_t)pins[ch]);
      ledcSetup(ch, MOTOR_HZ, 8);
      ledcAttachPin(pins[ch], ch);
      ledcWrite(ch, 0);
    }
  }
  void play(const Step* seq) {
    seq_ = seq;
    idx_ = 0;
    t0_ = millis();
    setTarget(seq[0].l, seq[0].r);
  }
  void remote(int l, int r) {
    seq_ = nullptr;
    remoteAt_ = millis();
    remoteOn_ = true;
    setTarget(l, r);
  }
  void stop() {
    seq_ = nullptr;
    remoteOn_ = false;
    setTarget(0, 0);
  }
  bool busy() const { return seq_ != nullptr || remoteOn_ || curL_ || curR_; }
  bool remoteActive() const { return remoteOn_; }
  int turnSign() const { return (curL_ > curR_ + 40) ? 1 : (curR_ > curL_ + 40) ? -1 : 0; }
  void setLimit(int lim) { limit_ = lim; }

  void update() {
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

  // Before deep sleep: all inputs low (MX1508 standby) and held there. Safe to call on a
  // timer wake too, where the pins are still held from the last sleep.
  void park() {
    const uint8_t pins[4] = {PIN_ML_A, PIN_ML_B, PIN_MR_A, PIN_MR_B};
    for (uint8_t ch = 0; ch < 4; ch++) {
      ledcDetachPin(pins[ch]);
      pinMode(pins[ch], OUTPUT);
      digitalWrite(pins[ch], LOW);
      gpio_hold_en((gpio_num_t)pins[ch]);
    }
    gpio_deep_sleep_hold_en();
  }

 private:
  void setTarget(int l, int r) {
    tgtL_ = constrain(l, -limit_, limit_);
    tgtR_ = constrain(r, -limit_, limit_);
  }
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

  const Step* seq_ = nullptr;
  uint8_t idx_ = 0;
  uint32_t t0_ = 0, last_ = 0, remoteAt_ = 0;
  bool remoteOn_ = false;
  int tgtL_ = 0, tgtR_ = 0, curL_ = 0, curR_ = 0, limit_ = 255;
} drive;

// ================================================================ battery
// 1S LiPo resting voltage at 0, 10, ... 100 %
static const float LIPO_V[11] = {3.30f, 3.50f, 3.61f, 3.69f, 3.75f, 3.79f, 3.83f, 3.88f, 3.95f, 4.05f, 4.15f};

struct Battery {
  float v = 0;
  uint32_t next = 0;

  static bool hasLevel() { return PIN_VBAT >= 0; }
  static bool hasStatus() { return PIN_CHRG >= 0 || PIN_STDBY >= 0; }
  static bool shown() { return hasLevel() || hasStatus(); }

  void begin() {
    if (PIN_VBAT >= 0) analogSetPinAttenuation(PIN_VBAT, ADC_11db);
    if (PIN_CHRG >= 0) pinMode(PIN_CHRG, INPUT_PULLUP);
    if (PIN_STDBY >= 0) pinMode(PIN_STDBY, INPUT_PULLUP);
    v = 0;
    next = 0;
    update(0);
  }
  void update(uint32_t now) {
    if (!hasLevel() || now < next) return;
    next = now + 2000;
    float mv = 0;
    for (int i = 0; i < 8; i++) mv += analogReadMilliVolts(PIN_VBAT);
    float sample = 2.0f * mv / 8 / 1000.0f;  // 100k/100k divider
    v = (v < 1.0f) ? sample : v * 0.8f + sample * 0.2f;
  }
  int percent() const {  // -1 = unknown
    if (!hasLevel() || v < 2.5f) return -1;
    if (v <= LIPO_V[0]) return 0;
    for (int i = 1; i < 11; i++)
      if (v < LIPO_V[i]) return (i - 1) * 10 + int(10 * (v - LIPO_V[i - 1]) / (LIPO_V[i] - LIPO_V[i - 1]));
    return 100;
  }
  bool charging() const { return PIN_CHRG >= 0 && digitalRead(PIN_CHRG) == LOW; }
  bool full() const { return PIN_STDBY >= 0 && digitalRead(PIN_STDBY) == LOW && !charging(); }
  bool plugged() const { return charging() || full(); }
  // < 2.5 V: no battery, running on USB
  bool low() const { return hasLevel() && !plugged() && v > 2.5f && v < VBAT_LOW; }
  bool flat() const { return hasLevel() && !plugged() && v > 2.5f && v < VBAT_CUTOFF; }
} battery;

// On USB power (a computer on the Super Mini's USB-C, or the charger when CHRG/STDBY are wired)
// it never deep-sleeps: the serial port stays up for flashing and the monitor.
// A plain USB wall adapter on the Super Mini sends no USB frames, so it is not seen here.
static bool onUsb() { return HWCDC::isPlugged() || battery.plugged(); }

// ================================================================ mood
enum class Mood : uint8_t { Idle, Happy, Excited, Zoomies, Dizzy, Grumpy, Love, Content, Startled, Hello, Sleepy, Clock };

struct MoodDef {
  const Glide* snd;
  bool loopSnd;
  const Step* move;
  uint16_t ms;  // how long it lasts
  Mood next;    // and what comes after
};

// Indexed by Mood. Faces are in drawFace().
static const MoodDef MOODS[] = {
    /* Idle     */ {nullptr, false, nullptr, 0, Mood::Idle},
    /* Happy    */ {SND_MEOW, false, MOVE_WIGGLE, 2500, Mood::Idle},
    /* Excited  */ {SND_TRILL, false, MOVE_BOUNCE, 2200, Mood::Idle},
    /* Zoomies  */ {SND_WHEE, false, MOVE_SPIN, SPIN_MS + 300, Mood::Dizzy},
    /* Dizzy    */ {SND_WOBBLE, false, MOVE_WOBBLE, 1800, Mood::Idle},
    /* Grumpy   */ {SND_HISS, false, MOVE_GRUMPY, 2400, Mood::Idle},
    /* Love     */ {SND_PURR, true, MOVE_SWAY, 2500, Mood::Content},  // at least this long, and while held
    /* Content  */ {nullptr, false, nullptr, 2000, Mood::Idle},
    /* Startled */ {SND_CHIRP, false, MOVE_HOP_BACK, 1200, Mood::Happy},
    /* Hello    */ {SND_HELLO, false, MOVE_NOD, 1500, Mood::Idle},
    /* Sleepy   */ {SND_YAWN, false, nullptr, SLEEPY_MS, Mood::Idle},  // then the clock (or Idle in setup mode)
    /* Clock    */ {nullptr, false, nullptr, 0, Mood::Idle},  // clock while awake on USB power; a pat ends it
};

struct Cat {
  Mood mood = Mood::Idle;
  uint32_t since = 0, lastTouch = 0;
  float lookX = 0, lookY = 0, lookTX = 0, lookTY = 0;
  uint32_t nextLook = 0, blinkAt = 0, nextBlink = 2500, nextFidget = 0;
  uint32_t clockAt = 0, syncTryAt = 0;  // awake clock: last redraw, last sync attempt
  int clockMin = -1;
} cat;

void setMood(Mood m) {
  cat.mood = m;
  cat.since = millis();
  const MoodDef& d = MOODS[(int)m];
  if (d.snd) sound.play(d.snd, d.loopSnd);
  else sound.stop();
  if (d.move) drive.play(d.move);
}

// ================================================================ setup mode (access point + web page)
struct Portal {
  bool on = false, closeReq = false, routes = false;
  uint32_t lastReq = 0;
} portal;

void startPortal();
void stopPortal();

// ================================================================ touch gestures
struct Touch {
  bool down = false, swallow = false, holdFired = false, setupFired = false;
  uint32_t downAt = 0, upAt = 0, lastEdge = 0;
  uint8_t taps = 0;
  uint32_t held(uint32_t now) const { return down ? now - downAt : 0; }
} touch;

void onTaps(uint8_t n) {
  switch (n) {
    case 1: setMood(Mood::Happy); break;
    case 2: setMood(Mood::Excited); break;
    case 3: setMood(Mood::Zoomies); break;
    default: setMood(Mood::Grumpy); break;
  }
}

void pollTouch(uint32_t now) {
  bool raw = digitalRead(PIN_TOUCH) == HIGH;  // TTP223 default: active high
  if (raw != touch.down && now - touch.lastEdge > 30) {
    touch.lastEdge = now;
    touch.down = raw;
    if (raw) {
      touch.downAt = now;
      touch.holdFired = touch.setupFired = touch.swallow = false;
      cat.lookTX = 0;  // look up at the hand
      cat.lookTY = -1;
      cat.nextLook = now + 800;
      if (cat.mood == Mood::Sleepy) {  // woken from a nap: this press is the surprise, not a tap
        setMood(Mood::Startled);
        touch.swallow = true;
        touch.taps = 0;
      } else if (cat.mood == Mood::Clock) {  // awake clock: this press wakes the cat
        oled.begin();                         // back to full contrast
        setMood(Mood::Hello);
        touch.swallow = true;
        touch.taps = 0;
      }
    } else if (!touch.holdFired && !touch.swallow) {
      touch.taps++;
      touch.upAt = now;
    }
  }
  if (touch.down) {
    cat.lastTouch = now;
    uint32_t held = now - touch.downAt;
    if (!touch.holdFired && held > HOLD_MS) {
      touch.holdFired = true;
      touch.taps = 0;
      setMood(Mood::Love);
    }
    if (!touch.setupFired && held > SETUP_HOLD_MS) {
      touch.setupFired = true;
      if (portal.on) {
        Serial.println("[setup] closed: 10 s hold");
        stopPortal();
      } else {
        startPortal();
      }
    }
  } else if (touch.taps && now - touch.upAt > TAP_GAP_MS) {
    cat.lastTouch = now;
    onTaps(touch.taps);
    touch.taps = 0;
  }
}

static bool touched() { return digitalRead(PIN_TOUCH) == HIGH; }

// ================================================================ drawing (128 x 64)
static const int EYE_LX = 38, EYE_RX = 90, EYE_Y = 26;
static const int EYE_W = 30, EYE_H = 30, EYE_R = 9;
static const int MOUTH_Y = 52;

void heart(int cx, int cy, int s) {
  int r = s / 2;
  oled.drawDisc(cx - r, cy - r / 2, r);
  oled.drawDisc(cx + r, cy - r / 2, r);
  oled.drawTriangle(cx - 2 * r - 1, cy - r / 4, cx + 2 * r + 1, cy - r / 4, cx, cy + s + 2);
}

// thick arc made of small discs; a0..a1 in degrees, 0 = +x, 90 = down (screen)
void arc(int cx, int cy, int r, int a0, int a1, int w) {
  for (int a = a0; a <= a1; a += 6) {
    float t = radians(a);
    oled.drawDisc(cx + int(r * cosf(t)), cy + int(r * sinf(t)), w);
  }
}

// cat eye: rounded box with a vertical slit pupil; open 0..1
void eyeOpen(int cx, int cy, float open, float lx, float ly, int pupilW) {
  int h = max(2, int(EYE_H * open));
  int top = cy + EYE_H / 2 - h;  // lid comes down from the top
  oled.setDrawColor(1);
  oled.drawRBox(cx - EYE_W / 2, top, EYE_W, h, min(EYE_R, h / 2));
  if (open > 0.3f) {
    oled.setDrawColor(0);
    int px = cx + int(lx * 7), py = cy + int(ly * 5);
    int ph = min(h - 6, 22);
    oled.drawRBox(px - pupilW / 2, max(top + 2, py - ph / 2), pupilW, ph, pupilW / 2);
    oled.setDrawColor(1);
    oled.drawDisc(px - pupilW / 2 - 1, max(top + 5, py - ph / 2 + 4), 2);  // sparkle
  }
}

void eyeHappy(int cx, int cy) { arc(cx, cy + 10, 13, 200, 340, 2); }  // ^
void eyeClosed(int cx, int cy) { arc(cx, cy - 4, 13, 20, 160, 1); }   // u

void eyeBig(int cx, int cy, float lx, float ly) {  // round, huge pupil, two sparkles
  oled.drawDisc(cx, cy, 14);
  oled.setDrawColor(0);
  oled.drawDisc(cx + int(lx * 3), cy + int(ly * 3), 9);
  oled.setDrawColor(1);
  oled.drawDisc(cx - 3, cy - 4, 3);
  oled.drawDisc(cx + 4, cy + 3, 1);
}

void eyeChevron(int cx, int cy, int dir) {  // dir 1: ">", -1: "<"
  for (int d = -1; d <= 1; d++) {
    oled.drawLine(cx - 8 * dir, cy - 9 + d, cx + 8 * dir, cy + d);
    oled.drawLine(cx + 8 * dir, cy + d, cx - 8 * dir, cy + 9 + d);
  }
}

void eyeSpiral(int cx, int cy, float rot) {
  int px = cx, py = cy;
  for (int i = 1; i < 42; i++) {
    float a = rot + i * 0.45f, r = i * 0.32f;
    int x = cx + int(r * cosf(a)), y = cy + int(r * sinf(a));
    oled.drawLine(px, py, x, y);
    oled.drawLine(px + 1, py, x + 1, y);
    px = x;
    py = y;
  }
}

// open eye with a lid slanting down towards the nose
void eyeAngry(int cx, int cy, int inner) {  // inner: +1 the nose is to the right, -1 to the left
  eyeOpen(cx, cy, 1.0f, 0, 0.3f, 6);
  oled.setDrawColor(0);
  int x0 = cx - EYE_W / 2 - 1, x1 = cx + EYE_W / 2 + 1, top = cy - EYE_H / 2 - 1;
  if (inner > 0) oled.drawTriangle(x0, top, x1 + 1, top, x1 + 1, top + 14);
  else oled.drawTriangle(x0 - 1, top, x1, top, x0 - 1, top + 14);
  oled.setDrawColor(1);
}

void mouthCat(int dy) {  // little "w"
  oled.drawCircle(60, MOUTH_Y + dy, 4, U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT);
  oled.drawCircle(68, MOUTH_Y + dy, 4, U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT);
  oled.drawTriangle(61, MOUTH_Y - 4 + dy, 67, MOUTH_Y - 4 + dy, 64, MOUTH_Y - 1 + dy);  // nose
}

void mouthOpen() {
  oled.drawTriangle(61, MOUTH_Y - 6, 67, MOUTH_Y - 6, 64, MOUTH_Y - 3);
  oled.drawDisc(64, MOUTH_Y + 1, 5, U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT);
}

void mouthWavy() {
  for (int i = 0; i < 4; i++) oled.drawLine(56 + i * 4, MOUTH_Y - (i % 2) * 2, 60 + i * 4, MOUTH_Y - ((i + 1) % 2) * 2);
}

void mouthFrown() {
  oled.drawTriangle(61, MOUTH_Y - 6, 67, MOUTH_Y - 6, 64, MOUTH_Y - 3);
  oled.drawCircle(64, MOUTH_Y + 3, 5, U8G2_DRAW_UPPER_LEFT | U8G2_DRAW_UPPER_RIGHT);
}

// Battery icon, 16 x 7 at x,y, with a bolt left of it when plugged in.
// animate: charging fill runs (face); off for the clock, which is drawn once a minute.
void drawBattery(int x, int y, uint32_t now, bool animate, bool withPercent) {
  if (!battery.shown()) return;
  bool chg = battery.charging(), full = battery.full();
  int pct = battery.percent();
  if (pct < 0 && !chg && !full) return;  // no level and not plugged: nothing to say
  if (animate && battery.low() && (now / 500) % 2) return;  // blink when low
  oled.drawFrame(x, y, 14, 7);
  oled.drawBox(x + 14, y + 2, 2, 3);
  int fill = full ? 100 : pct;
  if (chg && animate) fill = (now / 400 % 5) * 25;
  if (fill > 0) oled.drawBox(x + 2, y + 2, max(1, fill * 10 / 100), 3);
  int tx = x - 2;
  if (chg || full) {  // bolt
    oled.drawLine(x - 3, y, x - 6, y + 3);
    oled.drawLine(x - 6, y + 3, x - 3, y + 3);
    oled.drawLine(x - 3, y + 3, x - 6, y + 6);
    tx = x - 9;
  }
  if (withPercent && pct >= 0) {
    char b[6];
    snprintf(b, sizeof(b), "%d%%", pct);
    oled.setFont(u8g2_font_5x7_tr);
    oled.drawStr(tx - oled.getStrWidth(b), y + 7, b);
  }
}

// Progress bar while the head is held, towards Wi-Fi setup on/off.
void drawHoldHint(uint32_t now) {
  uint32_t held = touch.held(now);
  if (held < HOLD_HINT_MS || touch.setupFired) return;
  int w = int((held - HOLD_HINT_MS) * 100 / (SETUP_HOLD_MS - HOLD_HINT_MS));
  oled.setDrawColor(0);
  oled.drawBox(0, 57, 128, 7);
  oled.setDrawColor(1);
  oled.setFont(u8g2_font_4x6_tr);
  oled.drawStr(0, 63, portal.on ? "WiFi off" : "WiFi");
  oled.drawFrame(26, 58, 102, 6);
  oled.drawBox(27, 59, min(100, w), 4);
}

void drawFace(uint32_t now) {
  uint32_t in = now - cat.since;
  // idle gaze, and look towards where we are turning
  int ts_ = drive.turnSign();
  if (ts_) {
    cat.lookTX = ts_;
    cat.lookTY = 0;
  } else if (now > cat.nextLook) {
    cat.lookTX = random(-10, 11) / 10.0f;
    cat.lookTY = random(-6, 7) / 10.0f;
    cat.nextLook = now + random(1200, 4000);
  }
  cat.lookX += (cat.lookTX - cat.lookX) * 0.2f;
  cat.lookY += (cat.lookTY - cat.lookY) * 0.2f;

  // blink
  float open = 1.0f;
  if (now > cat.nextBlink) {
    cat.blinkAt = now;
    cat.nextBlink = now + random(2500, 6000);
  }
  uint32_t b = now - cat.blinkAt;
  if (b < 160) open = fabsf(1.0f - b / 80.0f);

  oled.clearBuffer();
  switch (cat.mood) {
    case Mood::Idle:
      eyeOpen(EYE_LX, EYE_Y, open, cat.lookX, cat.lookY, 8);
      eyeOpen(EYE_RX, EYE_Y, open, cat.lookX, cat.lookY, 8);
      mouthCat(0);
      break;
    case Mood::Happy: {
      int bob = int(2 * sinf(now / 90.0f));
      eyeHappy(EYE_LX, EYE_Y + bob);
      eyeHappy(EYE_RX, EYE_Y + bob);
      mouthOpen();
      break;
    }
    case Mood::Excited: {
      int bob = int(3 * sinf(now / 60.0f));
      eyeBig(EYE_LX, EYE_Y + bob, cat.lookX, cat.lookY);
      eyeBig(EYE_RX, EYE_Y + bob, cat.lookX, cat.lookY);
      mouthOpen();
      break;
    }
    case Mood::Zoomies:
      eyeChevron(EYE_LX, EYE_Y, 1);
      eyeChevron(EYE_RX, EYE_Y, -1);
      mouthOpen();
      break;
    case Mood::Dizzy:
      eyeSpiral(EYE_LX, EYE_Y, now / 80.0f);
      eyeSpiral(EYE_RX, EYE_Y, now / 80.0f);
      mouthWavy();
      break;
    case Mood::Grumpy: {
      int dx = in < 900 ? ((now / 40) % 2 ? 2 : -2) : 0;  // shaking
      eyeAngry(EYE_LX + dx, EYE_Y, 1);
      eyeAngry(EYE_RX + dx, EYE_Y, -1);
      mouthFrown();
      break;
    }
    case Mood::Love: {
      int s = 9 + int(2 * sinf(now / 120.0f));
      heart(EYE_LX, EYE_Y, s);
      heart(EYE_RX, EYE_Y, s);
      mouthCat(0);
      break;
    }
    case Mood::Content:
      eyeHappy(EYE_LX, EYE_Y);
      eyeHappy(EYE_RX, EYE_Y);
      mouthCat(0);
      heart(64, 12 - int(in / 250), 4);  // a little heart floats up
      break;
    case Mood::Startled:
      oled.drawDisc(EYE_LX, EYE_Y, 14);
      oled.drawDisc(EYE_RX, EYE_Y, 14);
      oled.setDrawColor(0);
      oled.drawDisc(EYE_LX, EYE_Y, 3);
      oled.drawDisc(EYE_RX, EYE_Y, 3);
      oled.setDrawColor(1);
      oled.drawCircle(64, MOUTH_Y + 2, 4);
      oled.drawBox(4, 6, 3, 12);  // "!"
      oled.drawBox(4, 21, 3, 3);
      break;
    case Mood::Hello: {
      float o = min(1.0f, in / 700.0f);  // eyes open slowly
      eyeOpen(EYE_LX, EYE_Y, min(open, o), 0, 0, 8);
      eyeOpen(EYE_RX, EYE_Y, min(open, o), 0, 0, 8);
      mouthCat(0);
      break;
    }
    case Mood::Clock:
      return;  // drawn by updateMood()
    case Mood::Sleepy: {
      eyeClosed(EYE_LX, EYE_Y + 6);
      eyeClosed(EYE_RX, EYE_Y + 6);
      mouthCat(int(sinf(now / 700.0f) + 0.5f));  // breathing
      oled.setFont(u8g2_font_6x10_tr);
      int ph = (now / 600) % 3;
      for (int i = 0; i <= ph; i++) oled.drawStr(100 + i * 7, 30 - i * 7, "z");
      break;
    }
  }
  drawBattery(110, 0, now, true, false);
  drawHoldHint(now);
  oled.sendBuffer();
}

void drawSetup(uint32_t now) {
  oled.clearBuffer();
  oled.setFont(u8g2_font_6x10_tr);
  oled.drawStr(0, 8, "Wi-Fi setup");
  oled.drawStr(0, 20, "Join: " AP_SSID);
  oled.drawStr(0, 31, "Pass: " AP_PASS);
  oled.drawStr(0, 42, "Open 192.168.4.1");
  const char* st;
  char buf[24];
  switch (ts::state()) {
    case ts::State::Connecting: st = "Home: connecting..."; break;
    case ts::State::Syncing: st = "Home: getting time"; break;
    case ts::State::Failed: st = "Home: failed"; break;
    default:
      if (ts::everSynced()) {
        time_t t = time(nullptr);
        struct tm tm;
        localtime_r(&t, &tm);
        strftime(buf, sizeof(buf), "Time synced %H:%M", &tm);
        st = buf;
      } else {
        st = ts::haveCreds() ? "Home: not synced" : "Home Wi-Fi: not set";
      }
  }
  oled.drawStr(0, 55, st);
  drawBattery(110, 0, now, true, false);
  drawHoldHint(now);
  oled.sendBuffer();
}

// Clock + date, drawn once per minute wake. Slightly dim and nudged by a pixel or two each
// minute so the OLED does not burn in.
void drawClock(bool syncing) {
  oled.setPowerSave(0);
  oled.setContrast(CLOCK_CONTRAST);
  oled.clearBuffer();
  char hm[8], ap[3] = "", date[24];
  int dx = 0, dy = 0;
  if (ts::timeValid()) {
    time_t t = time(nullptr);
    struct tm tm;
    localtime_r(&t, &tm);
    dx = tm.tm_min % 5 - 2;
    dy = (tm.tm_min / 5) % 3 - 1;
    int h = tm.tm_hour;
    if (ts::h24()) {
      snprintf(hm, sizeof(hm), "%02d:%02d", h, tm.tm_min);
    } else {
      strcpy(ap, h < 12 ? "AM" : "PM");
      h %= 12;
      snprintf(hm, sizeof(hm), "%d:%02d", h ? h : 12, tm.tm_min);
    }
    strftime(date, sizeof(date), "%a %d %b %Y", &tm);
  } else {
    strcpy(hm, "--:--");
    strcpy(date, "Hold head 10s: Wi-Fi");
  }
  oled.setFont(u8g2_font_logisoso32_tn);
  int w = oled.getStrWidth(hm), apw = ap[0] ? 14 : 0;
  int x = (128 - w - apw) / 2 + dx;
  oled.drawStr(x, 45 + dy, hm);
  oled.setFont(u8g2_font_6x10_tr);
  if (ap[0]) oled.drawStr(x + w + 2, 45 + dy, ap);
  oled.drawStr((128 - oled.getStrWidth(date)) / 2 + dx, 60 + dy, date);
  if (syncing) oled.drawStr(0, 8, "sync...");
  drawBattery(110, 0, 0, false, true);
  oled.sendBuffer();
}

// ================================================================ deep sleep
// us == 0: only a pat wakes it.
[[noreturn]] void sleepFor(uint64_t us) {
  // wait for the hand to leave the pad, or we wake straight back up
  uint32_t t0 = millis();
  while (touched() && millis() - t0 < 5000) delay(10);
  esp_deep_sleep_enable_gpio_wakeup(1ULL << PIN_TOUCH, ESP_GPIO_WAKEUP_GPIO_HIGH);
  if (us) esp_sleep_enable_timer_wakeup(us);
  Serial.flush();
  esp_deep_sleep_start();
  for (;;) {
  }
}

// Sleep until just after the next minute starts.
[[noreturn]] void clockSleep() {
  uint64_t us = 0;
  if (ts::timeValid()) {
    struct timeval tv;
    gettimeofday(&tv, nullptr);
    us = (60 - tv.tv_sec % 60) * 1000000ULL - tv.tv_usec + 300000;
  } else if (ts::haveCreds()) {
    us = 15ULL * 60 * 1000000;  // no time yet: try the internet again in 15 min
  }
  sleepFor(us);
}

// Battery empty: screen off, sleep. Checks again every 10 min (charging may have started).
[[noreturn]] void flatSleep(bool show) {
  drive.park();
  WiFi.mode(WIFI_OFF);
  if (show) {
    oled.setPowerSave(0);
    oled.clearBuffer();
    oled.drawFrame(34, 14, 54, 26);
    oled.drawBox(88, 22, 5, 10);
    oled.setFont(u8g2_font_6x10_tr);
    oled.drawStr(37, 56, "charge me");
    oled.sendBuffer();
    delay(2500);
  }
  oled.setPowerSave(1);
  sleepFor(10ULL * 60 * 1000000);
}

// From the sleeping face: show the clock and sleep.
[[noreturn]] void enterClock() {
  sound.stop();
  drive.park();
  WiFi.mode(WIFI_OFF);
  drawClock(false);
  clockSleep();
}

static bool wakeToClock = false;  // timer wake found USB power: stay up showing the clock

// Clock while awake (on USB): same screen, redrawn when the minute changes.
void enterAwakeClock() {
  sound.stop();
  drive.stop();
  setMood(Mood::Clock);
  cat.clockMin = -1;
  cat.clockAt = 0;
}

// Timer wake: redraw the clock, sync if due, sleep again. Returns only if patted meanwhile.
void clockWake() {
  drive.park();  // keep the motor driver inputs held low
  oled.setI2CAddress(0x3C * 2);  // normally set by begin(), which we skip: it would blank the screen
  delay(20);                     // USB plug detection needs a few ms of frames
  if (battery.flat() && !onUsb()) flatSleep(false);
  drawClock(false);
  if (ts::syncDue()) {
    drawClock(true);
    ts::syncBlocking(touched);
    drawClock(false);
  }
  if (touched()) return;
  if (onUsb()) {
    wakeToClock = true;
    return;
  }
  clockSleep();
}

// ================================================================ setup mode
static void logReq() {
  wifi_sta_list_t l;
  int rssi = (esp_wifi_ap_get_sta_list(&l) == ESP_OK && l.num) ? l.sta[0].rssi : 0;
  Serial.printf("[web] %s %s from %s, signal %d dBm\n", server.method() == HTTP_POST ? "POST" : "GET",
                server.uri().c_str(), server.client().remoteIP().toString().c_str(), rssi);
}

static void webHit() {
  logReq();
  portal.lastReq = millis();
  cat.lastTouch = millis();
}

static String jsonEsc(const String& s) {
  String o;
  for (char c : s) {
    if (c == '"' || c == '\\') o += '\\';
    if ((uint8_t)c >= 0x20) o += c;
  }
  return o;
}

static String fmtTime(time_t t, bool withDate) {
  if (t < 1700000000) return "not set";
  struct tm tm;
  localtime_r(&t, &tm);
  char b[32];
  const char* f = ts::h24() ? (withDate ? "%H:%M, %a %d %b" : "%H:%M") : (withDate ? "%I:%M %p, %a %d %b" : "%I:%M %p");
  strftime(b, sizeof(b), f, &tm);
  return b;
}

static void setupRoutes() {
  server.on("/", [] {
    webHit();
    server.send_P(200, "text/html", PAGE);
  });
  server.on("/config", [] {
    webHit();
    server.send(200, "application/json",
                "{\"ssid\":\"" + jsonEsc(ts::ssid()) + "\",\"tz\":\"" + jsonEsc(ts::tz()) +
                    "\",\"h24\":" + (ts::h24() ? "true" : "false") + "}");
  });
  server.on("/scan", [] {
    webHit();
    int n = WiFi.scanComplete();
    if (n == WIFI_SCAN_RUNNING) {
      server.send(200, "application/json", "{\"busy\":true}");
    } else if (n < 0) {  // scan failed: no list (a new scan here would drop the phone)
      server.send(200, "application/json", "{\"nets\":[]}");
    } else {
      String j = "{\"nets\":[";
      int k = 0;
      for (int i = 0; i < n; i++) {
        String s = WiFi.SSID(i);
        if (!s.length() || j.indexOf("\"" + jsonEsc(s) + "\"") >= 0) continue;  // hidden / duplicate
        j += (k++ ? ",\"" : "\"") + jsonEsc(s) + "\"";
      }
      j += "]}";
      server.send(200, "application/json", j);
    }
  });
  server.on("/settime", [] {
    webHit();
    ts::setFromPhone((time_t)strtoll(server.arg("t").c_str(), nullptr, 10));
    server.send(204);
  });
  server.on("/save", HTTP_POST, [] {
    webHit();
    ts::setFromPhone((time_t)strtoll(server.arg("t").c_str(), nullptr, 10));
    ts::save(server.arg("ssid"), server.arg("pass"), server.arg("tz"), server.arg("h24") == "1");
    Serial.printf("[setup] saved: home Wi-Fi \"%s\" (password %u chars), tz %s, %s\n", ts::ssid().c_str(),
                  server.arg("pass").length(), ts::tz().c_str(), ts::h24() ? "24 h" : "12 h");
    server.send(200, "application/json", "{\"ok\":true}");
    if (ts::haveCreds()) ts::startSync();
  });
  server.on("/status", [] {  // polled by the page: not "use", so no webHit()
    logReq();
    String sync;
    switch (ts::state()) {
      case ts::State::Connecting: sync = "connecting to " + ts::ssid() + "..."; break;
      case ts::State::Syncing: sync = "getting the time..."; break;
      default:
        if (!ts::haveCreds()) sync = "no home Wi-Fi saved";
        else if (ts::state() == ts::State::Failed && !ts::everSynced()) sync = "failed: check the name and password";
        else if (ts::everSynced()) sync = "ok, last sync " + fmtTime(ts::lastSync(), true);
        else sync = "not synced yet";
    }
    char b[64];
    snprintf(b, sizeof(b), "\"v\":%.2f,\"pct\":%d,\"chg\":%s,\"full\":%s", battery.v, battery.percent(),
             battery.charging() ? "true" : "false", battery.full() ? "true" : "false");
    server.send(200, "application/json",
                "{" + String(b) + ",\"time\":\"" + fmtTime(time(nullptr), true) + "\",\"sync\":\"" + jsonEsc(sync) + "\"}");
  });
  server.on("/drive", [] {
    webHit();
    int l = server.arg("l").toInt(), r = server.arg("r").toInt();
    if (cat.mood == Mood::Sleepy) setMood(Mood::Idle);
    if (l == 0 && r == 0) drive.stop();
    else drive.remote(l, r);
    server.send(204);
  });
  server.on("/mood", [] {
    webHit();
    String m = server.arg("m");
    if (m == "happy") setMood(Mood::Happy);
    else if (m == "excited") setMood(Mood::Excited);
    else if (m == "zoomies") setMood(Mood::Zoomies);
    else if (m == "grumpy") setMood(Mood::Grumpy);
    else if (m == "love") setMood(Mood::Love);
    else if (m == "sleep") setMood(Mood::Sleepy);
    else setMood(Mood::Idle);
    server.send(204);
  });
  server.on("/done", [] {
    logReq();
    server.send(204);
    portal.closeReq = true;  // close from loop(), not inside the handler
  });
  // Captive portal: any other URL (phone connectivity checks included) goes to the page.
  server.onNotFound([] {
    // Phone captive-portal checks land here (iPhone /hotspot-detect.html, Android /generate_204).
    // Answer with the page itself, not a redirect: the iPhone "Log In" sheet then shows it straight
    // away, where a redirect often makes it give up and leave the network.
    webHit();
    server.sendHeader("Cache-Control", "no-store");
    server.send_P(200, "text/html", PAGE);
  });
}

void startPortal() {
  // Scan home networks first, before any phone joins: a scan hops channels and drops AP clients.
  WiFi.mode(WIFI_AP_STA);
  WiFi.setTxPower(WIFI_POWER_8_5dBm);
  WiFi.scanDelete();
  WiFi.scanNetworks(true);
  WiFi.softAP(AP_SSID, AP_PASS);
  WiFi.setSleep(false);  // modem power save stalls / drops requests from phones on the AP
  // ESP32-C3 Super Mini: the antenna is badly matched; at full power phones see the AP but fail to join.
  WiFi.setTxPower(WIFI_POWER_8_5dBm);
  dns.start(53, "*", WiFi.softAPIP());
  if (!portal.routes) {
    setupRoutes();
    portal.routes = true;
  }
  server.begin();
  portal.on = true;
  portal.closeReq = false;
  portal.lastReq = millis();
  setMood(Mood::Idle);
  sound.play(SND_SETUP_ON);
  Serial.println("[setup] access point on");
}

void stopPortal() {
  server.stop();
  dns.stop();
  drive.stop();
  WiFi.scanDelete();
  WiFi.softAPdisconnect(true);  // a running sync keeps the station side
  portal.on = false;
  cat.lastTouch = millis();
  setMood(Mood::Idle);
  sound.play(SND_SETUP_OFF);
  Serial.println("[setup] access point off");
}

// Wi-Fi events on the serial monitor: phones joining / leaving the setup AP, and the home connection.
static void logWifiEvents() {
  WiFi.onEvent([](arduino_event_id_t e, arduino_event_info_t info) {
    const uint8_t* m;
    switch (e) {
      case ARDUINO_EVENT_WIFI_AP_START: Serial.println("[wifi] AP started"); break;
      case ARDUINO_EVENT_WIFI_AP_STOP: Serial.println("[wifi] AP stopped"); break;
      case ARDUINO_EVENT_WIFI_AP_STACONNECTED:
        m = info.wifi_ap_staconnected.mac;
        Serial.printf("[wifi] client joined  %02x:%02x:%02x:%02x:%02x:%02x (aid %d)\n", m[0], m[1], m[2], m[3], m[4],
                      m[5], info.wifi_ap_staconnected.aid);
        break;
      case ARDUINO_EVENT_WIFI_AP_STADISCONNECTED:
        m = info.wifi_ap_stadisconnected.mac;
        Serial.printf("[wifi] client left    %02x:%02x:%02x:%02x:%02x:%02x (aid %d)\n", m[0], m[1], m[2], m[3], m[4],
                      m[5], info.wifi_ap_stadisconnected.aid);
        break;
      case ARDUINO_EVENT_WIFI_AP_STAIPASSIGNED:
        Serial.printf("[wifi] client got IP  " IPSTR "\n", IP2STR(&info.wifi_ap_staipassigned.ip));
        break;
      case ARDUINO_EVENT_WIFI_SCAN_DONE:
        Serial.printf("[wifi] scan done: %d networks\n", WiFi.scanComplete());
        break;
      case ARDUINO_EVENT_WIFI_STA_CONNECTED:
        Serial.printf("[wifi] home: joined, channel %d\n", info.wifi_sta_connected.channel);
        break;
      case ARDUINO_EVENT_WIFI_STA_GOT_IP:
        Serial.printf("[wifi] home: got IP " IPSTR "\n", IP2STR(&info.got_ip.ip_info.ip));
        break;
      case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
        Serial.printf("[wifi] home: disconnected, reason %d\n", info.wifi_sta_disconnected.reason);
        break;
      default: break;
    }
  });
}

// ================================================================ mood timing
void updateMood(uint32_t now) {
  uint32_t in = now - cat.since;
  uint32_t idle = now - cat.lastTouch;
  const MoodDef& d = MOODS[(int)cat.mood];
  switch (cat.mood) {
    case Mood::Idle:
      if (!portal.on && !drive.remoteActive() && idle > SLEEPY_AFTER_MS) {
        setMood(Mood::Sleepy);
      } else if (now > cat.nextFidget && !drive.busy()) {
        cat.nextFidget = now + random(FIDGET_MIN_MS, FIDGET_MAX_MS);
        int r = random(3);
        if (r == 0) {
          drive.play(MOVE_LOOK_L);
          cat.lookTX = -1;
        } else if (r == 1) {
          drive.play(MOVE_LOOK_R);
          cat.lookTX = 1;
        } else {
          drive.play(MOVE_NOD);
        }
        cat.nextLook = now + 1400;
      }
      break;
    case Mood::Sleepy:
      if (in > SLEEPY_MS) {
        if (portal.on) setMood(Mood::Idle);
        else if (!ts::busy() && !touch.down) onUsb() ? enterAwakeClock() : enterClock();
      }
      break;
    case Mood::Clock: {
      if (!onUsb() && !ts::busy()) enterClock();  // unplugged: back to the minute-wake deep sleep
      time_t t = time(nullptr);
      int min = int(t / 60);
      if (min != cat.clockMin || now - cat.clockAt > 60000) {
        cat.clockMin = min;
        cat.clockAt = now;
        drawClock(ts::busy());
      }
      // daily sync; with no time yet, retry every 15 min
      if (ts::syncDue() && (!cat.syncTryAt || ts::timeValid() || now - cat.syncTryAt > 15UL * 60 * 1000)) {
        cat.syncTryAt = now;
        ts::startSync();
      }
      break;
    }
    case Mood::Love:
      if (!touch.down && in > d.ms) setMood(d.next);
      break;
    default:
      if (in > d.ms) setMood(d.next);
      break;
  }
}

// ================================================================ setup / loop
void setup() {
  // MX1508 inputs float from reset until set, and the driver reads that as "run": hold them low first.
  for (int p : {PIN_ML_A, PIN_ML_B, PIN_MR_A, PIN_MR_B}) {
    pinMode(p, OUTPUT);
    digitalWrite(p, LOW);
  }
  Serial.begin(115200);
  pinMode(PIN_TOUCH, INPUT);
  battery.begin();
  ts::begin();
  Wire.begin(PIN_OLED_SDA, PIN_OLED_SCL);
  oled.setBusClock(400000);

  esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();
  if (cause == ESP_SLEEP_WAKEUP_TIMER) clockWake();  // returns only if patted during the minute wake

  drive.begin();
  ledcSetup(CH_BUZZ, 2000, 10);
  ledcAttachPin(PIN_BUZZER, CH_BUZZ);
  ledcWriteTone(CH_BUZZ, 0);
  oled.begin();  // full contrast again, clears the clock
  if (battery.flat() && !onUsb()) flatSleep(true);

  logWifiEvents();
  randomSeed(esp_random());
  uint32_t now = millis();
  cat.lastTouch = now;
  cat.nextFidget = now + FIDGET_MIN_MS;
  setMood(Mood::Hello);
  if (wakeToClock) enterAwakeClock();
  else if (touched()) {  // the pat that woke it is the hello, not a tap (holding on still counts)
    touch.down = touch.swallow = true;
    touch.downAt = touch.lastEdge = now;
  }
  if (ts::syncDue()) ts::startSync();  // power-on (time lost) or due: in the background
  Serial.printf("Kitten Rover up (build " __DATE__ " " __TIME__ "), wake cause %d, time %s\n", (int)cause, ts::timeValid() ? "set" : "not set");
}

void loop() {
  uint32_t now = millis();
  if (portal.on) {
    dns.processNextRequest();
    server.handleClient();
    if (portal.closeReq) {
      Serial.println("[setup] closed: Done pressed");
      stopPortal();
    } else if (WiFi.softAPgetStationNum() > 0) {
      portal.lastReq = now;  // a phone is joined: the 2 min only count once it has left
    } else if (now - portal.lastReq > PORTAL_IDLE_MS && !ts::busy() && !touch.down) {
      Serial.println("[setup] closed: 2 min with no phone joined");
      stopPortal();
      setMood(Mood::Sleepy);  // unused: straight to the nap, then the clock
    }
  }
  static ts::State lastState = ts::State::Idle;
  ts::update();
  if (ts::state() != lastState) {
    lastState = ts::state();
    if (portal.on && lastState == ts::State::Ok) sound.play(SND_OK);
  }
  pollTouch(now);
  battery.update(now);
  if (battery.flat() && !onUsb()) flatSleep(true);
  drive.setLimit(battery.low() ? 160 : 255);
  updateMood(now);
  drive.update();
  sound.update();

  static uint32_t nextFrame = 0;
  if (now >= nextFrame) {
    bool setupScreen = portal.on && cat.mood == Mood::Idle && !drive.remoteActive() && !touch.down;
    nextFrame = now + (setupScreen ? 500 : 33);  // setup text: 2 fps leaves the loop free for the web server
    if (setupScreen) drawSetup(now);
    else drawFace(now);
  }
  delay(1);
}
