#include "persona/face_kit.h"

void heart(int cx, int cy, int s) {
  int r = s / 2;
  oled.drawDisc(cx - r, cy - r / 2, r);
  oled.drawDisc(cx + r, cy - r / 2, r);
  oled.drawTriangle(cx - 2 * r - 1, cy - r / 4, cx + 2 * r + 1, cy - r / 4, cx, cy + s + 2);
}

void arc(int cx, int cy, int r, int a0, int a1, int w) {
  for (int a = a0; a <= a1; a += 6) {
    float t = radians(a);
    oled.drawDisc(cx + int(r * cosf(t)), cy + int(r * sinf(t)), w);
  }
}

void spiral(int cx, int cy, float rot) {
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

void chevron(int cx, int cy, int dir) {
  for (int d = -1; d <= 1; d++) {
    oled.drawLine(cx - 8 * dir, cy - 9 + d, cx + 8 * dir, cy + d);
    oled.drawLine(cx + 8 * dir, cy + d, cx - 8 * dir, cy + 9 + d);
  }
}

void zzz(int x, int y, uint32_t now) {
  oled.setFont(u8g2_font_6x10_tr);
  int ph = (now / 600) % 3;
  for (int i = 0; i <= ph; i++) oled.drawStr(x + i * 7, y - i * 7, "z");
}

void bang(int x, int y) {
  oled.drawBox(x, y, 3, 12);
  oled.drawBox(x, y + 15, 3, 3);
}
