// Wall-E style robot: two binocular eye housings on a neck, camera lenses, no mouth.
// Talks in beeps and boops.
//   Happy      lenses show ^ ^, housings bob, beep-boop,  wiggle left-right
//   Excited    big bright lenses, bouncing, arpeggio,    bounce forward-back twice
//   Zoomies    > < in the lenses, rising whee,            spin round and back, then Dizzy
//   Grumpy     housings tilt in, tiny pupils, bzzt,       shake, back off and return
//   Love       hearts in the lenses, warm hum while held, slow sway; let go -> Content
//   Startled   housings jump up, tiny pupils, "whoa",     hop back
//   Hello      lenses power up from the centre, boot chime
//   Sleepy     shutters nearly shut, power-down sweep
#include "persona/face_kit.h"
#include "persona/persona.h"

// ---------------------------------------------------------------- sounds
static const Glide SND_BEEP_BOOP[] = {{880, 880, 70}, {0, 0, 40}, {660, 660, 70}, {0, 0, 40}, {990, 1320, 140}, {0, 0, 0}};
static const Glide SND_ARP[] = {{523, 523, 60}, {659, 659, 60}, {784, 784, 60}, {1047, 1047, 60},
                                {0, 0, 40},     {1047, 1568, 160}, {0, 0, 0}};
static const Glide SND_WHEE[] = {{400, 1800, 700}, {1800, 1500, 150}, {0, 0, 0}};
static const Glide SND_WOBBLE[] = {{1000, 400, 200}, {400, 800, 150}, {800, 300, 300}, {0, 0, 0}};
static const Glide SND_BZZT[] = {{180, 170, 70}, {0, 0, 30}, {180, 170, 70}, {0, 0, 30},
                                 {180, 170, 70}, {0, 0, 80}, {300, 120, 400}, {0, 0, 0}};
static const Glide SND_HUM[] = {{420, 470, 220}, {470, 420, 220}, {0, 0, 160}, {0, 0, 0}};
static const Glide SND_WHOA[] = {{500, 1500, 120}, {1500, 1100, 160}, {0, 0, 0}};
static const Glide SND_BOOT[] = {{392, 392, 80}, {0, 0, 20}, {523, 523, 80}, {0, 0, 20},
                                 {784, 784, 80}, {0, 0, 40}, {600, 1200, 250}, {0, 0, 0}};
static const Glide SND_POWER_DOWN[] = {{1200, 200, 700}, {0, 0, 0}};

// ---------------------------------------------------------------- moves
static const Step MOVE_CREEP[] = {{110, 110, 250}, {0, 0, 700}, {-110, -110, 250}, {0, 0, 0}};  // curious peek

// ---------------------------------------------------------------- moods
static const MoodDef MOODS[] = {
    /* Idle     */ {nullptr, false, nullptr, 0, Mood::Idle},
    /* Happy    */ {SND_BEEP_BOOP, false, MOVE_WIGGLE, 2500, Mood::Idle},
    /* Excited  */ {SND_ARP, false, MOVE_BOUNCE, 2200, Mood::Idle},
    /* Zoomies  */ {SND_WHEE, false, MOVE_SPIN, MOVE_SPIN_MS + 300, Mood::Dizzy},
    /* Dizzy    */ {SND_WOBBLE, false, MOVE_WOBBLE, 1800, Mood::Idle},
    /* Grumpy   */ {SND_BZZT, false, MOVE_GRUMPY, 2400, Mood::Idle},
    /* Love     */ {SND_HUM, true, MOVE_SWAY, 2500, Mood::Content},
    /* Content  */ {nullptr, false, nullptr, 2000, Mood::Idle},
    /* Startled */ {SND_WHOA, false, MOVE_HOP_BACK, 1200, Mood::Happy},
    /* Hello    */ {SND_BOOT, false, MOVE_NOD, 1500, Mood::Idle},
    /* Sleepy   */ {SND_POWER_DOWN, false, nullptr, SLEEPY_MS, Mood::Idle},
    /* Clock    */ {nullptr, false, nullptr, 0, Mood::Idle},
};
PERSONA_CHECK_MOODS(MOODS);

