// Robo Cat tuning. Pins are in pins.h.
#pragma once
#include <stdint.h>

// ---- behaviour timing ----
static const uint32_t SLEEPY_AFTER_MS = 30000;  // no touch this long -> sleeping face
static const uint32_t SLEEPY_MS = 15000;        // sleeping face this long -> clock + deep sleep (on USB: clock, awake)
static const uint32_t TAP_GAP_MS = 450;         // taps closer than this are one gesture (1, 2, 3, 4+ taps)
static const uint32_t HOLD_MS = 1000;           // press longer than this = hold (love)
static const uint32_t HOLD_HINT_MS = 4000;      // still holding: a ring fills round the screen edge
static const uint32_t SETUP_HOLD_MS = 10000;    // hold this long -> Wi-Fi setup on / off
static const uint32_t PORTAL_IDLE_MS = 2UL * 60 * 1000;  // setup mode: no use for this long -> Wi-Fi off, cat goes to sleep
                                                         // counts only while no phone is joined to the AP
static const uint32_t FRAME_MS = 33;            // face redraw interval

// ---- display ----
// 40 MHz is safe. The TFT is on the FSPI IOMUX pins, so 80 MHz often works too (smoother).
static const uint32_t TFT_SPI_HZ = 40000000;
// Screen turn, in 90-degree steps clockwise (0-3). 1 = upright as the TFT is mounted in the head.
static const uint8_t TFT_ROTATION = 1;

// ---- sound ----
static const uint32_t AUDIO_RATE = 22050;  // Hz
static const uint8_t VOLUME = 60;          // 0-100, master volume. MAX98357A GAIN n.c. = 9 dB. Piezo: PWM duty, 100 = loudest

// ---- battery ----
static const float VBAT_LOW = 3.50f;     // icon turns red
static const float VBAT_CUTOFF = 3.30f;  // "charge me", then deep sleep

// ---- clock ----
// The TFT has no backlight pin, so "dim" means darker colours.
static const uint16_t NIGHT_FROM = 21 * 60, NIGHT_TO = 7 * 60;      // minutes after midnight: 9 pm to 7 am, a third as bright
static const uint16_t GREET_FROM = 8 * 60 + 30, GREET_TO = 9 * 60;  // 8:30 to 9:00: "Hello" + coffee instead of the clock
#define OWNER_NAME "Qui"                                          // who the morning greeting is for
static const uint32_t SYNC_EVERY_S = 24UL * 3600;   // NTP sync once a day
static const uint32_t SYNC_RETRY_S = 3600;          // after a failed sync, try again in an hour
static const uint32_t SYNC_TIMEOUT_MS = 20000;      // connect + NTP, per attempt
#define NTP_SERVER_1 "pool.ntp.org"
#define NTP_SERVER_2 "time.google.com"
#define DEFAULT_TZ "AEST-10AEDT,M10.1.0,M4.1.0/3"   // Melbourne / Sydney. Changeable on the setup page

// ---- setup access point (hold the head 10 s) ----
#define CAT_NAME "Robo Cat"  // serial log, setup page title
#define AP_SSID "RoboCat"
#define AP_PASS "testpass"   // 8+ characters
