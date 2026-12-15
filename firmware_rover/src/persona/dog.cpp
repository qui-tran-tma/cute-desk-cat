// Puppy: round eyes, floppy ears, big nose, tongue out when happy. Woofs, yips, growls and pants.
//   Happy      ^ ^ eyes, tongue, ears bob, woof woof,  quick wag (wiggle)
//   Excited    big sparkly eyes, tongue, yip-yip-yip,   bounce forward-back twice
//   Zoomies    > < eyes, tongue flapping, rising yip,  spin one way then back, then Dizzy
//   Grumpy     brows down, teeth, ears flat, growl + bark, shake, back off and return
//   Love       heart eyes, tongue, pants while held,    slow sway; let go -> Content
//   Startled   wide eyes, ears up, yelp,                hop back
#include "persona/face_kit.h"
#include "persona/persona.h"

// ---------------------------------------------------------------- sounds
static const Glide SND_WOOF[] = {{300, 520, 40}, {520, 260, 120}, {0, 0, 110},
                                 {320, 540, 40}, {540, 280, 130}, {0, 0, 0}};
static const Glide SND_YIP[] = {{900, 1500, 50}, {0, 0, 70}, {950, 1600, 50}, {0, 0, 70},
                                {1000, 1700, 60}, {0, 0, 0}};
static const Glide SND_ZOOM[] = {{600, 1800, 500}, {1800, 1400, 150}, {0, 0, 80}, {1400, 1900, 120}, {0, 0, 0}};
static const Glide SND_WOBBLE[] = {{800, 500, 150}, {500, 800, 150}, {800, 400, 200},
                                   {400, 600, 150}, {600, 250, 300}, {0, 0, 0}};
static const Glide SND_GROWL[] = {  // low wavering rumble, then one bark
    {140, 120, 70}, {120, 150, 70}, {150, 115, 70}, {115, 145, 70}, {145, 120, 70},
    {120, 150, 70}, {150, 115, 70}, {0, 0, 80},     {320, 560, 45}, {560, 250, 150}, {0, 0, 0}};
static const Glide SND_PANT[] = {{1500, 1250, 45}, {0, 0, 80}, {1300, 1550, 45}, {0, 0, 160}, {0, 0, 0}};
static const Glide SND_YELP[] = {{1400, 2200, 60}, {2200, 1000, 140}, {0, 0, 0}};
static const Glide SND_ARF[] = {{500, 820, 60}, {820, 600, 90}, {0, 0, 0}};
static const Glide SND_WHINE[] = {{900, 1300, 300}, {1300, 700, 450}, {0, 0, 0}};

// ---------------------------------------------------------------- moves
// Ends where it started: the left/right times cancel out.
static const Step MOVE_WAG[] = {{-140, 140, 60},  {140, -140, 120}, {-140, 140, 120}, {140, -140, 120},
                                {-140, 140, 120}, {140, -140, 120}, {-140, 140, 60},  {0, 0, 0}};

// ---------------------------------------------------------------- moods
static const MoodDef MOODS[] = {
    /* Idle     */ {nullptr, false, nullptr, 0, Mood::Idle},
    /* Happy    */ {SND_WOOF, false, MOVE_WAG, 2500, Mood::Idle},
    /* Excited  */ {SND_YIP, false, MOVE_BOUNCE, 2200, Mood::Idle},
    /* Zoomies  */ {SND_ZOOM, false, MOVE_SPIN, MOVE_SPIN_MS + 300, Mood::Dizzy},
    /* Dizzy    */ {SND_WOBBLE, false, MOVE_WOBBLE, 1800, Mood::Idle},
    /* Grumpy   */ {SND_GROWL, false, MOVE_GRUMPY, 2400, Mood::Idle},
    /* Love     */ {SND_PANT, true, MOVE_SWAY, 2500, Mood::Content},
    /* Content  */ {nullptr, false, nullptr, 2000, Mood::Idle},
    /* Startled */ {SND_YELP, false, MOVE_HOP_BACK, 1200, Mood::Happy},
    /* Hello    */ {SND_ARF, false, MOVE_WAG, 1500, Mood::Idle},
    /* Sleepy   */ {SND_WHINE, false, nullptr, SLEEPY_MS, Mood::Idle},
    /* Clock    */ {nullptr, false, nullptr, 0, Mood::Idle},
};
PERSONA_CHECK_MOODS(MOODS);

