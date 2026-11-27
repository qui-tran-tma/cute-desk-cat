// Kitten Rover
// Seeed XIAO ESP32-C3 + 1.3" SH1106 128x64 SPI OLED + MX1508 + 2x N20 gear motors
// + TTP223 touch pad + passive piezo + 1S LiPo on the XIAO's BAT pads.
//
// Behaviour
//   pat the head (short tap)   -> happy face, meow, little wiggle
//   5 taps within 4 s, or hold -> love eyes, purr, happy spin (then a bit dizzy)
//   no touch for 45 s          -> drowsy;   90 s -> asleep (Zzz)
//   tap while asleep           -> startled chirp + a hop back
//   now and then when idle     -> looks around and turns a little to "look" too
//   asleep for 5 min / battery flat -> deep sleep; a pat wakes it
//
// Remote: join the Wi-Fi "KittenRover" (password "testpass") and open http://192.168.4.1
//
// Every move is a turn on the spot or a short hop that ends where it started, so the
// rover does not wander off the edge of the desk on its own. Remote driving can.

#include <Arduino.h>
#include <SPI.h>
#include <U8g2lib.h>
#include <WebServer.h>
#include <WiFi.h>
#include <driver/gpio.h>
#include <esp_sleep.h>

// ---------------------------------------------------------------- tuning
static const uint32_t DROWSY_AFTER_MS = 45000;
static const uint32_t ASLEEP_AFTER_MS = 90000;
static const uint32_t DEEP_SLEEP_AFTER_MS = 5UL * 60 * 1000;  // in Asleep
static const uint32_t HAPPY_MS = 2500, LOVE_MS = 4000, STARTLED_MS = 1200, DIZZY_MS = 1800;
static const uint32_t HOLD_FOR_LOVE_MS = 1500;
static const uint8_t TAPS_FOR_LOVE = 5;
static const uint32_t TAP_WINDOW_MS = 4000;
static const uint32_t FIDGET_MIN_MS = 15000, FIDGET_MAX_MS = 40000;

// motors
static const bool INVERT_LEFT = false;   // flip if a wheel turns the wrong way
static const bool INVERT_RIGHT = true;   // the motors face each other, so one is reversed
static const int TRIM = 0;               // + slows the left side, - the right (drives straight)
static const int MIN_PWM = 70;           // N20s stall below this; 1..255 is mapped above it
static const int RAMP_PER_MS = 2;        // speed change per millisecond
static const uint32_t SPIN_MS = 900;     // about one turn at speed 200: tune on your desk
static const uint32_t REMOTE_TIMEOUT_MS = 400;

// battery (100k/100k divider)
static const float VBAT_LOW = 3.50f;     // icon blinks, moves are gentler
static const float VBAT_CUTOFF = 3.30f;  // deep sleep
static const float VBAT_FULL = 4.15f;

static const char* AP_SSID = "KittenRover";
static const char* AP_PASS = "testpass";

// ---------------------------------------------------------------- hardware
#ifdef OLED_SSD1306
U8G2_SSD1306_128X64_NONAME_F_4W_HW_SPI oled(U8G2_R0, U8X8_PIN_NONE, PIN_OLED_DC, PIN_OLED_RST);
#else
U8G2_SH1106_128X64_NONAME_F_4W_HW_SPI oled(U8G2_R0, U8X8_PIN_NONE, PIN_OLED_DC, PIN_OLED_RST);
#endif
WebServer server(80);

// LEDC: channels 0-3 motors (timers 0,1 at 20 kHz), channel 4 piezo (timer 2)
static const uint8_t CH_ML_A = 0, CH_ML_B = 1, CH_MR_A = 2, CH_MR_B = 3, CH_BUZZ = 4;
static const uint32_t MOTOR_HZ = 20000;

// ================================================================ sound
struct Glide {
  uint16_t f0, f1, ms;  // f0 == 0 -> rest, ms == 0 -> end
};

