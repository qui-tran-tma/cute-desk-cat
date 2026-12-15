#include "hw/display.h"

#include <driver/gpio.h>
#include <time.h>

#include "hw/battery.h"
#include "net/timesync.h"

LGFX tft;
LGFX_Sprite canvas(&tft);

bool displayBegin(bool keep) {
  gpio_hold_dis((gpio_num_t)PIN_TFT_CS);
  gpio_hold_dis((gpio_num_t)PIN_TFT_RST);
  gpio_deep_sleep_hold_dis();
  if (keep) tft.init_without_reset();
  else tft.init();
  tft.setRotation(TFT_ROTATION);
  if (!keep) tft.fillScreen(TFT_BLACK);
  canvas.setColorDepth(16);
  if (!canvas.createSprite(SCR, SCR)) {  // 115 KB; fall back to 8-bit (58 KB)
    canvas.setColorDepth(8);
    if (!canvas.createSprite(SCR, SCR)) return false;
  }
  Serial.printf("[display] canvas %d-bit, free heap %u\n", canvas.getColorDepth(), ESP.getFreeHeap());
  return true;
}

void displayPush() { canvas.pushSprite(0, 0); }

void displaySleep() {
  tft.fillScreen(TFT_BLACK);
  tft.sleep();
}

void displayHoldPins() {
  pinMode(PIN_TFT_CS, OUTPUT);
  digitalWrite(PIN_TFT_CS, HIGH);
  pinMode(PIN_TFT_RST, OUTPUT);
  digitalWrite(PIN_TFT_RST, HIGH);
  gpio_hold_en((gpio_num_t)PIN_TFT_CS);
  gpio_hold_en((gpio_num_t)PIN_TFT_RST);
  gpio_deep_sleep_hold_en();
}

static void bolt(int x, int y, uint32_t col) {  // 8 x 14
  canvas.fillTriangle(x + 5, y, x, y + 8, x + 4, y + 8, col);
  canvas.fillTriangle(x + 4, y + 6, x + 8, y + 6, x + 3, y + 14, col);
}

void drawBattery(int cx, int y, uint32_t now) {
  if (!Battery::shown()) return;
  const uint32_t frame = 0x8890A8u, ok = 0x6EE06Eu, low = 0xFF4D4Du, charge = 0xFFD23Fu;
  int pct = battery.percent();
  bool plugged = battery.plugged();
  if (pct < 0 && !plugged) return;  // no battery, on USB
  int w = 28, h = 13, x = cx - w / 2;
  canvas.drawRoundRect(x, y, w, h, 3, frame);
  canvas.fillRect(x + w, y + 4, 2, h - 8, frame);
  int fill = pct < 0 ? 0 : (w - 4) * pct / 100;
  if (battery.charging()) fill = (w - 4) * int((now / 400) % 5) / 4;  // charging: fill runs
  if (fill > 0) canvas.fillRect(x + 2, y + 2, fill, h - 4, battery.low() ? low : ok);
  if (plugged) bolt(x - 12, y - 1, charge);
}

void drawChargeMe() {
  canvas.fillScreen(TFT_BLACK);
  const uint32_t red = 0xFF4D4Du, frame = 0xC0C6D6u;
  canvas.drawRoundRect(70, 90, 92, 46, 8, frame);
  canvas.drawRoundRect(71, 91, 90, 44, 7, frame);
  canvas.fillRect(162, 104, 6, 18, frame);
  canvas.fillRect(76, 96, 12, 34, red);
  canvas.setTextDatum(textdatum_t::top_center);
  canvas.setTextColor(frame);
  canvas.setFont(&fonts::FreeSansBold12pt7b);
  canvas.drawString("charge me", CX, 152);
  displayPush();
}

// ================================================================ setup mode
static const uint32_t C_BG = 0x141824u, C_TEXT = 0xE6E8F0u, C_DIM = 0x8A90A6u, C_ACCENT = 0xE8743Bu;
static const uint32_t C_OK = 0x8FE05Au, C_BAD = 0xFF6B6Bu, C_RING = 0x2A2F3Eu;