static const Fidget FIDGETS[] = {{MOVE_LOOK_L, -1}, {MOVE_LOOK_R, 1}, {MOVE_NOD, 0}, {MOVE_WAG, 0}};

// ---------------------------------------------------------------- face (128 x 64)
static const int EYE_LX = 42, EYE_RX = 86, EYE_Y = 24, EYE_R = 11;
static const int NOSE_Y = 40;

// Floppy ears down the sides. lift: - up, + droop. h: length (shorter = flattened back).
static void ears(int lift, int h = 30) {
  int y = 12 + lift;
  oled.drawRBox(1, y, 12, h, 6);
  oled.drawRBox(115, y, 12, h, 6);
}

// round puppy eye; open 0..1 squashes it from top and bottom
static void eye(int cx, int cy, float open, float lx, float ly, int pupilR = 7) {
  int ry = max(1, int(EYE_R * open));
  oled.drawFilledEllipse(cx, cy, EYE_R, ry);
  if (open > 0.3f) {
    oled.setDrawColor(0);
    int px = cx + int(lx * 4), py = cy + int(ly * 3);
    oled.drawDisc(px, py, min(pupilR, ry - 2));
    oled.setDrawColor(1);
    oled.drawDisc(px - 2, py - 3, 2);  // sparkle
  }
}

static void eyeHappy(int cx, int cy) { arc(cx, cy + 8, 11, 200, 340, 2); }  // ^
static void eyeClosed(int cx, int cy) { arc(cx, cy - 4, 11, 20, 160, 1); }  // u

static void eyeBig(int cx, int cy, float lx, float ly) {
  oled.drawDisc(cx, cy, 13);
  oled.setDrawColor(0);
  oled.drawDisc(cx + int(lx * 3), cy + int(ly * 3), 9);
  oled.setDrawColor(1);
  oled.drawDisc(cx - 3, cy - 4, 3);
  oled.drawDisc(cx + 4, cy + 3, 1);
}

// brow slanting down towards the nose. inner: +1 the nose is to the right, -1 to the left
static void browAngry(int cx, int cy, int inner) {
  for (int d = 0; d < 3; d++) oled.drawLine(cx - 11 * inner, cy - 17 + d, cx + 9 * inner, cy - 10 + d);
}

static void nose(int dy = 0) {
  oled.drawFilledEllipse(64, NOSE_Y + dy, 7, 4);
  oled.setDrawColor(0);
  oled.drawDisc(61, NOSE_Y - 1 + dy, 1);  // shine
  oled.setDrawColor(1);
}

static void mouth(int dy = 0) {  // line down from the nose, then a soft "w"
  oled.drawVLine(64, NOSE_Y + 4 + dy, 3);
  oled.drawCircle(58, NOSE_Y + 6 + dy, 6, U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT);
  oled.drawCircle(70, NOSE_Y + 6 + dy, 6, U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT);
}

static void tongue(int len) {  // hangs from the middle of the mouth
  len = max(len, 5);
  oled.drawRBox(59, NOSE_Y + 9, 11, len, min(4, (len - 1) / 2));  // U8g2 needs h > 2 r
  oled.setDrawColor(0);
  oled.drawVLine(64, NOSE_Y + 11, len - 4);
  oled.setDrawColor(1);
}

static void teeth() {  // grumpy: flat lip with a zig-zag
  oled.drawHLine(52, NOSE_Y + 9, 25);
  for (int i = 0; i < 6; i++) oled.drawLine(53 + i * 4, NOSE_Y + 9, 55 + i * 4, NOSE_Y + 12);
}

