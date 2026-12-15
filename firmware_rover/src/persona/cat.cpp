// Kitten: slit-pupil eyes, little "w" mouth. Meows, trills, hisses and purrs.
//   Happy      ^ ^ eyes, meow,          wiggle left-right
//   Excited    big sparkly eyes, trill,  bounce forward-back twice
//   Zoomies    > < eyes, "whee",         spin round and back, then Dizzy (spiral eyes, wobble)
//   Grumpy     angry lids, hiss + growl, shake, back off and return
//   Love       heart eyes, purr while held, slow sway; let go -> Content
//   Startled   wide eyes, chirp, hop back
#include "persona/face_kit.h"
#include "persona/persona.h"

// ---------------------------------------------------------------- sounds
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

// ---------------------------------------------------------------- moods
static const MoodDef MOODS[] = {
    /* Idle     */ {nullptr, false, nullptr, 0, Mood::Idle},
    /* Happy    */ {SND_MEOW, false, MOVE_WIGGLE, 2500, Mood::Idle},
    /* Excited  */ {SND_TRILL, false, MOVE_BOUNCE, 2200, Mood::Idle},
    /* Zoomies  */ {SND_WHEE, false, MOVE_SPIN, MOVE_SPIN_MS + 300, Mood::Dizzy},
    /* Dizzy    */ {SND_WOBBLE, false, MOVE_WOBBLE, 1800, Mood::Idle},
    /* Grumpy   */ {SND_HISS, false, MOVE_GRUMPY, 2400, Mood::Idle},
    /* Love     */ {SND_PURR, true, MOVE_SWAY, 2500, Mood::Content},
    /* Content  */ {nullptr, false, nullptr, 2000, Mood::Idle},
    /* Startled */ {SND_CHIRP, false, MOVE_HOP_BACK, 1200, Mood::Happy},
    /* Hello    */ {SND_HELLO, false, MOVE_NOD, 1500, Mood::Idle},
    /* Sleepy   */ {SND_YAWN, false, nullptr, SLEEPY_MS, Mood::Idle},
    /* Clock    */ {nullptr, false, nullptr, 0, Mood::Idle},
};
PERSONA_CHECK_MOODS(MOODS);

static const Fidget FIDGETS[] = {{MOVE_LOOK_L, -1}, {MOVE_LOOK_R, 1}, {MOVE_NOD, 0}};

// ---------------------------------------------------------------- face (128 x 64)
static const int EYE_LX = 38, EYE_RX = 90, EYE_Y = 26;
static const int EYE_W = 30, EYE_H = 30, EYE_R = 9;
static const int MOUTH_Y = 52;