void drawHoldHint(uint32_t held, bool setupOn) {
  if (held < HOLD_HINT_MS) return;
  float p = min(1.0f, float(held - HOLD_HINT_MS) / float(SETUP_HOLD_MS - HOLD_HINT_MS));
  canvas.fillArc(CX, CY, 112, 119, 0, 360, C_RING);
  canvas.fillArc(CX, CY, 112, 119, -90, -90 + 360 * p, C_ACCENT);
  canvas.setFont(&fonts::FreeSans9pt7b);
  canvas.setTextDatum(textdatum_t::middle_center);
  canvas.setTextColor(C_ACCENT);
  canvas.drawString(setupOn ? "Wi-Fi off" : "Wi-Fi", CX, 194);
}

void drawSetupInfo() {
  canvas.fillScreen(C_BG);
  canvas.setTextDatum(textdatum_t::middle_center);
  canvas.setFont(&fonts::FreeSansBold12pt7b);
  canvas.setTextColor(C_ACCENT);
  canvas.drawString("Wi-Fi setup", CX, 52);
  canvas.setFont(&fonts::FreeSans9pt7b);
  canvas.setTextColor(C_TEXT);
  canvas.drawString("Join: " AP_SSID, CX, 88);
  canvas.drawString("Pass: " AP_PASS, CX, 112);
  canvas.drawString("Open 192.168.4.1", CX, 136);
  const char* st;
  uint32_t col = C_DIM;
  char buf[24];
  switch (ts::state()) {
    case ts::State::Connecting: st = "Home: connecting..."; break;
    case ts::State::Syncing: st = "Home: getting time"; break;
    case ts::State::Failed:
      st = "Home: failed";
      col = C_BAD;
      break;
    default:
      if (ts::everSynced()) {
        time_t t = time(nullptr);
        struct tm tm;
        localtime_r(&t, &tm);
        strftime(buf, sizeof(buf), "Time synced %H:%M", &tm);
        st = buf;
        col = C_OK;
      } else {
        st = ts::haveCreds() ? "Home: not synced" : "Home Wi-Fi: not set";
      }
  }
  canvas.setTextColor(col);
  canvas.drawString(st, CX, 172);
}

// ================================================================ clock
static bool s_night = false;
static uint32_t ink(uint32_t c) {  // a third as bright at night
  if (!s_night) return c;
  return (((c >> 16) & 255) / 3) << 16 | (((c >> 8) & 255) / 3) << 8 | (c & 255) / 3;
}

// Minutes after midnight, local time; -1 while the clock is not set.
static int minuteOfDay(struct tm* out) {
  if (!ts::timeValid()) return -1;
  time_t t = time(nullptr);
  localtime_r(&t, out);
  return out->tm_hour * 60 + out->tm_min;
}

// from..to in minutes after midnight; the window may wrap past midnight (21:00..07:00).
static bool inWindow(int m, int from, int to) {
  if (m < 0) return false;
  return from <= to ? (m >= from && m < to) : (m >= from || m < to);
}

static void formatTime(const struct tm& tm, char* hm, size_t n, char* ap) {
  int h = tm.tm_hour;
  ap[0] = 0;
  if (ts::h24()) {
    snprintf(hm, n, "%02d:%02d", h, tm.tm_min);
  } else {
    strcpy(ap, h < 12 ? "AM" : "PM");
    h %= 12;
    snprintf(hm, n, "%d:%02d", h ? h : 12, tm.tm_min);
  }
}

bool clockGreeting() {
  struct tm tm;
  return inWindow(minuteOfDay(&tm), GREET_FROM, GREET_TO);
}

