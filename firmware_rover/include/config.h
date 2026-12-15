// Rover tuning, shared by every persona. Pins are in pins.h.
#pragma once
#include <stdint.h>

// ---- behaviour timing ----
static const uint32_t SLEEPY_AFTER_MS = 30000;   // no touch this long -> sleeping face
static const uint32_t SLEEPY_MS = 15000;         // sleeping face this long -> clock + deep sleep
static const uint32_t TAP_GAP_MS = 450;          // taps closer than this are one gesture (1, 2, 3, 4+ taps)
static const uint32_t HOLD_MS = 1000;            // press longer than this = hold (love)
static const uint32_t HOLD_HINT_MS = 4000;       // still holding: show the Wi-Fi setup progress bar
static const uint32_t SETUP_HOLD_MS = 10000;     // hold this long -> Wi-Fi setup on / off
static const uint32_t PORTAL_IDLE_MS = 2UL * 60 * 1000;  // setup mode: no use for this long -> Wi-Fi off, rover goes to sleep
                                                         // counts only while no phone is joined to the AP
static const uint32_t FIDGET_MIN_MS = 8000, FIDGET_MAX_MS = 20000;  // idle look-around

// ---- motors ----
// The motors face each other, so one is mirrored and its speed is reversed here.
// If the rover drives backward, flip both; if it spins when it should go straight, flip one.
static const bool INVERT_LEFT = false;
static const bool INVERT_RIGHT = true;
static const int TRIM = 0;               // + slows the left side, - the right (drives straight)
static const int MIN_PWM = 70;           // N20s stall below this; 1..255 is mapped above it
static const int RAMP_PER_MS = 2;        // speed change per millisecond
static const uint16_t SPIN_MS = 900;     // about one full turn at speed 220: tune on your desk. Zoomies turn this, then back
static const uint32_t REMOTE_TIMEOUT_MS = 400;

// ---- battery (needs PIN_VBAT) ----
static const float VBAT_LOW = 3.50f;     // icon blinks, moves are gentler
static const float VBAT_CUTOFF = 3.30f;  // deep sleep, screen off

// ---- clock ----
static const uint8_t CLOCK_CONTRAST = 40;           // OLED contrast while showing the clock (0-255), less burn-in
static const uint8_t CLOCK_CONTRAST_NIGHT = CLOCK_CONTRAST / 3;  // night (below): a third as bright
static const uint16_t NIGHT_FROM = 21 * 60, NIGHT_TO = 7 * 60;  // minutes after midnight: 9 pm to 7 am
static const uint16_t GREET_FROM = 8 * 60 + 30, GREET_TO = 9 * 60;  // 8:30 to 9:00: "Hello" + coffee instead of the clock
#define OWNER_NAME "Qui"                                          // who the morning greeting is for
static const uint32_t SYNC_EVERY_S = 24UL * 3600;   // NTP sync once a day
static const uint32_t SYNC_RETRY_S = 3600;          // after a failed sync, try again in an hour
static const uint32_t SYNC_TIMEOUT_MS = 20000;      // connect + NTP, per attempt
#define NTP_SERVER_1 "pool.ntp.org"
#define NTP_SERVER_2 "time.google.com"
#define DEFAULT_TZ "AEST-10AEDT,M10.1.0,M4.1.0/3"   // Melbourne / Sydney. Changeable on the setup page

// ---- setup access point (hold the head 10 s) ----
// The network name comes from the persona (src/persona/*.cpp): KittenRover, PuppyRover, WallERover.
#define AP_PASS "testpass"  // 8+ characters
