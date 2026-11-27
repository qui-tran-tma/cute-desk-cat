// Kitten Rover face: ring-eyed cat on the 1.3" SH1106 I2C OLED, with eight moods.
//   Idle      : big ring eyes, blinks, glances left/right
//   Sleepy    : after 15 s without touch. Closed eyes, breathing, floating "z z Z"
//               8 s later the ESP32 deep-sleeps with the sleeping face left on the OLED;
//               2 min after that the OLED is switched off too. A touch wakes everything.
//   touch while asleep -> Surprised (jolt) -> Happy -> Idle
//   touch while awake  -> next reaction, cycling:
//                         Surprised, Curious, Happy, Love, Angry, Sad -> back to Idle
// The mood set and the touch-cycle behaviour follow yumobuilds' Yumo Cat Robot Car; the faces
// here are drawn from scratch as vector shapes (that project plays 240x240 colour frames).
// Serial test: send i/z/s/c/h/l/a/d to force Idle/Sleepy/Surprised/Curious/Happy/Love/Angry/Sad.
// Build/flash:  pio run -e face -t upload

#include <Arduino.h>
#include <U8g2lib.h>
#include <Wire.h>
#include <esp_sleep.h>

// No I2C pins in the constructor: setup() starts Wire on the right pins first. Giving U8g2 the
// pins too makes it switch them to plain GPIO outputs, which kills the already-running bus.
#ifdef OLED_SSD1306
U8G2_SSD1306_128X64_NONAME_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE);
#else
U8G2_SH1106_128X64_NONAME_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE);
#endif

static const uint32_t SLEEP_AFTER_MS = 15000;
static const uint32_t WAKE_JOLT_MS = 500;  // Surprised when woken, before Happy
static const uint32_t SNOOZE_BEFORE_DEEP_SLEEP_MS = 8000;  // animated z's, then the chip sleeps
static const uint64_t SCREEN_OFF_AFTER_S = 120;  // static sleeping face stays lit this long

static const int EYE_LX = 36, EYE_RX = 92, EYE_Y = 35, EYE_R = 16, EYE_HOLE = 10;
static const int MOUTH_Y = 46;

static const uint8_t CH_BUZZ = 0;
static const uint8_t UPPER = U8G2_DRAW_UPPER_LEFT | U8G2_DRAW_UPPER_RIGHT;
static const uint8_t LOWER = U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT;

// ---------------------------------------------------------------- sound
// A piezo can only play one square-wave pitch, so cat sounds are faked with pitch glides:
// a meow rises fast then falls slowly; a purr is a low tone chopped ~25 times a second;
// a hiss is a pitch that jumps at random. A background task steps the pitch every 4 ms so
// the animation never stalls the sound.
static const uint8_t NOISE = 255;
struct Glide {
  uint16_t f0, f1;  // start/end pitch in Hz, 0 = silence
  uint16_t ms;      // duration; ms == 0 ends the sound
  uint8_t chopHz;   // >0: gate the tone on/off at this rate; NOISE: random pitch in f0..f1
};

static const Glide SND_MEW[] = {{1100, 1700, 90, 0}, {1700, 1300, 130, 0}, {0, 0, 0, 0}};  // startled squeak
static const Glide SND_MRRP[] = {{500, 800, 200, 35}, {800, 1400, 250, 35}, {0, 0, 0, 0}};  // curious trill "mrrp?"
static const Glide SND_MEOW[] = {  // "me" up, "ooow" down
    {650, 1250, 180, 0}, {1250, 1150, 380, 0}, {1150, 550, 600, 0}, {0, 0, 0, 0}};
static const Glide SND_PURR[] = {
    {200, 240, 800, 25}, {240, 200, 800, 25}, {200, 240, 800, 25}, {0, 0, 0, 0}};
