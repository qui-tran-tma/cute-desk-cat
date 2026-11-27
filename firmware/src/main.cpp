// Cute Desk Cat
// ESP32-S3 Super Mini + 1.54" ST7789 (240x240) + TTP223 touch pad + passive piezo.
//
// Face is drawn every frame from primitives (circles, arcs, triangles) into a
// full-screen sprite, then pushed in one go, so there is no flicker and no
// bitmap assets.
//
// Behaviour
//   pat the head (short tap)   -> happy face + meow
//   5 taps within 4 s, or hold -> love eyes + purr
//   no touch for 45 s          -> drowsy (half-closed eyes)
//   no touch for 90 s          -> asleep (Zzz), backlight dims
//   tap while asleep           -> startled chirp, then happy
//
// Battery build (-DHAS_BATTERY): battery icon while charging or under 20 %,
// deep sleep after 5 min asleep on battery (touch wakes it), and a hard
// shutdown when the cell gets near empty.

#include <Arduino.h>
#include <TFT_eSPI.h>
#ifdef HAS_BATTERY
#include <driver/gpio.h>
#include <esp_sleep.h>
#endif

#ifndef PIN_TOUCH
#define PIN_TOUCH 4
#endif
#ifndef PIN_BUZZER
#define PIN_BUZZER 5
#endif

// ---------------------------------------------------------------- tuning
static const uint32_t DROWSY_AFTER_MS = 45000;
static const uint32_t ASLEEP_AFTER_MS = 90000;
static const uint32_t HAPPY_MS = 2500;
static const uint32_t LOVE_MS = 4000;
static const uint32_t STARTLED_MS = 1200;
static const uint32_t HOLD_FOR_LOVE_MS = 1500;
static const uint8_t TAPS_FOR_LOVE = 5;
static const uint32_t TAP_WINDOW_MS = 4000;
static const uint8_t BL_AWAKE = 255;
static const uint8_t BL_ASLEEP = 40;

// ---------------------------------------------------------------- colours
static const uint16_t C_BG = TFT_BLACK;
static const uint16_t C_EYE = 0xFFFF;
static const uint16_t C_PUPIL = 0x18E3;
static const uint16_t C_PINK = 0xFB56;    // nose / blush
static const uint16_t C_MOUTH = 0xD9A7;   // open mouth
static const uint16_t C_LINE = 0xCE79;    // whiskers, closed eyes
static const uint16_t C_HEART = 0xF8A8;
static const uint16_t C_ZZZ = 0x8D7F;

TFT_eSPI tft;
TFT_eSprite fb(&tft);

#ifdef HAS_BATTERY
void drawBattery(uint32_t now);
#endif

// ================================================================ sound
// Non-blocking glide sequencer on one LEDC channel.
struct Glide {
  uint16_t f0, f1, ms;  // f0 == 0 -> rest
};

static const Glide SND_MEOW[] = {{620, 950, 110}, {950, 520, 260}, {0, 0, 0}};
static const Glide SND_CHIRP[] = {{1300, 2000, 70}, {0, 0, 40}, {1500, 2200, 70}, {0, 0, 0}};
static const Glide SND_PURR[] = {
    {190, 170, 45}, {0, 0, 35}, {200, 175, 45}, {0, 0, 35}, {190, 170, 45}, {0, 0, 35},
    {205, 180, 45}, {0, 0, 35}, {190, 170, 45}, {0, 0, 35}, {200, 175, 45}, {0, 0, 0}};
static const Glide SND_YAWN[] = {{700, 380, 450}, {0, 0, 0}};

static const uint8_t BUZZ_CH = 0;
static const uint8_t BL_CH = 1;

class Sound {
 public:
  void play(const Glide* seq) {
    seq_ = seq;
    idx_ = 0;
    stepStart_ = millis();
  }
  void update() {
    if (!seq_) return;
    const Glide& g = seq_[idx_];
    if (g.ms == 0) {  // terminator
      ledcWriteTone(BUZZ_CH, 0);
      seq_ = nullptr;
      return;
    }
    uint32_t el = millis() - stepStart_;
    if (el >= g.ms) {
      idx_++;
      stepStart_ = millis();
      return;
    }
    if (g.f0 == 0) {
      ledcWriteTone(BUZZ_CH, 0);
    } else {
      uint32_t f = g.f0 + (int32_t(g.f1) - int32_t(g.f0)) * int32_t(el) / int32_t(g.ms);
      ledcWriteTone(BUZZ_CH, f);
    }
  }