static const Glide SND_MEOW[] = {{620, 950, 110}, {950, 520, 260}, {0, 0, 0}};
static const Glide SND_CHIRP[] = {{1300, 2000, 70}, {0, 0, 40}, {1500, 2200, 70}, {0, 0, 0}};
static const Glide SND_PURR[] = {
    {190, 170, 45}, {0, 0, 35}, {200, 175, 45}, {0, 0, 35}, {190, 170, 45}, {0, 0, 35},
    {205, 180, 45}, {0, 0, 35}, {190, 170, 45}, {0, 0, 35}, {200, 175, 45}, {0, 0, 0}};
static const Glide SND_YAWN[] = {{700, 380, 450}, {0, 0, 0}};
static const Glide SND_WHEE[] = {{500, 1600, 600}, {1600, 1200, 150}, {0, 0, 0}};
static const Glide SND_HELLO[] = {{880, 1320, 90}, {0, 0, 30}, {1320, 1760, 90}, {0, 0, 0}};

class Sound {
 public:
  void play(const Glide* seq) {
    seq_ = seq;
    idx_ = 0;
    t0_ = millis();
  }
  void update() {
    if (!seq_) return;
    const Glide& g = seq_[idx_];
    if (g.ms == 0) {
      ledcWriteTone(CH_BUZZ, 0);
      seq_ = nullptr;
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
  uint8_t idx_ = 0;
  uint32_t t0_ = 0;
} sound;

// ================================================================ motors
struct Step {
  int16_t l, r;  // -255..255
  uint16_t ms;   // 0 -> end
};

static const Step MOVE_WIGGLE[] = {{-130, 130, 130}, {130, -130, 260}, {-130, 130, 130}, {0, 0, 0}};
static const Step MOVE_SPIN[] = {{200, -200, SPIN_MS}, {0, 0, 0}};
static const Step MOVE_HOP_BACK[] = {{-170, -170, 170}, {0, 0, 150}, {150, 150, 190}, {0, 0, 0}};
static const Step MOVE_LOOK_L[] = {{-120, 120, 220}, {0, 0, 900}, {120, -120, 220}, {0, 0, 0}};
static const Step MOVE_LOOK_R[] = {{120, -120, 220}, {0, 0, 900}, {-120, 120, 220}, {0, 0, 0}};
static const Step MOVE_NOD[] = {{90, 90, 90}, {-90, -90, 90}, {0, 0, 0}};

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

  // Before deep sleep: all inputs low (MX1508 standby) and held there.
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
struct Battery {
  float v = 4.0f;
  uint32_t next = 0;
  void update(uint32_t now) {
    if (now < next) return;
    next = now + 2000;
    float mv = 0;
    for (int i = 0; i < 8; i++) mv += analogReadMilliVolts(PIN_VBAT);
    float sample = 2.0f * mv / 8 / 1000.0f;
    v = (v < 1.0f) ? sample : v * 0.8f + sample * 0.2f;
  }
  int percent() const { return constrain(int((v - VBAT_CUTOFF) * 100 / (VBAT_FULL - VBAT_CUTOFF)), 0, 100); }
  bool low() const { return v < VBAT_LOW; }
  bool flat() const { return v > 2.5f && v < VBAT_CUTOFF; }  // < 2.5 V: no battery fitted, running on USB
} battery;

// ================================================================ mood
enum class Mood { Idle, Happy, Love, Dizzy, Drowsy, Asleep, Startled };

struct Cat {
  Mood mood = Mood::Idle;
  uint32_t since = 0, lastTouch = 0;
  uint32_t taps[TAPS_FOR_LOVE] = {0};
  uint8_t tapHead = 0;
  float lookX = 0, lookY = 0, lookTX = 0, lookTY = 0;
  uint32_t nextLook = 0, blinkAt = 0, nextBlink = 2500, nextFidget = 20000;
} cat;

void setMood(Mood m) {
  cat.mood = m;
  cat.since = millis();
  switch (m) {
    case Mood::Happy: sound.play(SND_MEOW); drive.play(MOVE_WIGGLE); break;
    case Mood::Love: sound.play(SND_PURR); drive.play(MOVE_SPIN); break;
    case Mood::Startled: sound.play(SND_CHIRP); drive.play(MOVE_HOP_BACK); break;
    case Mood::Asleep: sound.play(SND_YAWN); break;
    case Mood::Dizzy: sound.play(SND_WHEE); break;
    default: break;
  }
}

void wake(uint32_t now) {
  cat.lastTouch = now;
  if (cat.mood == Mood::Asleep || cat.mood == Mood::Drowsy) setMood(Mood::Idle);
}

// ================================================================ touch
struct Touch {
  bool down = false;
  uint32_t downAt = 0, lastEdge = 0;
  bool holdFired = false;
} touch;

void onTap(uint32_t now) {
  cat.lastTouch = now;
  cat.taps[cat.tapHead] = now;
  cat.tapHead = (cat.tapHead + 1) % TAPS_FOR_LOVE;
  uint32_t oldest = cat.taps[cat.tapHead];
  if (cat.mood == Mood::Asleep || cat.mood == Mood::Drowsy) {
    setMood(Mood::Startled);
  } else if (oldest && now - oldest < TAP_WINDOW_MS) {
    setMood(Mood::Love);
    memset(cat.taps, 0, sizeof(cat.taps));
  } else if (cat.mood != Mood::Love && cat.mood != Mood::Dizzy) {
    setMood(Mood::Happy);
  }
}

void pollTouch(uint32_t now) {
  bool raw = digitalRead(PIN_TOUCH) == HIGH;  // TTP223 default: active high
  if (raw != touch.down && now - touch.lastEdge > 30) {
    touch.lastEdge = now;
    touch.down = raw;
    if (raw) {
      touch.downAt = now;
      touch.holdFired = false;
      onTap(now);
    }
  }
  if (touch.down) {
    cat.lastTouch = now;
    if (!touch.holdFired && now - touch.downAt > HOLD_FOR_LOVE_MS) {
      touch.holdFired = true;
      setMood(Mood::Love);
    }
  }
}

// ================================================================ deep sleep
void goToSleep() {
  drive.park();
  ledcWriteTone(CH_BUZZ, 0);
  oled.setPowerSave(1);
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_OFF);
  // wait for the hand to leave the pad, or we wake straight back up
  uint32_t t0 = millis();
  while (digitalRead(PIN_TOUCH) == HIGH && millis() - t0 < 5000) delay(10);
  esp_deep_sleep_enable_gpio_wakeup(1ULL << PIN_TOUCH, ESP_GPIO_WAKEUP_GPIO_HIGH);
  esp_deep_sleep_start();
}

void updateMood(uint32_t now) {
  uint32_t in = now - cat.since;
  uint32_t idle = now - cat.lastTouch;
  switch (cat.mood) {
    case Mood::Happy:
      if (in > HAPPY_MS) setMood(Mood::Idle);
      break;
    case Mood::Love:
      if (in > LOVE_MS && !touch.down) setMood(Mood::Dizzy);
      break;
    case Mood::Dizzy:
      if (in > DIZZY_MS) setMood(Mood::Happy);
      break;
    case Mood::Startled:
      if (in > STARTLED_MS) setMood(Mood::Happy);
      break;
    case Mood::Idle:
      if (idle > DROWSY_AFTER_MS) setMood(Mood::Drowsy);
      else if (now > cat.nextFidget && !drive.busy()) {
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
    case Mood::Drowsy:
      if (idle > ASLEEP_AFTER_MS) setMood(Mood::Asleep);
      break;
    case Mood::Asleep:
      if (in > DEEP_SLEEP_AFTER_MS && !drive.remoteActive()) goToSleep();
      break;
  }
}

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

void eyeHappy(int cx, int cy) { arc(cx, cy + 10, 13, 200, 340, 2); }      // ^
void eyeClosed(int cx, int cy) { arc(cx, cy - 4, 13, 20, 160, 1); }       // u
void eyeX(int cx, int cy) {
  for (int d = -1; d <= 1; d++) {
    oled.drawLine(cx - 9 + d, cy - 9, cx + 9 + d, cy + 9);
    oled.drawLine(cx - 9 + d, cy + 9, cx + 9 + d, cy - 9);
  }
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

void drawBattery(uint32_t now) {
  if (!battery.low()) return;
  if ((now / 500) % 2) return;  // blink
  oled.drawFrame(110, 1, 14, 7);
  oled.drawBox(124, 3, 2, 3);
  oled.drawBox(112, 3, max(1, battery.percent() * 10 / 100), 3);
}

void drawFace(uint32_t now) {
  // idle gaze, and look towards where we are turning
  int ts = drive.turnSign();
  if (ts) {
    cat.lookTX = ts;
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
  int bob = 0;
  switch (cat.mood) {
    case Mood::Idle:
      eyeOpen(EYE_LX, EYE_Y, open, cat.lookX, cat.lookY, 8);
      eyeOpen(EYE_RX, EYE_Y, open, cat.lookX, cat.lookY, 8);
      mouthCat(0);
      break;
    case Mood::Happy:
      bob = int(2 * sinf(now / 90.0f));
      eyeHappy(EYE_LX, EYE_Y + bob);
      eyeHappy(EYE_RX, EYE_Y + bob);
      mouthOpen();
      break;
    case Mood::Love: {
      int s = 9 + int(2 * sinf(now / 120.0f));
      heart(EYE_LX, EYE_Y, s);
      heart(EYE_RX, EYE_Y, s);
      mouthCat(0);
      break;
    }
    case Mood::Dizzy:
      eyeX(EYE_LX, EYE_Y);
      eyeX(EYE_RX, EYE_Y);
      oled.drawLine(56, MOUTH_Y, 60, MOUTH_Y - 2);
      oled.drawLine(60, MOUTH_Y - 2, 64, MOUTH_Y);
      oled.drawLine(64, MOUTH_Y, 68, MOUTH_Y - 2);
      oled.drawLine(68, MOUTH_Y - 2, 72, MOUTH_Y);
      break;
    case Mood::Drowsy:
      eyeOpen(EYE_LX, EYE_Y, min(open, 0.45f), 0, 0.5f, 8);
      eyeOpen(EYE_RX, EYE_Y, min(open, 0.45f), 0, 0.5f, 8);
      mouthCat(0);
      break;
    case Mood::Asleep: {
      eyeClosed(EYE_LX, EYE_Y + 6);
      eyeClosed(EYE_RX, EYE_Y + 6);
      mouthCat(0);
      oled.setFont(u8g2_font_6x10_tr);
      int ph = (now / 600) % 3;
      for (int i = 0; i <= ph; i++) oled.drawStr(104 + i * 6, 22 - i * 7, "z");
      break;
    }
    case Mood::Startled:
      oled.drawDisc(EYE_LX, EYE_Y, 14);
      oled.drawDisc(EYE_RX, EYE_Y, 14);
      oled.setDrawColor(0);
      oled.drawDisc(EYE_LX, EYE_Y, 3);
      oled.drawDisc(EYE_RX, EYE_Y, 3);
      oled.setDrawColor(1);
      oled.drawCircle(64, MOUTH_Y + 2, 4);
      break;
  }
  drawBattery(now);
  oled.sendBuffer();
}

// ================================================================ web remote
static const char PAGE[] PROGMEM = R"HTML(<!doctype html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,user-scalable=no">
<title>Kitten Rover</title><style>
body{font-family:system-ui,sans-serif;background:#1f1f22;color:#f4efe6;text-align:center;margin:0;padding:16px;user-select:none;-webkit-user-select:none}
h1{font-size:20px;margin:4px 0 12px}
.pad{display:grid;grid-template-columns:repeat(3,88px);grid-template-rows:repeat(3,88px);gap:8px;justify-content:center;touch-action:none}
button{font-size:28px;border:0;border-radius:16px;background:#e8743b;color:#fff}
button:active{background:#c45a24}
.mood{margin-top:16px;display:flex;gap:8px;justify-content:center;flex-wrap:wrap}
.mood button{font-size:16px;padding:12px 16px;background:#5b5f6b}
label{display:block;margin-top:16px}
#bat{opacity:.7;margin-top:12px;font-size:14px}
</style></head><body>
<h1>Kitten Rover</h1>
<div class="pad">
<span></span><button data-l="1" data-r="1">&#9650;</button><span></span>
<button data-l="-1" data-r="1">&#9664;</button><span></span><button data-l="1" data-r="-1">&#9654;</button>
<span></span><button data-l="-1" data-r="-1">&#9660;</button><span></span>
</div>
<label>Speed <input id="spd" type="range" min="80" max="255" value="170"></label>
<div class="mood">
<button onclick="m('happy')">Pat</button><button onclick="m('love')">Love</button>
<button onclick="m('sleep')">Sleep</button><button onclick="m('wake')">Wake</button>
</div>
<div id="bat"></div>
<script>
let t=null,cur=null;
function send(){if(!cur)return;const s=+spd.value;fetch(`/drive?l=${cur[0]*s}&r=${cur[1]*s}`).catch(()=>{});}
document.querySelectorAll('.pad button').forEach(b=>{
 b.addEventListener('pointerdown',e=>{e.preventDefault();b.setPointerCapture(e.pointerId);cur=[+b.dataset.l,+b.dataset.r];send();clearInterval(t);t=setInterval(send,150);});
 const up=()=>{cur=null;clearInterval(t);fetch('/drive?l=0&r=0').catch(()=>{});};
 b.addEventListener('pointerup',up);b.addEventListener('pointercancel',up);
});
function m(x){fetch('/mood?m='+x);}
function bat(){fetch('/status').then(r=>r.json()).then(j=>{document.getElementById('bat').textContent=`Battery ${j.v.toFixed(2)} V (${j.pct}%)`;}).catch(()=>{});}
bat();setInterval(bat,5000);
</script></body></html>)HTML";

void setupWeb() {
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS);
  WiFi.setTxPower(WIFI_POWER_8_5dBm);  // plenty for a desk, less heat and current
  server.on("/", [] { server.send_P(200, "text/html", PAGE); });
  server.on("/drive", [] {
    int l = server.arg("l").toInt(), r = server.arg("r").toInt();
    uint32_t now = millis();
    wake(now);
    if (l == 0 && r == 0) drive.stop();
    else drive.remote(l, r);
    server.send(204);
  });
  server.on("/mood", [] {
    String m = server.arg("m");
    uint32_t now = millis();
    cat.lastTouch = now;
    if (m == "happy") setMood(Mood::Happy);
    else if (m == "love") setMood(Mood::Love);
    else if (m == "sleep") setMood(Mood::Asleep);
    else setMood(Mood::Idle);
    server.send(204);
  });
  server.on("/status", [] {
    char buf[48];
    snprintf(buf, sizeof(buf), "{\"v\":%.2f,\"pct\":%d}", battery.v, battery.percent());
    server.send(200, "application/json", buf);
  });
  server.begin();
}

// ================================================================ setup / loop
void setup() {
  Serial.begin(115200);
  pinMode(PIN_TOUCH, INPUT);
  analogSetPinAttenuation(PIN_VBAT, ADC_11db);
  drive.begin();
  ledcSetup(CH_BUZZ, 2000, 10);
  ledcAttachPin(PIN_BUZZER, CH_BUZZ);
  ledcWriteTone(CH_BUZZ, 0);

  SPI.begin(PIN_OLED_SCK, -1, PIN_OLED_MOSI, -1);  // claim the pins before U8g2 calls SPI.begin()
  oled.begin();
  oled.setBusClock(8000000);

  battery.v = 0;
  battery.update(0);
  randomSeed(esp_random());
  setupWeb();

  uint32_t now = millis();
  cat.lastTouch = now;
  cat.nextFidget = now + 20000;
  if (esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_GPIO) setMood(Mood::Startled);
  else {
    setMood(Mood::Idle);
    sound.play(SND_HELLO);
  }
}

void loop() {
  uint32_t now = millis();
  server.handleClient();
  pollTouch(now);
  battery.update(now);
  if (battery.flat()) goToSleep();
  drive.setLimit(battery.low() ? 160 : 255);
  updateMood(now);
  drive.update();
  sound.update();

  static uint32_t nextFrame = 0;
  if (now >= nextFrame) {
    nextFrame = now + 33;  // ~30 fps
    drawFace(now);
  }
  delay(1);
}