static const Fidget FIDGETS[] = {{MOVE_LOOK_L, -1}, {MOVE_LOOK_R, 1}, {MOVE_NOD, 0}, {MOVE_CREEP, 0}};

// ---------------------------------------------------------------- face (128 x 64)
static const int EYE_LX = 38, EYE_RX = 90, EYE_Y = 28;
static const int HOUSE_W = 34, HOUSE_H = 28, LENS_R = 11;

// Neck and the bar joining the housings. dy: housings raised (-) or lowered (+).
static void neck(int dy) {
  oled.drawBox(EYE_LX + HOUSE_W / 2 - 1, EYE_Y + 4 + dy, EYE_RX - EYE_LX - HOUSE_W + 2, 5);
  oled.drawBox(61, EYE_Y + 14, 7, 50 - EYE_Y);
  oled.drawDisc(64, EYE_Y + 14 + min(dy, 0), 4);
  oled.setDrawColor(0);
  oled.drawDisc(64, EYE_Y + 14 + min(dy, 0), 1);  // hinge pin
  oled.setDrawColor(1);
}

// Housing with its lens hole. tilt: how much the top corner is cut, side: +1 outer, -1 inner.
// shut: 0..1, the shutter comes down from the top.
static void housing(int cx, int cy, int dir, int tilt, int side, float shut, int lensR = LENS_R) {
  int x0 = cx - HOUSE_W / 2, x1 = cx + HOUSE_W / 2, top = cy - HOUSE_H / 2;
  oled.drawRBox(x0, top, HOUSE_W, HOUSE_H, 7);
  oled.setDrawColor(0);
  oled.drawDisc(cx, cy, lensR);
  if (tilt) {  // dir: +1 left eye (outer edge is left), -1 right eye
    bool cutLeft = (side > 0) == (dir > 0);
    if (cutLeft) oled.drawTriangle(x0 - 1, top - 1, x1 + 1, top - 1, x0 - 1, top + tilt);
    else oled.drawTriangle(x0 - 1, top - 1, x1 + 1, top - 1, x1 + 1, top + tilt);
  }
  if (shut > 0) oled.drawBox(x0 - 1, top - 1, HOUSE_W + 2, int((HOUSE_H + 2) * shut));
  oled.setDrawColor(1);
  if (shut > 0.05f) oled.drawHLine(x0 + 3, top - 1 + int((HOUSE_H + 2) * shut), HOUSE_W - 6);  // shutter edge
}

// What shows inside a lens (all white on the black glass).
static void pupil(int cx, int cy, float lx, float ly, int r) {
  oled.drawCircle(cx, cy, LENS_R - 3);  // iris ring
  int px = cx + int(lx * 3), py = cy + int(ly * 3);
  oled.drawDisc(px, py, r);
  oled.setDrawColor(0);
  oled.drawPixel(px - 1, py - 1);  // glint
  oled.setDrawColor(1);
}

static void pair(int dy, int tilt, int side, float shut, int lensR = LENS_R) {
  housing(EYE_LX, EYE_Y + dy, 1, tilt, side, shut, lensR);
  housing(EYE_RX, EYE_Y + dy, -1, tilt, side, shut, lensR);
  neck(dy);
}