// Steaming cup on a saucer, centred on cx; y = top of the steam. phase moves the steam.
static void coffeeCup(int cx, int y, uint32_t phase) {
  const uint32_t cup = ink(0xF2E6D8u), coffee = ink(0x6B3E1Eu), steam = ink(0x8A90A6u);
  for (int i = 0; i < 3; i++) {  // three wisps, each a sine that drifts upward
    int bx = cx - 16 + i * 16;
    float px = bx, py = y + 34;
    for (int sy = 34; sy >= 0; sy -= 2) {
      float a = (sy + phase + i * 7) * 0.28f;
      float x = bx + 4.0f * sinf(a);
      if ((sy / 2 + i * 3) % 9 < 7) canvas.drawWideLine(px, py, x, y + sy, 1.6f, steam);
      px = x;
      py = y + sy;
    }
  }
  int top = y + 42;
  canvas.fillArc(cx + 30, top + 22, 8, 13, -90, 90, cup);  // handle
  canvas.fillRoundRect(cx - 32, top, 64, 48, 12, cup);     // body
  canvas.fillEllipse(cx, top + 3, 28, 5, coffee);          // coffee surface
  canvas.fillRoundRect(cx - 48, top + 48, 96, 8, 4, cup);  // saucer
}

// 8:30-9:00: cup and greeting in place of the big clock, the time small underneath.
static void drawGreeting(const struct tm& tm, bool syncing) {
  coffeeCup(CX, 26, millis() / 120);
  canvas.setTextDatum(textdatum_t::middle_center);
  canvas.setFont(&fonts::FreeSansBold12pt7b);
  canvas.setTextColor(ink(C_TEXT));
  canvas.drawString("Hello " OWNER_NAME "!", CX, 152);
  char hm[8], ap[3], line[32];
  formatTime(tm, hm, sizeof(hm), ap);
  snprintf(line, sizeof(line), "Coffee time  %s%s%s", hm, ap[0] ? " " : "", ap);
  canvas.setFont(&fonts::FreeSans9pt7b);
  canvas.setTextColor(ink(C_DIM));
  canvas.drawString(line, CX, 180);
  if (syncing) canvas.drawString("sync...", CX, 204);
}

void drawClock(bool syncing) {
  struct tm tm;
  int mod = minuteOfDay(&tm);
  s_night = inWindow(mod, NIGHT_FROM, NIGHT_TO);
  canvas.fillScreen(TFT_BLACK);
  if (inWindow(mod, GREET_FROM, GREET_TO)) {
    drawGreeting(tm, syncing);
    displayPush();
    return;
  }
  char hm[8], ap[3] = "", date[24];
  int dx = 0, dy = 0;
  if (mod >= 0) {
    dx = tm.tm_min % 5 - 2;
    dy = (tm.tm_min / 5) % 3 - 1;
    formatTime(tm, hm, sizeof(hm), ap);
    strftime(date, sizeof(date), "%a %d %b %Y", &tm);
  } else {
    strcpy(hm, "--:--");
    strcpy(date, "Hold head 10 s: Wi-Fi");
  }
  // sleeping cat eyes above the time
  const uint32_t lid = ink(0x8FE05Au);
  canvas.fillArc(CX - 30 + dx, 54 + dy, 11, 15, 20, 160, lid);
  canvas.fillArc(CX + 30 + dx, 54 + dy, 11, 15, 20, 160, lid);
  canvas.fillTriangle(CX - 6 + dx, 70 + dy, CX + 6 + dx, 70 + dy, CX + dx, 76 + dy, ink(0xFF8FA8u));

  canvas.setTextDatum(textdatum_t::middle_center);
  canvas.setFont(&fonts::Font7);  // 7-segment digits, 48 px
  canvas.setTextColor(ink(C_TEXT));
  int w = canvas.textWidth(hm), apw = ap[0] ? 26 : 0;
  int x = CX - apw / 2 + dx;
  canvas.drawString(hm, x, 122 + dy);
  canvas.setFont(&fonts::FreeSans9pt7b);
  canvas.setTextColor(ink(C_DIM));
  if (ap[0]) {
    canvas.setTextDatum(textdatum_t::bottom_left);
    canvas.drawString(ap, x + w / 2 + 4, 146 + dy);
    canvas.setTextDatum(textdatum_t::middle_center);
  }
  canvas.drawString(date, CX + dx, 168 + dy);
  if (syncing) canvas.drawString("sync...", CX, 196);
  drawBattery(CX, 212, 0);
  displayPush();
}