static const Glide SND_HISS[] = {{2200, 4200, 700, NOISE}, {0, 0, 120, 0}, {1800, 3200, 350, NOISE}, {0, 0, 0, 0}};
static const Glide SND_SAD[] = {{950, 1050, 200, 0}, {1050, 480, 900, 0}, {0, 0, 0, 0}};  // "mew..."
static const Glide SND_YAWN[] = {{600, 950, 300, 0}, {950, 400, 800, 0}, {0, 0, 0, 0}};  // falling asleep

static const Glide *volatile sndRequest = nullptr;

static void soundTask(void *) {
  const Glide *g = nullptr;
  uint32_t segStart = 0;
  uint32_t lastHz = 0;
  for (;;) {
    const Glide *req = sndRequest;
    if (req) {
      sndRequest = nullptr;
      g = req;
      segStart = millis();
    }
    uint32_t hz = 0;
    if (g) {
      uint32_t el = millis() - segStart;
      while (g->ms && el >= g->ms) {
        el -= g->ms;
        segStart += g->ms;
        g++;
      }
      if (!g->ms) {
        g = nullptr;
      } else if (g->chopHz == NOISE) {
        hz = random(g->f0, g->f1);
      } else if (g->f0 && !(g->chopHz && (el * g->chopHz * 2 / 1000) % 2)) {
        hz = g->f0 + (int32_t(g->f1) - int32_t(g->f0)) * int32_t(el) / int32_t(g->ms);
      }
    }
    if (hz != lastHz) {
      ledcWriteTone(CH_BUZZ, hz);
      lastHz = hz;
    }
    vTaskDelay(pdMS_TO_TICKS(4));
  }
}

static void play(const Glide *snd) { sndRequest = snd; }

// ---------------------------------------------------------------- moods
enum class Mood : uint8_t { Idle, Sleepy, Surprised, Curious, Happy, Love, Angry, Sad };

struct MoodInfo {
  const char *name;
  uint32_t ms;  // how long a touch reaction lasts (unused for Idle/Sleepy)
  const Glide *sound;
};
static const MoodInfo MOODS[] = {
    {"Idle", 0, nullptr},        {"Sleepy", 0, SND_YAWN},   {"Surprised", 1500, SND_MEW},
    {"Curious", 3000, SND_MRRP}, {"Happy", 2600, SND_MEOW}, {"Love", 3200, SND_PURR},
    {"Angry", 2600, SND_HISS},   {"Sad", 3600, SND_SAD},
};
static const Mood TOUCH_REACTIONS[] = {Mood::Surprised, Mood::Curious, Mood::Happy,
                                       Mood::Love,      Mood::Angry,   Mood::Sad};
static const int REACTION_COUNT = sizeof(TOUCH_REACTIONS) / sizeof(TOUCH_REACTIONS[0]);

static Mood mood = Mood::Idle;
static uint32_t moodSince = 0, lastTouch = 0;
static bool waking = false;  // Surprised is the short wake-up jolt, Happy follows
static int reactCursor = 0;
static uint32_t nextBlink = 2000, blinkUntil = 0, nextGlance = 5000, glanceUntil = 0;
static int glanceDx = 0;

static void setMood(Mood m, uint32_t now) {
  mood = m;
  moodSince = now;
  const MoodInfo &info = MOODS[int(m)];
  if (info.sound) play(info.sound);
  Serial.printf("mood %s\n", info.name);
}

// ---------------------------------------------------------------- drawing
static void ring(int cx, int cy, int rOuter, int rInner, uint8_t part = U8G2_DRAW_ALL) {
  oled.setDrawColor(1);
  oled.drawDisc(cx, cy, rOuter, part);
  oled.setDrawColor(0);
  oled.drawDisc(cx, cy, rInner, part);
  oled.setDrawColor(1);
}

static void thickLine(int x0, int y0, int x1, int y1, int thick = 2) {
  for (int t = 0; t < thick; t++) oled.drawLine(x0, y0 + t, x1, y1 + t);
}