static void drawFace(const Face& f) {
  const uint32_t now = f.now;
  const float shutBlink = 1.0f - f.open;
  switch (f.mood) {
    case Mood::Idle:
      pair(0, 5, 1, shutBlink);  // outer corners droop a little: curious
      if (f.open > 0.3f) {
        pupil(EYE_LX, EYE_Y, f.lookX, f.lookY, 3);
        pupil(EYE_RX, EYE_Y, f.lookX, f.lookY, 3);
      }
      break;
    case Mood::Happy: {
      int bob = -3 + int(2 * sinf(now / 90.0f));
      pair(bob, 0, 1, 0);
      arc(EYE_LX, EYE_Y + bob + 6, 7, 200, 340, 1);
      arc(EYE_RX, EYE_Y + bob + 6, 7, 200, 340, 1);
      break;
    }
    case Mood::Excited: {
      int bob = int(3 * sinf(now / 60.0f));
      pair(bob, 0, 1, 0);
      for (int x : {EYE_LX, EYE_RX}) {
        oled.drawDisc(x + int(f.lookX * 2), EYE_Y + bob + int(f.lookY * 2), 6);
        oled.setDrawColor(0);
        oled.drawDisc(x - 2, EYE_Y + bob - 2, 2);
        oled.setDrawColor(1);
        oled.drawPixel(x + 7, EYE_Y + bob - 6);  // sparkles in the glass
        oled.drawPixel(x - 7, EYE_Y + bob + 6);
      }
      break;
    }
    case Mood::Zoomies:
      pair(0, 0, 1, 0, LENS_R + 1);
      chevron(EYE_LX, EYE_Y, 1);
      chevron(EYE_RX, EYE_Y, -1);
      break;
    case Mood::Dizzy:
      pair(2, 0, 1, 0, LENS_R + 2);
      spiral(EYE_LX, EYE_Y + 2, now / 80.0f);
      spiral(EYE_RX, EYE_Y + 2, now / 80.0f);
      break;
    case Mood::Grumpy: {
      int dx = f.in < 900 ? ((now / 40) % 2 ? 2 : -2) : 0;  // shaking
      housing(EYE_LX + dx, EYE_Y + 2, 1, 14, -1, 0);       // inner corners cut: frown
      housing(EYE_RX + dx, EYE_Y + 2, -1, 14, -1, 0);
      neck(2);
      pupil(EYE_LX + dx, EYE_Y + 4, 0, 0.3f, 2);
      pupil(EYE_RX + dx, EYE_Y + 4, 0, 0.3f, 2);
      break;
    }
    case Mood::Love: {
      int s = 6 + int(sinf(now / 120.0f) + 0.5f);
      pair(-2, 0, 1, 0);
      heart(EYE_LX, EYE_Y - 3, s);
      heart(EYE_RX, EYE_Y - 3, s);
      break;
    }
    case Mood::Content:
      pair(-2, 0, 1, 0);
      arc(EYE_LX, EYE_Y + 4, 7, 200, 340, 1);
      arc(EYE_RX, EYE_Y + 4, 7, 200, 340, 1);
      heart(64, 10 - int(f.in / 250), 4);  // a little heart floats up
      break;
    case Mood::Startled:
      pair(-5, 0, 1, 0);
      oled.drawDisc(EYE_LX, EYE_Y - 5, 1);
      oled.drawDisc(EYE_RX, EYE_Y - 5, 1);
      oled.drawCircle(EYE_LX, EYE_Y - 5, LENS_R - 3);
      oled.drawCircle(EYE_RX, EYE_Y - 5, LENS_R - 3);
      bang(4, 6);
      break;
    case Mood::Hello: {
      float o = min(1.0f, f.in / 700.0f);  // lenses power up from the centre
      pair(0, 5, 1, max(shutBlink, 1.0f - o));
      if (o > 0.3f) {
        int r = max(1, int(3 * o));
        pupil(EYE_LX, EYE_Y, 0, 0, r);
        pupil(EYE_RX, EYE_Y, 0, 0, r);
      }
      break;
    }
    case Mood::Sleepy:
      pair(3 + int(sinf(now / 700.0f) + 0.5f), 7, 1, 0.6f);  // breathing
      zzz(108, 40, now);
      break;
    default: break;
  }
}

const Persona PERSONA = {"Wall-E Rover", "WallERover", MOODS, FIDGETS, sizeof(FIDGETS) / sizeof(FIDGETS[0]), drawFace};