static void drawFace(const Face& f) {
  const uint32_t now = f.now;
  switch (f.mood) {
    case Mood::Idle:
      ears(0);
      eye(EYE_LX, EYE_Y, f.open, f.lookX, f.lookY);
      eye(EYE_RX, EYE_Y, f.open, f.lookX, f.lookY);
      nose();
      mouth();
      break;
    case Mood::Happy: {
      int bob = int(2 * sinf(now / 90.0f));
      ears(bob);
      eyeHappy(EYE_LX, EYE_Y + bob);
      eyeHappy(EYE_RX, EYE_Y + bob);
      nose();
      mouth();
      tongue(10);
      break;
    }
    case Mood::Excited: {
      int bob = int(3 * sinf(now / 60.0f));
      ears(-bob);
      eyeBig(EYE_LX, EYE_Y + bob, f.lookX, f.lookY);
      eyeBig(EYE_RX, EYE_Y + bob, f.lookX, f.lookY);
      nose();
      mouth();
      tongue(11);
      break;
    }
    case Mood::Zoomies: {
      int flap = (now / 70) % 2 ? 3 : -3;  // ears and tongue flapping in the wind
      ears(flap);
      chevron(EYE_LX, EYE_Y, 1);
      chevron(EYE_RX, EYE_Y, -1);
      nose();
      mouth();
      tongue(9 + flap);
      break;
    }
    case Mood::Dizzy:
      ears(3);
      spiral(EYE_LX, EYE_Y, now / 80.0f);
      spiral(EYE_RX, EYE_Y, now / 80.0f);
      nose();
      mouth();
      tongue(8);
      break;
    case Mood::Grumpy: {
      int dx = f.in < 900 ? ((now / 40) % 2 ? 2 : -2) : 0;  // shaking
      ears(10, 18);                                          // flat back
      eye(EYE_LX + dx, EYE_Y + 2, 0.75f, 0, 0.3f, 5);
      eye(EYE_RX + dx, EYE_Y + 2, 0.75f, 0, 0.3f, 5);
      oled.setDrawColor(0);  // brows cut into the eyes a little
      oled.drawBox(EYE_LX + dx - 12, EYE_Y - 12, 25, 4);
      oled.drawBox(EYE_RX + dx - 12, EYE_Y - 12, 25, 4);
      oled.setDrawColor(1);
      browAngry(EYE_LX + dx, EYE_Y, 1);
      browAngry(EYE_RX + dx, EYE_Y, -1);
      nose(dx);
      teeth();
      break;
    }
    case Mood::Love: {
      int s = 9 + int(2 * sinf(now / 120.0f));
      ears(2);
      heart(EYE_LX, EYE_Y, s);
      heart(EYE_RX, EYE_Y, s);
      nose();
      mouth();
      tongue(9 + int(2 * sinf(now / 100.0f)));  // panting
      break;
    }
    case Mood::Content:
      ears(2);
      eyeHappy(EYE_LX, EYE_Y);
      eyeHappy(EYE_RX, EYE_Y);
      nose();
      mouth();
      tongue(7);
      heart(64, 10 - int(f.in / 250), 4);  // a little heart floats up
      break;
    case Mood::Startled:
      ears(-6);
      oled.drawDisc(EYE_LX, EYE_Y, 13);
      oled.drawDisc(EYE_RX, EYE_Y, 13);
      oled.setDrawColor(0);
      oled.drawDisc(EYE_LX, EYE_Y, 3);
      oled.drawDisc(EYE_RX, EYE_Y, 3);
      oled.setDrawColor(1);
      nose();
      oled.drawCircle(64, NOSE_Y + 11, 4);
      bang(20, 4);
      break;
    case Mood::Hello: {
      float o = min(1.0f, f.in / 700.0f);  // eyes open slowly
      ears(int(4 * (1 - o)));
      eye(EYE_LX, EYE_Y, min(f.open, o), 0, 0);
      eye(EYE_RX, EYE_Y, min(f.open, o), 0, 0);
      nose();
      mouth();
      break;
    }
    case Mood::Sleepy: {
      int breath = int(sinf(now / 700.0f) + 0.5f);
      ears(6);
      eyeClosed(EYE_LX, EYE_Y + 6);
      eyeClosed(EYE_RX, EYE_Y + 6);
      nose(breath);
      mouth(breath);
      zzz(94, 48, now);
      break;
    }
    default: break;
  }
}

const Persona PERSONA = {"Puppy Rover", "PuppyRover", MOODS, FIDGETS, sizeof(FIDGETS) / sizeof(FIDGETS[0]), drawFace};