// Ring eye with a slanted eyelid across the top. `deepDir` (+1 right, -1 left) is the side
// where the lid comes down furthest, reaching `depth` px relative to the eye centre.
static void liddedEye(int cx, int cy, int deepDir, int depth) {
  ring(cx, cy, EYE_R, EYE_HOLE);
  const int top = cy - EYE_R - 1;
  const int xShallow = cx - deepDir * (EYE_R + 1), xDeep = cx + deepDir * (EYE_R + 1);
  oled.setDrawColor(0);
  oled.drawTriangle(xShallow, top, xDeep, top, xDeep, cy + depth);
  oled.setDrawColor(1);
  thickLine(xShallow, top + 1, xDeep, cy + depth, 3);
}

static void whiskers(int dx, int dy) {
  thickLine(3 + dx, 37 + dy, 11 + dx, 39 + dy);
  thickLine(3 + dx, 47 + dy, 11 + dx, 45 + dy);
  thickLine(124 + dx, 37 + dy, 116 + dx, 39 + dy);
  thickLine(124 + dx, 47 + dy, 116 + dx, 45 + dy);
}

static void brow(int x, int y) { oled.drawRBox(x, y, 12, 5, 2); }
static void brows(int y) {
  brow(EYE_LX + 2, y);
  brow(EYE_RX - 14, y);
}

// The "w" cat mouth; `open` adds a little smiling mouth below it.
static void mouth(int dx, int dy, bool open) {
  for (int t = 0; t < 2; t++) {
    oled.drawCircle(60 + dx, MOUTH_Y + dy + t, 4, LOWER);
    oled.drawCircle(68 + dx, MOUTH_Y + dy + t, 4, LOWER);
  }
  if (open) oled.drawDisc(64 + dx, MOUTH_Y + 5 + dy, 4, LOWER);
}

static void frown(int dx, int dy, int r) {
  for (int t = 0; t < 2; t++) oled.drawCircle(64 + dx, MOUTH_Y + 7 + dy + t, r, UPPER);
}

static void heart(int cx, int cy, int r) {
  oled.drawDisc(cx - r, cy, r);
  oled.drawDisc(cx + r, cy, r);
  oled.drawTriangle(cx - 2 * r, cy + 1, cx + 2 * r, cy + 1, cx, cy + 2 * r + 2);
}

static bool frozen = false;  // draw the still frame that stays on screen during deep sleep