 private:
  const Glide* seq_ = nullptr;
  uint8_t idx_ = 0;
  uint32_t stepStart_ = 0;
};

Sound sound;

// ================================================================ mood
enum class Mood { Idle, Happy, Love, Drowsy, Asleep, Startled };

struct Cat {
  Mood mood = Mood::Idle;
  uint32_t moodSince = 0;
  uint32_t lastTouch = 0;
  uint32_t tapTimes[TAPS_FOR_LOVE] = {0};
  uint8_t tapHead = 0;
  // idle eye motion
  float lookX = 0, lookY = 0, lookTX = 0, lookTY = 0;
  uint32_t nextLook = 0;
  uint32_t blinkStart = 0, nextBlink = 2000;
} cat;

void setMood(Mood m) {
  cat.mood = m;
  cat.moodSince = millis();
  ledcWrite(BL_CH, m == Mood::Asleep ? BL_ASLEEP : BL_AWAKE);
  switch (m) {
    case Mood::Happy: sound.play(SND_MEOW); break;
    case Mood::Love: sound.play(SND_PURR); break;
    case Mood::Startled: sound.play(SND_CHIRP); break;
    case Mood::Asleep: sound.play(SND_YAWN); break;
    default: break;
  }
}

// ================================================================ input
struct Touch {
  bool down = false;
  uint32_t downAt = 0;
  bool holdFired = false;
} touch;

void onTap(uint32_t now) {
  cat.lastTouch = now;
  cat.tapTimes[cat.tapHead] = now;
  cat.tapHead = (cat.tapHead + 1) % TAPS_FOR_LOVE;
  uint32_t oldest = cat.tapTimes[cat.tapHead];  // tap N-TAPS ago

  if (cat.mood == Mood::Asleep || cat.mood == Mood::Drowsy) {
    setMood(Mood::Startled);
  } else if (oldest && now - oldest < TAP_WINDOW_MS) {
    setMood(Mood::Love);
    memset(cat.tapTimes, 0, sizeof(cat.tapTimes));
  } else if (cat.mood != Mood::Love) {
    setMood(Mood::Happy);
  }
}

