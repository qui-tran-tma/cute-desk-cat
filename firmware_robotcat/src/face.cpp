// Robo Cat face, 240 x 240 round. Slit-pupil green eyes, pink nose, "w" mouth, whiskers.
// No ears on screen: the head shell has real ones.
//   Happy      ^ ^ eyes, blush, meow
//   Excited    big sparkly eyes, trill
//   Zoomies    > < eyes, "whee", then Dizzy (spinning spirals, wobble)
//   Grumpy     amber eyes, angry lids, hiss + growl
//   Love       heart eyes, blush, purr while held; let go -> Content
//   Startled   wide eyes, tiny pupils, "!", chirp
#include "face.h"

#include "hw/display.h"

// ---------------------------------------------------------------- sounds
static const Note SND_MEOW[] = {{600, 920, 120, Wave::Voice, 80}, {920, 480, 320, Wave::Voice, 80}, END};
static const Note SND_TRILL[] = {{800, 1200, 70, Wave::Voice, 70},  REST(25), {900, 1400, 70, Wave::Voice, 70}, REST(80),
                                 {800, 1200, 70, Wave::Voice, 70},  REST(25), {900, 1500, 100, Wave::Voice, 70}, END};
static const Note SND_WHEE[] = {{500, 1600, 600, Wave::Voice, 70}, {1600, 1200, 150, Wave::Voice, 70}, END};
static const Note SND_WOBBLE[] = {{900, 600, 150, Wave::Tri, 70}, {600, 900, 150, Wave::Tri, 70}, {900, 500, 200, Wave::Tri, 70},
                                  {500, 700, 150, Wave::Tri, 70}, {700, 300, 300, Wave::Tri, 70}, END};
static const Note SND_HISS[] = {{0, 0, 550, Wave::Noise, 45}, REST(60), {42, 34, 450, Wave::Purr, 100}, END};
static const Note SND_PURR[] = {{26, 24, 900, Wave::Purr, 90}, {24, 26, 900, Wave::Purr, 70}, END};
static const Note SND_CHIRP[] = {{1300, 2000, 70, Wave::Voice, 70}, REST(40), {1500, 2200, 70, Wave::Voice, 70}, END};
static const Note SND_HELLO[] = {{880, 1320, 90, Wave::Voice, 60}, REST(30), {1320, 1760, 90, Wave::Voice, 60}, END};
static const Note SND_YAWN[] = {{700, 380, 600, Wave::Voice, 50}, END};

// ---------------------------------------------------------------- moods
const MoodDef MOODS[(int)Mood::COUNT] = {
    /* Idle     */ {nullptr, false, 0, Mood::Idle},
    /* Happy    */ {SND_MEOW, false, 2500, Mood::Idle},
    /* Excited  */ {SND_TRILL, false, 2200, Mood::Idle},
    /* Zoomies  */ {SND_WHEE, false, 1200, Mood::Dizzy},
    /* Dizzy    */ {SND_WOBBLE, false, 1800, Mood::Idle},
    /* Grumpy   */ {SND_HISS, false, 2400, Mood::Idle},
    /* Love     */ {SND_PURR, true, 2500, Mood::Content},
    /* Content  */ {nullptr, false, 2000, Mood::Idle},
    /* Startled */ {SND_CHIRP, false, 1200, Mood::Happy},
    /* Hello    */ {SND_HELLO, false, 1500, Mood::Idle},
    /* Sleepy   */ {SND_YAWN, false, SLEEPY_MS, Mood::Idle},
    /* Clock    */ {nullptr, false, 0, Mood::Idle},
};

// ---------------------------------------------------------------- palette (RGB888)
static const uint32_t BG = 0x141824u;
static const uint32_t IRIS = 0x8FE05Au, IRIS_MAD = 0xFFB02Eu, PUPIL = 0x08090Cu, SHINE = 0xFFFFFFu;
static const uint32_t LINE = 0xE6E8F0u, WHISKER = 0x8A90A6u, NOSE = 0xFF8FA8u, MOUTH = 0x8A1F3Au;
static const uint32_t BLUSH = 0xC2476Au, HEART = 0xFF3B5Cu;

// ---------------------------------------------------------------- geometry
static const int EYE_LX = 76, EYE_RX = 164, EYE_Y = 104;
static const int EYE_W = 33, EYE_H = 38;  // iris half-width / half-height
static const int NOSE_Y = 150;