static void drawFace(uint32_t now) {
  const uint32_t in = now - moodSince;
  oled.clearBuffer();

  switch (mood) {
    case Mood::Idle: {
      const int dx = now < glanceUntil ? glanceDx : 0;
      brows(6);
      if (now < blinkUntil) {
        oled.drawRBox(EYE_LX - 14 + dx, EYE_Y - 2, 28, 5, 2);
        oled.drawRBox(EYE_RX - 14 + dx, EYE_Y - 2, 28, 5, 2);
      } else {
        ring(EYE_LX + dx, EYE_Y, EYE_R, EYE_HOLE);
        ring(EYE_RX + dx, EYE_Y, EYE_R, EYE_HOLE);
      }
      whiskers(0, 0);
      mouth(0, 0, false);
      break;
    }
    case Mood::Sleepy: {
      const int dy = (in / 1100) % 2;  // slow breathing
      ring(EYE_LX, EYE_Y - 2 + dy, 14, 11, LOWER);
      ring(EYE_RX, EYE_Y - 2 + dy, 14, 11, LOWER);
      whiskers(0, dy);
      mouth(0, dy, false);
      const int zs = frozen ? 3 : (in / 500) % 4;  // 0..3 z's drifting up and growing
      if (zs >= 1) { oled.setFont(u8g2_font_5x8_tr); oled.drawStr(100, 24, "z"); }
      if (zs >= 2) { oled.setFont(u8g2_font_7x13B_tr); oled.drawStr(107, 17, "z"); }
      if (zs >= 3) { oled.setFont(u8g2_font_9x15B_tr); oled.drawStr(116, 10, "Z"); }
      break;
    }
    case Mood::Surprised: {
      const int dy = in < 120 ? -3 : 0;  // little jump
      brows(1 + dy);
      ring(EYE_LX, EYE_Y + 1 + dy, EYE_R + 1, EYE_HOLE + 3);
      ring(EYE_RX, EYE_Y + 1 + dy, EYE_R + 1, EYE_HOLE + 3);
      whiskers(0, -1 + dy);
      oled.drawCircle(64, MOUTH_Y + 3 + dy, 3);  // little "o"
      oled.drawCircle(64, MOUTH_Y + 3 + dy, 2);
      if ((in / 160) % 2 == 0) {  // flashing "!!"
        oled.setFont(u8g2_font_9x15B_tr);
        oled.drawStr(55, 13, "!!");
      }
      break;
    }
    case Mood::Curious: {
      // Head tilt: one eye wide with a raised brow, the other smaller, both scanning sideways.
      const int dx = int(6 * sinf(in * 0.0042f));
      brow(EYE_LX + 2 + dx, 1);
      brow(EYE_RX - 14 + dx, 10);
      ring(EYE_LX + dx, EYE_Y, EYE_R, EYE_HOLE);
      ring(EYE_RX + dx, EYE_Y + 3, 13, 8);
      whiskers(0, 0);
      mouth(dx / 2, 0, false);
      oled.setFont(u8g2_font_9x15B_tr);
      oled.drawStr(116, 14 + ((in / 300) % 2), "?");
      break;
    }
    case Mood::Happy: {
      const int dy = (in / 160) % 2 ? -2 : 0;  // bounce
      brows(4 + dy);
      ring(EYE_LX, EYE_Y + 7 + dy, 15, 10, UPPER);
      ring(EYE_RX, EYE_Y + 7 + dy, 15, 10, UPPER);
      whiskers(0, dy);
      mouth(0, dy, true);
      break;
    }
    case Mood::Love: {
      const int r = (in / 280) % 2 ? 7 : 6;  // heartbeat
      heart(EYE_LX, EYE_Y - 6, r);
      heart(EYE_RX, EYE_Y - 6, r);
      whiskers(0, 0);
      mouth(0, 0, true);
      const int rise = (in / 90) % 16;  // small hearts floating up
      heart(64, 20 - rise, 2);
      heart(14, 26 - (rise + 8) % 16, 2);
      heart(114, 26 - (rise + 4) % 16, 2);
      break;
    }
    case Mood::Angry: {
      const int dx = (in / 70) % 2 ? 1 : -1;  // trembling
      liddedEye(EYE_LX + dx, EYE_Y + 2, +1, 0);
      liddedEye(EYE_RX + dx, EYE_Y + 2, -1, 0);
      whiskers(dx, -2);
      frown(dx, 0, 5);
      break;
    }
    case Mood::Sad: {
      const int dy = min<int>(in / 250, 2);  // slowly droops
      liddedEye(EYE_LX, EYE_Y + dy, -1, -4);
      liddedEye(EYE_RX, EYE_Y + dy, +1, -4);
      whiskers(0, 3 + dy);
      frown(0, dy - 1, 4);
      const int fall = (in / 110) % 14;  // tear rolling down from the left eye
      oled.drawDisc(EYE_LX - 20, EYE_Y + 6 + fall, 2);
      oled.drawTriangle(EYE_LX - 22, EYE_Y + 5 + fall, EYE_LX - 18, EYE_Y + 5 + fall, EYE_LX - 20,
                        EYE_Y + 1 + fall);
      break;
    }
  }
  oled.sendBuffer();
}