void pollTouch(uint32_t now) {
  static uint32_t lastEdge = 0;
  bool raw = digitalRead(PIN_TOUCH) == HIGH;  // TTP223 default: active high
  if (raw != touch.down && now - lastEdge > 30) {
    lastEdge = now;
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

void updateMood(uint32_t now) {
  uint32_t inMood = now - cat.moodSince;
  uint32_t idle = now - cat.lastTouch;
  switch (cat.mood) {
    case Mood::Happy:
      if (inMood > HAPPY_MS) setMood(Mood::Idle);
      break;
    case Mood::Love:
      if (inMood > LOVE_MS && !touch.down) setMood(Mood::Idle);
      break;
    case Mood::Startled:
      if (inMood > STARTLED_MS) setMood(Mood::Happy);
      break;
    case Mood::Idle:
      if (idle > DROWSY_AFTER_MS) setMood(Mood::Drowsy);
      break;
    case Mood::Drowsy:
      if (idle > ASLEEP_AFTER_MS) setMood(Mood::Asleep);
      break;
    case Mood::Asleep:
      break;
  }
}

// ================================================================ drawing
static const int EYE_L_X = 78, EYE_R_X = 162, EYE_Y = 100;
static const int NOSE_Y = 146;

// Thick polyline along a circular arc, angles in degrees (0 = +x, clockwise, screen coords).
void arc(int cx, int cy, int r, float a0, float a1, float w, uint16_t c) {
  const int steps = 14;
  float px = cx + r * cosf(radians(a0)), py = cy + r * sinf(radians(a0));
  for (int i = 1; i <= steps; i++) {
    float a = radians(a0 + (a1 - a0) * i / steps);
    float x = cx + r * cosf(a), y = cy + r * sinf(a);
    fb.drawWideLine(px, py, x, y, w, c, C_BG);
    px = x;
    py = y;
  }
}

void heart(int cx, int cy, int s, uint16_t c) {
  int r = s / 2;
  fb.fillCircle(cx - r, cy - r / 2, r, c);
  fb.fillCircle(cx + r, cy - r / 2, r, c);
  fb.fillTriangle(cx - 2 * r, cy - r / 4, cx + 2 * r, cy - r / 4, cx, cy + int(s * 1.25f), c);
}

// open eye; openness 0..1 (blink / drowsy lid)
void eyeOpen(int cx, int cy, float open, float lx, float ly, int pupilR) {
  const int rx = 26, ry = 30;
  int h = max(2, int(ry * open));
  fb.fillEllipse(cx, cy, rx, h, C_EYE);
  if (open > 0.25f) {
    int px = cx + int(lx * 9), py = cy + int(ly * 9 * open);
    fb.fillCircle(px, py, pupilR, C_PUPIL);
    fb.fillCircle(px - pupilR / 3 - 2, py - pupilR / 3 - 3, max(3, pupilR / 3), C_EYE);  // sparkle
    fb.fillCircle(px + pupilR / 3, py + pupilR / 3, 2, C_EYE);
    // clip pupil to the lid
    fb.fillRect(cx - rx - 2, cy - ry - 14, rx * 2 + 4, ry - h + 14, C_BG);
    fb.fillRect(cx - rx - 2, cy + h + 1, rx * 2 + 4, ry - h + 14, C_BG);
  }
}

void eyeHappy(int cx, int cy) { arc(cx, cy + 14, 22, 200, 340, 7, C_EYE); }   // ^
void eyeClosed(int cx, int cy) { arc(cx, cy - 8, 22, 20, 160, 6, C_LINE); }    // u

void whiskers(int dy) {
  for (int i = -1; i <= 1; i++) {
    fb.drawWideLine(58, NOSE_Y + 10 + dy + i * 10, 10, NOSE_Y + 4 + dy + i * 16, 2.5, C_LINE, C_BG);
    fb.drawWideLine(182, NOSE_Y + 10 + dy + i * 10, 230, NOSE_Y + 4 + dy + i * 16, 2.5, C_LINE, C_BG);
  }
}

void nose(int dy) { fb.fillTriangle(110, NOSE_Y + dy, 130, NOSE_Y + dy, 120, NOSE_Y + 11 + dy, C_PINK); }

void mouthW(int dy) {  // resting cat "w"
  arc(108, NOSE_Y + 12 + dy, 12, 10, 170, 4, C_LINE);
  arc(132, NOSE_Y + 12 + dy, 12, 10, 170, 4, C_LINE);
}

void mouthOpen(int dy, int r) {
  fb.fillCircle(120, NOSE_Y + 20 + dy, r, C_MOUTH);
  fb.fillRect(120 - r - 1, NOSE_Y + 20 + dy - r - 1, 2 * r + 2, r + 1, C_BG);
  fb.fillCircle(120, NOSE_Y + 20 + dy + r / 2, r / 2, C_PINK);  // tongue
  mouthW(dy);
}

void blush(int dy) {
  fb.fillEllipse(48, EYE_Y + 42 + dy, 16, 8, C_PINK);
  fb.fillEllipse(192, EYE_Y + 42 + dy, 16, 8, C_PINK);
}

void zzz(uint32_t now) {
  fb.setTextColor(C_ZZZ, C_BG);
  for (int i = 0; i < 3; i++) {
    uint32_t t = (now / 30 + i * 33) % 100;  // 0..99 rising
    int x = 170 + t / 3 + i * 4;
    int y = 70 - t / 2;
    fb.setTextSize(1 + i);
    fb.setCursor(x, y);
    fb.print("z");
  }
}

void updateIdleEyes(uint32_t now) {
  if (now > cat.nextLook) {
    // mostly look at the viewer, sometimes glance around
    if (random(100) < 55) {
      cat.lookTX = 0;
      cat.lookTY = 0;
    } else {
      cat.lookTX = random(-100, 101) / 100.0f;
      cat.lookTY = random(-60, 61) / 100.0f;
    }
    cat.nextLook = now + random(900, 3500);
  }
  cat.lookX += (cat.lookTX - cat.lookX) * 0.25f;
  cat.lookY += (cat.lookTY - cat.lookY) * 0.25f;
  if (now > cat.nextBlink) {
    cat.blinkStart = now;
    cat.nextBlink = now + random(2200, 6000);
  }
}

float blinkOpen(uint32_t now) {
  uint32_t t = now - cat.blinkStart;
  if (t > 160) return 1.0f;
  return fabsf(t - 80.0f) / 80.0f;  // 1 -> 0 -> 1
}

void render(uint32_t now) {
  fb.fillSprite(C_BG);
  float breathe = sinf(now / 900.0f);
  int dy = int(breathe * 3);
  uint32_t inMood = now - cat.moodSince;

  switch (cat.mood) {
    case Mood::Idle: {
      updateIdleEyes(now);
      float o = blinkOpen(now);
      eyeOpen(EYE_L_X, EYE_Y + dy, o, cat.lookX, cat.lookY, 13);
      eyeOpen(EYE_R_X, EYE_Y + dy, o, cat.lookX, cat.lookY, 13);
      nose(dy);
      mouthW(dy);
      whiskers(dy);
      break;
    }
    case Mood::Happy: {
      int bounce = int(fabsf(sinf(inMood / 120.0f)) * -6);
      eyeHappy(EYE_L_X, EYE_Y + bounce);
      eyeHappy(EYE_R_X, EYE_Y + bounce);
      blush(bounce);
      nose(bounce);
      mouthOpen(bounce, inMood < 400 ? 16 : 11);
      whiskers(bounce);
      break;
    }
    case Mood::Love: {
      int s = 20 + int(sinf(now / 140.0f) * 3);  // heartbeat
      heart(EYE_L_X, EYE_Y + dy, s, C_HEART);
      heart(EYE_R_X, EYE_Y + dy, s, C_HEART);
      blush(dy);
      nose(dy);
      mouthW(dy);
      whiskers(dy);
      // purr loops while still being held
      if (touch.down && inMood % 1000 < 20) sound.play(SND_PURR);
      break;
    }
    case Mood::Drowsy: {
      // heavy lids that sag and recover
      float o = 0.35f + 0.15f * sinf(now / 1400.0f);
      eyeOpen(EYE_L_X, EYE_Y + dy + 6, o, 0, 0.6f, 11);
      eyeOpen(EYE_R_X, EYE_Y + dy + 6, o, 0, 0.6f, 11);
      nose(dy);
      mouthW(dy);
      whiskers(dy);
      break;
    }
    case Mood::Asleep: {
      int sdy = int(sinf(now / 1600.0f) * 4);  // slow sleep breathing
      eyeClosed(EYE_L_X, EYE_Y + 10 + sdy);
      eyeClosed(EYE_R_X, EYE_Y + 10 + sdy);
      nose(sdy);
      mouthW(sdy);
      whiskers(sdy);
      zzz(now);
      break;
    }
    case Mood::Startled: {
      int shake = (inMood < 500) ? int(sinf(inMood / 18.0f) * 4) : 0;
      fb.fillCircle(EYE_L_X + shake, EYE_Y, 30, C_EYE);
      fb.fillCircle(EYE_R_X + shake, EYE_Y, 30, C_EYE);
      fb.fillCircle(EYE_L_X + shake, EYE_Y, 7, C_PUPIL);
      fb.fillCircle(EYE_R_X + shake, EYE_Y, 7, C_PUPIL);
      nose(0);
      fb.fillEllipse(120 + shake, NOSE_Y + 26, 8, 11, C_MOUTH);
      whiskers(-4);
      break;
    }
  }
#ifdef HAS_BATTERY
  drawBattery(now);
#endif
  fb.pushSprite(0, 0);
}

// ================================================================ battery
#ifdef HAS_BATTERY
static const uint32_t DEEP_SLEEP_AFTER_MS = 5UL * 60UL * 1000UL;  // in Asleep mood, on battery
static const uint16_t VBAT_CUTOFF_MV = 3400;  // diode + LDO dropout: below this the 3V3 rail sags
static const uint16_t VBUS_PRESENT_MV = 4400;

struct Power {
  uint16_t vbat = 4000;  // mV
  uint8_t pct = 100;
  bool usb = false;
  uint32_t lastRead = 0;
  bool valid = false;
} power;

uint8_t lipoPercent(uint16_t mv) {
  static const uint16_t MV[] = {3400, 3550, 3650, 3700, 3750, 3800, 3850, 3900, 4000, 4100, 4180};
  static const uint8_t PCT[] = {0, 5, 10, 20, 30, 40, 50, 60, 75, 90, 100};
  const int n = sizeof(MV) / sizeof(MV[0]);
  if (mv <= MV[0]) return 0;
  if (mv >= MV[n - 1]) return 100;
  for (int i = 1; i < n; i++) {
    if (mv < MV[i]) return PCT[i - 1] + (PCT[i] - PCT[i - 1]) * (mv - MV[i - 1]) / (MV[i] - MV[i - 1]);
  }
  return 100;
}

void readPower(uint32_t now) {
  if (power.valid && now - power.lastRead < 1000) return;
  power.lastRead = now;
  uint32_t a = 0, b = 0;
  for (int i = 0; i < 8; i++) {
    a += analogReadMilliVolts(PIN_VBAT);
    b += analogReadMilliVolts(PIN_VBUS);
  }
  uint16_t vbat = a / 8 * 2;  // 1:2 divider
  power.usb = b / 8 * 2 > VBUS_PRESENT_MV;
  power.vbat = power.valid ? (power.vbat * 3 + vbat) / 4 : vbat;
  power.pct = lipoPercent(power.vbat);
  power.valid = true;
}

void drawBattery(uint32_t now) {
  bool low = power.pct <= 20;
  if (!power.usb && !low) return;
  if (!power.usb && power.pct <= 10 && (now / 500) % 2) return;  // blink when nearly empty
  const int x = 204, y = 8, w = 26, h = 13;
  uint16_t c = power.usb ? TFT_GREEN : (low ? TFT_RED : TFT_WHITE);
  fb.drawRoundRect(x, y, w, h, 3, c);
  fb.fillRect(x + w, y + 4, 2, h - 8, c);
  int fill = (w - 4) * power.pct / 100;
  if (power.usb) fill = (w - 4) * ((now / 400) % 5) / 4;  // charging sweep
  fb.fillRect(x + 2, y + 2, fill, h - 4, c);
  if (power.usb) {  // little bolt
    fb.fillTriangle(x - 10, y + 7, x - 4, y - 1, x - 5, y + 6, TFT_YELLOW);
    fb.fillTriangle(x - 4, y + 5, x - 10, y + 14, x - 9, y + 7, TFT_YELLOW);
  }
}

void enterDeepSleep() {
  ledcWriteTone(BUZZ_CH, 0);
  ledcWrite(BL_CH, 0);
  tft.writecommand(0x10);  // ST7789 SLPIN
  delay(10);
  ledcDetachPin(TFT_BL);
  pinMode(TFT_BL, OUTPUT);
  digitalWrite(TFT_BL, LOW);
  gpio_hold_en((gpio_num_t)TFT_BL);
  gpio_deep_sleep_hold_en();
  esp_sleep_enable_ext0_wakeup((gpio_num_t)PIN_TOUCH, 1);  // TTP223 goes high on touch
  esp_deep_sleep_start();
}

void managePower(uint32_t now) {
  readPower(now);
  if (power.usb) return;
  bool flat = power.vbat < VBAT_CUTOFF_MV;
  bool longAsleep = cat.mood == Mood::Asleep && now - cat.moodSince > DEEP_SLEEP_AFTER_MS;
  if (flat || longAsleep) enterDeepSleep();
}
#endif

// ================================================================ main
void setup() {
  Serial.begin(115200);
#ifdef HAS_BATTERY
  gpio_hold_dis((gpio_num_t)TFT_BL);
  gpio_deep_sleep_hold_dis();
  analogSetPinAttenuation(PIN_VBAT, ADC_11db);
  analogSetPinAttenuation(PIN_VBUS, ADC_11db);
#endif
  pinMode(PIN_TOUCH, INPUT);

  ledcSetup(BUZZ_CH, 2000, 8);
  ledcAttachPin(PIN_BUZZER, BUZZ_CH);
  ledcWriteTone(BUZZ_CH, 0);

  tft.init();
  tft.setRotation(0);
  tft.fillScreen(C_BG);

  // PWM backlight so the cat can dim while asleep (TFT_eSPI already set the pin high)
  ledcSetup(BL_CH, 5000, 8);
  ledcAttachPin(TFT_BL, BL_CH);
  ledcWrite(BL_CH, BL_AWAKE);

  fb.setColorDepth(16);
  if (!fb.createSprite(240, 240)) {
    Serial.println("sprite alloc failed");
  }
  randomSeed(esp_random());

  uint32_t now = millis();
  cat.lastTouch = now;
#ifdef HAS_BATTERY
  if (esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_EXT0) {
    setMood(Mood::Startled);  // woken from deep sleep by a pat
    return;
  }
#endif
  setMood(Mood::Happy);  // say hello on boot
}

void loop() {
  static uint32_t lastFrame = 0;
  uint32_t now = millis();
  pollTouch(now);
  updateMood(now);
  sound.update();
#ifdef HAS_BATTERY
  managePower(now);
#endif
  if (now - lastFrame >= 33) {  // ~30 fps
    lastFrame = now;
    render(now);
  }
}
