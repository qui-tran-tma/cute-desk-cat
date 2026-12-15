// Drawing pieces several personas use. 128 x 64, white on black; draw colour left at 1.
#pragma once
#include <Arduino.h>

#include "hw/display.h"

void heart(int cx, int cy, int s);
// thick arc made of small discs; a0..a1 in degrees, 0 = +x, 90 = down (screen)
void arc(int cx, int cy, int r, int a0, int a1, int w);
void spiral(int cx, int cy, float rot);
void chevron(int cx, int cy, int dir);  // dir 1: ">", -1: "<"
void zzz(int x, int y, uint32_t now);   // sleeping z's rising from x,y
void bang(int x, int y);                // "!" 3 px wide, 18 tall
