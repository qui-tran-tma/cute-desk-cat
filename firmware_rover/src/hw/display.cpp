#include "hw/display.h"

#include <Wire.h>
#include <time.h>

#include "config.h"
#include "hw/battery.h"
#include "net/timesync.h"
#include "pins.h"

// No I2C pins in the constructor: displayBegin() starts Wire on the right pins first. Giving U8g2
// the pins too makes it switch them to plain GPIO outputs, which kills the already-running bus.
#ifdef OLED_SSD1306
static U8G2_SSD1306_128X64_NONAME_F_HW_I2C dev(U8G2_R0, U8X8_PIN_NONE);
#else
static U8G2_SH1106_128X64_NONAME_F_HW_I2C dev(U8G2_R0, U8X8_PIN_NONE);
#endif
U8G2& oled = dev;

void displayBegin() {
  Wire.begin(PIN_OLED_SDA, PIN_OLED_SCL);
  oled.setBusClock(400000);
}

void displayWakeKeep() { oled.setI2CAddress(0x3C * 2); }  // normally set by begin()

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

void drawHoldHint(uint32_t held, bool setupOn) {
  if (held < HOLD_HINT_MS) return;
  int w = int((held - HOLD_HINT_MS) * 100 / (SETUP_HOLD_MS - HOLD_HINT_MS));
  oled.setDrawColor(0);
  oled.drawBox(0, 57, 128, 7);
  oled.setDrawColor(1);
  oled.setFont(u8g2_font_4x6_tr);
  oled.drawStr(0, 63, setupOn ? "WiFi off" : "WiFi");
  oled.drawFrame(26, 58, 102, 6);
  oled.drawBox(27, 59, min(100, w), 4);
}

void drawSetupInfo(const char* apSsid) {
  char join[40];
  oled.setFont(u8g2_font_6x10_tr);
  oled.drawStr(0, 8, "Wi-Fi setup");
  snprintf(join, sizeof(join), "Join: %s", apSsid);
  oled.drawStr(0, 20, join);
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

// Steaming cup on a saucer, about 40 x 52 at x,y (top of the steam). phase moves the steam.
static void coffeeCup(int x, int y, uint32_t phase) {
  for (int i = 0; i < 3; i++) {  // three wisps, each a sine that drifts upward
    int bx = x + 10 + i * 7;
    for (int sy = 0; sy < 18; sy++) {
      float a = (sy + phase + i * 5) * 0.55f;
      int sx = bx + int(lroundf(2.0f * sinf(a)));
      if ((sy + i) % 9 < 7) oled.drawPixel(sx, y + sy);  // gaps so it reads as steam, not wire
    }
  }
  int cy = y + 22;
  oled.drawBox(x + 4, cy, 28, 4);           // rim
  oled.drawRBox(x + 5, cy + 2, 26, 22, 5);  // body
  oled.setDrawColor(0);
  oled.drawHLine(x + 7, cy + 1, 22);        // coffee line under the rim
  oled.setDrawColor(1);
  oled.drawCircle(x + 31, cy + 10, 6, U8G2_DRAW_UPPER_RIGHT | U8G2_DRAW_LOWER_RIGHT);  // handle
  oled.drawCircle(x + 31, cy + 10, 5, U8G2_DRAW_UPPER_RIGHT | U8G2_DRAW_LOWER_RIGHT);
  oled.drawRBox(x, cy + 25, 40, 3, 1);      // saucer
}

// 8:30-9:00: cup and greeting in place of the big clock, the time small underneath.
static void drawGreeting(const struct tm& tm) {
  coffeeCup(2, 6, millis() / 120);
  const int tx = 48;
  oled.setFont(u8g2_font_helvB10_tr);
  oled.drawStr(tx, 22, "Hello");
  oled.drawStr(tx, 36, OWNER_NAME "!");
  oled.setFont(u8g2_font_6x10_tr);
  oled.drawStr(tx, 48, "Coffee time");
  char hm[8], ap[3], line[16];
  formatTime(tm, hm, sizeof(hm), ap);
  snprintf(line, sizeof(line), "%s%s%s", hm, ap[0] ? " " : "", ap);
  oled.drawStr(tx, 61, line);
}

void drawClock(bool syncing) {
  struct tm tm;
  int mod = minuteOfDay(&tm);
  oled.setPowerSave(0);
  oled.setContrast(inWindow(mod, NIGHT_FROM, NIGHT_TO) ? CLOCK_CONTRAST_NIGHT : CLOCK_CONTRAST);
  oled.clearBuffer();
  if (inWindow(mod, GREET_FROM, GREET_TO)) {
    drawGreeting(tm);
    if (syncing) {  // top left is the steam
      oled.setFont(u8g2_font_4x6_tr);
      oled.drawStr(48, 6, "sync");
    }
    drawBattery(110, 0, 0, false, true);
    oled.sendBuffer();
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

void drawChargeMe() {
  oled.setPowerSave(0);
  oled.clearBuffer();
  oled.drawFrame(34, 14, 54, 26);
  oled.drawBox(88, 22, 5, 10);
  oled.setFont(u8g2_font_6x10_tr);
  oled.drawStr(37, 56, "charge me");
  oled.sendBuffer();
}