// cat eye: rounded box with a vertical slit pupil; open 0..1
static void eyeOpen(int cx, int cy, float open, float lx, float ly, int pupilW) {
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

static void eyeHappy(int cx, int cy) { arc(cx, cy + 10, 13, 200, 340, 2); }  // ^
static void eyeClosed(int cx, int cy) { arc(cx, cy - 4, 13, 20, 160, 1); }   // u

static void eyeBig(int cx, int cy, float lx, float ly) {  // round, huge pupil, two sparkles
  oled.drawDisc(cx, cy, 14);
  oled.setDrawColor(0);
  oled.drawDisc(cx + int(lx * 3), cy + int(ly * 3), 9);
  oled.setDrawColor(1);
  oled.drawDisc(cx - 3, cy - 4, 3);
  oled.drawDisc(cx + 4, cy + 3, 1);
}

// open eye with a lid slanting down towards the nose
static void eyeAngry(int cx, int cy, int inner) {  // inner: +1 the nose is to the right, -1 to the left
  eyeOpen(cx, cy, 1.0f, 0, 0.3f, 6);
  oled.setDrawColor(0);
  int x0 = cx - EYE_W / 2 - 1, x1 = cx + EYE_W / 2 + 1, top = cy - EYE_H / 2 - 1;
  if (inner > 0) oled.drawTriangle(x0, top, x1 + 1, top, x1 + 1, top + 14);
  else oled.drawTriangle(x0 - 1, top, x1, top, x0 - 1, top + 14);
  oled.setDrawColor(1);
}

static void mouthCat(int dy) {  // little "w"
  oled.drawCircle(60, MOUTH_Y + dy, 4, U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT);
  oled.drawCircle(68, MOUTH_Y + dy, 4, U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT);
  oled.drawTriangle(61, MOUTH_Y - 4 + dy, 67, MOUTH_Y - 4 + dy, 64, MOUTH_Y - 1 + dy);  // nose
}

static void mouthOpen() {
  oled.drawTriangle(61, MOUTH_Y - 6, 67, MOUTH_Y - 6, 64, MOUTH_Y - 3);
  oled.drawDisc(64, MOUTH_Y + 1, 5, U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT);
}

static void mouthWavy() {
  for (int i = 0; i < 4; i++) oled.drawLine(56 + i * 4, MOUTH_Y - (i % 2) * 2, 60 + i * 4, MOUTH_Y - ((i + 1) % 2) * 2);
}

static void mouthFrown() {
  oled.drawTriangle(61, MOUTH_Y - 6, 67, MOUTH_Y - 6, 64, MOUTH_Y - 3);
  oled.drawCircle(64, MOUTH_Y + 3, 5, U8G2_DRAW_UPPER_LEFT | U8G2_DRAW_UPPER_RIGHT);
}

static void drawFace(const Face& f) {
  const uint32_t now = f.now;
  switch (f.mood) {
    case Mood::Idle:
      eyeOpen(EYE_LX, EYE_Y, f.open, f.lookX, f.lookY, 8);
      eyeOpen(EYE_RX, EYE_Y, f.open, f.lookX, f.lookY, 8);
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
      eyeBig(EYE_LX, EYE_Y + bob, f.lookX, f.lookY);
      eyeBig(EYE_RX, EYE_Y + bob, f.lookX, f.lookY);
      mouthOpen();
      break;
    }
    case Mood::Zoomies:
      chevron(EYE_LX, EYE_Y, 1);
      chevron(EYE_RX, EYE_Y, -1);
      mouthOpen();
      break;
    case Mood::Dizzy:
      spiral(EYE_LX, EYE_Y, now / 80.0f);
      spiral(EYE_RX, EYE_Y, now / 80.0f);
      mouthWavy();
      break;
    case Mood::Grumpy: {
      int dx = f.in < 900 ? ((now / 40) % 2 ? 2 : -2) : 0;  // shaking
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
      heart(64, 12 - int(f.in / 250), 4);  // a little heart floats up
      break;
    case Mood::Startled:
      oled.drawDisc(EYE_LX, EYE_Y, 14);
      oled.drawDisc(EYE_RX, EYE_Y, 14);
      oled.setDrawColor(0);
      oled.drawDisc(EYE_LX, EYE_Y, 3);
      oled.drawDisc(EYE_RX, EYE_Y, 3);
      oled.setDrawColor(1);
      oled.drawCircle(64, MOUTH_Y + 2, 4);
      bang(4, 6);
      break;
    case Mood::Hello: {
      float o = min(1.0f, f.in / 700.0f);  // eyes open slowly
      eyeOpen(EYE_LX, EYE_Y, min(f.open, o), 0, 0, 8);
      eyeOpen(EYE_RX, EYE_Y, min(f.open, o), 0, 0, 8);
      mouthCat(0);
      break;
    }
    case Mood::Sleepy:
      eyeClosed(EYE_LX, EYE_Y + 6);
      eyeClosed(EYE_RX, EYE_Y + 6);
      mouthCat(int(sinf(now / 700.0f) + 0.5f));  // breathing
      zzz(100, 30, now);
      break;
    default: break;
  }
}

const Persona PERSONA = {"Kitten Rover", "KittenRover", MOODS, FIDGETS, sizeof(FIDGETS) / sizeof(FIDGETS[0]), drawFace};