// ---------------------------------------------------------------- pieces
static void whiskers() {
  for (int s = -1; s <= 1; s += 2) {
    int x0 = CX + s * 58, x1 = CX + s * 104;
    canvas.drawWideLine(x0, NOSE_Y - 2, x1, NOSE_Y - 14, 1.2f, WHISKER);
    canvas.drawWideLine(x0, NOSE_Y + 6, x1, NOSE_Y + 8, 1.2f, WHISKER);
    canvas.drawWideLine(x0, NOSE_Y + 14, x1 - s * 6, NOSE_Y + 32, 1.2f, WHISKER);
  }
}

static void blush() {
  canvas.fillEllipse(CX - 70, NOSE_Y - 4, 16, 9, BLUSH);
  canvas.fillEllipse(CX + 70, NOSE_Y - 4, 16, 9, BLUSH);
}

// cat eye: iris with a vertical slit pupil; the lid comes down from the top. open 0..1
static void eyeOpen(int cx, int cy, float open, float lx, float ly, int pupilW, uint32_t iris = IRIS) {
  if (open < 0.12f) {  // shut: a line
    canvas.fillRoundRect(cx - 28, cy + EYE_H - 10, 56, 6, 3, LINE);
    return;
  }
  int top = cy + EYE_H - int(2 * EYE_H * open);
  canvas.setClipRect(cx - EYE_W - 2, top, 2 * EYE_W + 4, cy + EYE_H - top + 2);
  canvas.fillEllipse(cx, cy, EYE_W, EYE_H, iris);
  int px = cx + int(lx * 9), py = cy + int(ly * 6);
  canvas.fillEllipse(px, py, pupilW, EYE_H - 10, PUPIL);
  canvas.fillCircle(px - 12, py - 14, 7, SHINE);
  canvas.fillCircle(px + 9, py + 12, 3, SHINE);
  canvas.clearClipRect();
}

static void eyeHappy(int cx, int cy) { canvas.fillArc(cx, cy + 18, 24, 31, 200, 340, LINE); }  // ^
static void eyeClosed(int cx, int cy) { canvas.fillArc(cx, cy - 4, 24, 30, 20, 160, LINE); }   // u

static void eyeBig(int cx, int cy, float lx, float ly) {  // round, huge pupil, two sparkles
  canvas.fillCircle(cx, cy, 40, IRIS);
  int px = cx + int(lx * 4), py = cy + int(ly * 4);
  canvas.fillCircle(px, py, 27, PUPIL);
  canvas.fillCircle(px - 10, py - 11, 10, SHINE);
  canvas.fillCircle(px + 12, py + 10, 4, SHINE);
}

// open amber eye with a lid slanting down towards the nose. inner +1: nose to the right
static void eyeAngry(int cx, int cy, int inner) {
  eyeOpen(cx, cy, 1.0f, 0, 0.4f, 6, IRIS_MAD);
  int x0 = cx - EYE_W - 3, x1 = cx + EYE_W + 3, top = cy - EYE_H - 3;
  if (inner > 0) canvas.fillTriangle(x0, top, x1, top, x1, top + 36, BG);
  else canvas.fillTriangle(x0, top, x1, top, x0, top + 36, BG);
}

static void chevron(int cx, int cy, int dir) {  // dir 1: ">", -1: "<"
  canvas.drawWideLine(cx - 16 * dir, cy - 20, cx + 16 * dir, cy, 5, LINE);
  canvas.drawWideLine(cx + 16 * dir, cy, cx - 16 * dir, cy + 20, 5, LINE);
}

static void spiral(int cx, int cy, float rot) {
  float px = cx, py = cy;
  for (int i = 1; i <= 40; i++) {
    float a = rot + i * 0.42f, r = i * 0.85f;
    float x = cx + r * cosf(a), y = cy + r * sinf(a);
    canvas.drawWideLine(px, py, x, y, 2.5f, LINE);
    px = x;
    py = y;
  }
}

static void heart(int cx, int cy, int s, uint32_t col = HEART) {
  int r = s * 55 / 100;
  canvas.fillCircle(cx - s / 2, cy - s * 3 / 10, r, col);
  canvas.fillCircle(cx + s / 2, cy - s * 3 / 10, r, col);
  canvas.fillTriangle(cx - s - 1, cy - s / 10, cx + s + 1, cy - s / 10, cx, cy + s, col);
}

static void nose(int dy = 0) {
  canvas.fillTriangle(CX - 11, NOSE_Y - 5 + dy, CX + 11, NOSE_Y - 5 + dy, CX, NOSE_Y + 6 + dy, NOSE);
  canvas.fillCircle(CX, NOSE_Y - 4 + dy, 4, NOSE);  // soften the top
}

static void mouthCat(int dy = 0) {  // little "w"
  nose(dy);
  canvas.fillArc(CX - 10, NOSE_Y + 7 + dy, 8, 11, 0, 180, LINE);
  canvas.fillArc(CX + 10, NOSE_Y + 7 + dy, 8, 11, 0, 180, LINE);
}

