// 1.3" 128x64 I2C OLED, and the screens every persona shares: clock, setup info, battery, hold bar.
#pragma once
#include <U8g2lib.h>

extern U8G2& oled;

void displayBegin();  // Wire on the OLED pins, 400 kHz. Does not touch the screen
void displayWakeKeep();  // timer wake: talk to the OLED without begin(), which would blank it

// Battery icon, 16 x 7 at x,y, with a bolt left of it when plugged in.
// animate: charging fill runs (face); off for the clock, which is drawn once a minute.
void drawBattery(int x, int y, uint32_t now, bool animate, bool withPercent);

// Progress bar while the head is held, towards Wi-Fi setup on/off. held: ms, 0 = not held.
void drawHoldHint(uint32_t held, bool setupOn);

// Setup-mode text: what to join, and the home sync state. Into the buffer, not sent.
void drawSetupInfo(const char* apSsid);

// Clock + date, a whole screen, sent. Slightly dim (a third of that at night) and nudged by a
// pixel or two each minute so the OLED does not burn in. 8:30-9:00 it greets OWNER_NAME instead.
void drawClock(bool syncing);

// True 8:30-9:00 (GREET_FROM..GREET_TO): drawClock() shows the coffee greeting, whose steam
// moves, so the awake clock redraws it often.
bool clockGreeting();

// Battery empty screen, sent.
void drawChargeMe();