// ---------------------------------------------------------------- behaviour
static void onTouch(uint32_t now) {
  lastTouch = now;
  if (mood == Mood::Sleepy) {
    waking = true;
    setMood(Mood::Surprised, now);
  } else {
    waking = false;
    setMood(TOUCH_REACTIONS[reactCursor], now);
    reactCursor = (reactCursor + 1) % REACTION_COUNT;
  }
}

// Deep sleep until the touch pad goes high. The OLED keeps showing whatever was drawn last
// without the ESP32, so the sleeping face stays up; a timer wake-up later blanks it.
static void deepSleep(bool screenOn) {
  ledcWriteTone(CH_BUZZ, 0);
  if (screenOn) {
    frozen = true;
    drawFace(millis());
    esp_sleep_enable_timer_wakeup(SCREEN_OFF_AFTER_S * 1000000ULL);
  } else {
    oled.setPowerSave(1);
  }
  esp_deep_sleep_enable_gpio_wakeup(1ULL << PIN_TOUCH, ESP_GPIO_WAKEUP_GPIO_HIGH);  // GPIO0-5 only
  Serial.println(screenOn ? "deep sleep, face on" : "deep sleep, screen off");
  Serial.flush();
  esp_deep_sleep_start();
}

static void pollSerial(uint32_t now) {
  if (!Serial.available()) return;
  static const char KEYS[] = "izschlad";  // same order as the Mood enum
  const char *hit = strchr(KEYS, tolower(Serial.read()));
  if (!hit || !*hit) return;
  waking = false;
  lastTouch = now;
  setMood(Mood(hit - KEYS), now);
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_TOUCH, INPUT_PULLDOWN);  // TTP223 output is active high

  ledcSetup(CH_BUZZ, 2000, 10);
  ledcAttachPin(PIN_BUZZER, CH_BUZZ);
  ledcWriteTone(CH_BUZZ, 0);
  xTaskCreate(soundTask, "sound", 2048, nullptr, 2, nullptr);

  Wire.begin(PIN_OLED_SDA, PIN_OLED_SCL);
  oled.setBusClock(400000);
  oled.begin();
  oled.setContrast(255);

  lastTouch = millis();
  switch (esp_sleep_get_wakeup_cause()) {
    case ESP_SLEEP_WAKEUP_TIMER:  // slept long enough with the face on: blank the screen
      deepSleep(false);
      break;
    case ESP_SLEEP_WAKEUP_GPIO:  // touched awake
      waking = true;
      setMood(Mood::Surprised, lastTouch);
      break;
    default:
      setMood(Mood::Idle, lastTouch);
  }
}

void loop() {
  static bool wasDown = false;
  const uint32_t now = millis();

  const bool down = digitalRead(PIN_TOUCH) == HIGH;
  if (down && !wasDown) onTouch(now);
  if (down) lastTouch = now;  // a held pad keeps the cat awake
  wasDown = down;
  pollSerial(now);

  const uint32_t in = now - moodSince;
  switch (mood) {
    case Mood::Idle:
      if (now - lastTouch > SLEEP_AFTER_MS) {
        setMood(Mood::Sleepy, now);
        break;
      }
      if (now > nextBlink) {
        blinkUntil = now + 130;
        nextBlink = now + random(2500, 5500);
      }
      if (now > nextGlance) {
        glanceDx = random(2) ? 4 : -4;
        glanceUntil = now + 700;
        nextGlance = now + random(4000, 8000);
      }
      break;
    case Mood::Sleepy:
      if (in > SNOOZE_BEFORE_DEEP_SLEEP_MS) deepSleep(true);
      break;
    default:  // a reaction: play it out, then settle
      if (waking && in > WAKE_JOLT_MS) {
        waking = false;
        setMood(Mood::Happy, now);
      } else if (in > MOODS[int(mood)].ms) {
        lastTouch = now;  // the 15 s sleep timer starts after the reaction ends
        setMood(Mood::Idle, now);
      }
      break;
  }

  drawFace(millis());
  delay(15);
}