static void mouthOpen() {
  nose();
  canvas.fillArc(CX, NOSE_Y + 10, 0, 15, 0, 180, MOUTH);
  canvas.fillArc(CX, NOSE_Y + 19, 0, 7, 0, 180, NOSE);  // tongue
}

static void mouthWavy() {
  nose();
  for (int i = 0; i < 4; i++)
    canvas.drawWideLine(CX - 20 + i * 10, NOSE_Y + 18 - (i % 2) * 6, CX - 10 + i * 10, NOSE_Y + 18 - ((i + 1) % 2) * 6, 2,
                        LINE);
}

static void mouthFrown() {
  nose();
  canvas.fillArc(CX, NOSE_Y + 28, 10, 13, 200, 340, LINE);
}

static void mouthO() {
  nose();
  canvas.fillArc(CX, NOSE_Y + 20, 6, 9, 0, 360, LINE);
}

static void bang(int x, int y) {  // "!"
  canvas.fillRoundRect(x - 4, y, 9, 32, 4, LINE);
  canvas.fillCircle(x, y + 42, 5, LINE);
}

static void zzz(int x, int y, uint32_t now) {
  canvas.setFont(&fonts::FreeSansBold12pt7b);
  canvas.setTextDatum(textdatum_t::middle_center);
  for (int i = 0; i < 3; i++) {
    int ph = int((now / 40 + i * 25) % 75);  // each z rises and fades out
    canvas.setTextColor(ph < 55 ? LINE : WHISKER);
    canvas.setTextSize(0.6f + i * 0.25f);
    canvas.drawString("z", x + i * 14 + ph / 8, y - ph);
  }
  canvas.setTextSize(1);
}

// ---------------------------------------------------------------- frame
void drawFace(const Face& f) {
  const uint32_t now = f.now;
  canvas.fillScreen(BG);

  switch (f.mood) {
    case Mood::Happy: case Mood::Excited: case Mood::Love: case Mood::Content: blush(); break;
    default: break;
  }
  whiskers();

  switch (f.mood) {
    case Mood::Idle:
      eyeOpen(EYE_LX, EYE_Y, f.open, f.lookX, f.lookY, 8);
      eyeOpen(EYE_RX, EYE_Y, f.open, f.lookX, f.lookY, 8);
      mouthCat();
      break;
    case Mood::Happy: {
      int bob = int(3 * sinf(now / 90.0f));
      eyeHappy(EYE_LX, EYE_Y + bob);
      eyeHappy(EYE_RX, EYE_Y + bob);
      mouthOpen();
      break;
    }
    case Mood::Excited: {
      int bob = int(4 * sinf(now / 60.0f));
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
      int dx = f.in < 900 ? ((now / 40) % 2 ? 3 : -3) : 0;  // shaking
      eyeAngry(EYE_LX + dx, EYE_Y, 1);
      eyeAngry(EYE_RX + dx, EYE_Y, -1);
      mouthFrown();
      break;
    }
    case Mood::Love: {
      int s = 26 + int(4 * sinf(now / 120.0f));
      heart(EYE_LX, EYE_Y, s);
      heart(EYE_RX, EYE_Y, s);
      mouthCat();
      break;
    }
    case Mood::Content:
      eyeHappy(EYE_LX, EYE_Y);
      eyeHappy(EYE_RX, EYE_Y);
      mouthCat();
      heart(CX, 56 - int(f.in / 60), 10);  // a little heart floats up
      break;
    case Mood::Startled:
      canvas.fillCircle(EYE_LX, EYE_Y, 38, IRIS);
      canvas.fillCircle(EYE_RX, EYE_Y, 38, IRIS);
      canvas.fillCircle(EYE_LX, EYE_Y, 7, PUPIL);
      canvas.fillCircle(EYE_RX, EYE_Y, 7, PUPIL);
      mouthO();
      bang(CX, 26);
      break;
    case Mood::Hello: {
      float o = min(1.0f, f.in / 700.0f);  // eyes open slowly
      eyeOpen(EYE_LX, EYE_Y, min(f.open, o), 0, 0, 8);
      eyeOpen(EYE_RX, EYE_Y, min(f.open, o), 0, 0, 8);
      mouthCat();
      break;
    }
    case Mood::Sleepy:
      eyeClosed(EYE_LX, EYE_Y + 10);
      eyeClosed(EYE_RX, EYE_Y + 10);
      mouthCat(int(2 * sinf(now / 700.0f) + 1));  // breathing
      zzz(180, 70, now);
      break;
    default: break;
  }
}
