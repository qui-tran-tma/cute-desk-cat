// Robo Cat: a desk cat with a round face.
// ESP32-C3 Super Mini + GC9A01 1.28" 240x240 round TFT + TTP223 touch under the head hatch
// + sound (passive piezo on GPIO1 for now, MAX98357A I2S amp later) + TP4056 / 1S LiPo
// (no battery sensing fitted). Wiring: include/pins.h (docs/robocat_schematic.html).
// Tuning: include/config.h.
//
// Layout:
//   src/main.cpp   gestures, mood timing, sleep / clock, setup mode on/off (this file)
//   src/face.cpp   moods: sounds, timing and the face for each
//   src/hw/        display (GC9A01: face canvas, clock, setup screen), audio, battery
//   src/net/       timesync (home Wi-Fi + NTP), portal (access point + web page). From the rover.
//
// Pat the head (taps closer than 0.45 s count as one gesture):
//   1 tap Happy, 2 taps Excited, 3 taps Zoomies then Dizzy, 4+ taps Grumpy,
//   hold 1 s Love (purrs while held, then Content), hold 10 s Wi-Fi setup on / off (a ring fills
//   round the edge from 4 s), tap while it naps: Startled.
//
// No touch for 30 s -> sleeping face for 15 s -> clock + date and deep sleep. The panel keeps the
// clock on screen while the chip sleeps (CS / RST held), and it wakes every minute to redraw it.
// On USB power it shows the clock but stays awake (no deep sleep), so flashing and the monitor work.
// The clock is a third as bright from 9 pm to 7 am; 8:30-9:00 it shows "Hello <OWNER_NAME>!" and a
// steaming coffee instead (times in config.h). It syncs internet time once a day over the home
// Wi-Fi; a pat wakes it.
//
// Wi-Fi setup: hold the head 10 s, join RoboCat (password in config.h), and the setup page opens
// (or browse to http://192.168.4.1). It sets the home Wi-Fi, time zone and 12/24 h, and has mood
// buttons. Closes with "Done" or another 10 s hold; after 2 min unused it closes and the cat naps.
//
// The TFT has no backlight pin, so in deep sleep the backlight still draws a few mA.

#include <Arduino.h>
#include <WiFi.h>
#include <esp_sleep.h>
#include <sys/time.h>

#include "app.h"
#include "config.h"
#include "face.h"
#include "hw/audio.h"
#include "hw/battery.h"
#include "hw/display.h"
#include "net/portal.h"
#include "net/timesync.h"
#include "pins.h"

static const Note SND_SETUP_ON[] = {{660, 660, 80, Wave::Sine, 70}, REST(20), {880, 880, 80, Wave::Sine, 70}, REST(20),
                                    {1320, 1320, 140, Wave::Sine, 70}, END};
static const Note SND_SETUP_OFF[] = {{1320, 1320, 80, Wave::Sine, 70}, REST(20), {880, 880, 80, Wave::Sine, 70}, REST(20),
                                     {660, 660, 140, Wave::Sine, 70}, END};
static const Note SND_OK[] = {{1047, 1047, 90, Wave::Sine, 70}, REST(20), {1568, 1568, 160, Wave::Sine, 70}, END};

// ================================================================ pet state
struct Pet {
  Mood mood = Mood::Idle;
  uint32_t since = 0, lastTouch = 0;
  float lookX = 0, lookY = 0, lookTX = 0, lookTY = 0;
  uint32_t nextLook = 0, blinkAt = 0, nextBlink = 2500;
  uint32_t clockAt = 0, syncTryAt = 0;  // awake clock: last redraw, last sync attempt
  int clockMin = -1;
} pet;

namespace app {
void setMood(Mood m) {
  pet.mood = m;
  pet.since = millis();
  const MoodDef& d = MOODS[(int)m];
  if (d.snd) audio::play(d.snd, d.loopSnd);
  else audio::stop();
}
Mood mood() { return pet.mood; }
void noteActivity() { pet.lastTouch = millis(); }
}  // namespace app

using app::setMood;

// ================================================================ setup mode on / off
static void openSetup() {
  portal::start();
  setMood(Mood::Idle);
  audio::play(SND_SETUP_ON);
}

static void closeSetup() {
  portal::stop();
  pet.lastTouch = millis();
  setMood(Mood::Idle);
  audio::play(SND_SETUP_OFF);
}

// ================================================================ touch gestures
struct Touch {
  bool down = false, swallow = false, holdFired = false, setupFired = false;
  uint32_t downAt = 0, upAt = 0, lastEdge = 0;
  uint8_t taps = 0;
  uint32_t held(uint32_t now) const { return down ? now - downAt : 0; }
} touch;

static bool touched() { return digitalRead(PIN_TOUCH) == HIGH; }  // TTP223 default: active high

static void onTaps(uint8_t n) {
  switch (n) {
    case 1: setMood(Mood::Happy); break;
    case 2: setMood(Mood::Excited); break;
    case 3: setMood(Mood::Zoomies); break;
    default: setMood(Mood::Grumpy); break;
  }
}

static void pollTouch(uint32_t now) {
  bool raw = touched();
  if (raw != touch.down && now - touch.lastEdge > 30) {
    touch.lastEdge = now;
    touch.down = raw;
    if (raw) {
      touch.downAt = now;
      touch.holdFired = touch.setupFired = touch.swallow = false;
      pet.lookTX = 0;  // look up at the hand
      pet.lookTY = -1;
      pet.nextLook = now + 800;
      if (pet.mood == Mood::Sleepy) {  // woken from a nap: this press is the surprise, not a tap
        setMood(Mood::Startled);
        touch.swallow = true;
        touch.taps = 0;
      } else if (pet.mood == Mood::Clock) {  // awake clock: this press wakes it
        setMood(Mood::Hello);
        touch.swallow = true;
        touch.taps = 0;
      }
    } else if (!touch.holdFired && !touch.swallow) {
      touch.taps++;
      touch.upAt = now;
    }
  }
  if (touch.down) {
    pet.lastTouch = now;
    uint32_t held = now - touch.downAt;
    if (!touch.holdFired && held > HOLD_MS) {
      touch.holdFired = true;
      touch.taps = 0;
      setMood(Mood::Love);
    }
    if (!touch.setupFired && held > SETUP_HOLD_MS) {
      touch.setupFired = true;
      if (portal::on()) {
        Serial.println("[setup] closed: 10 s hold");
        closeSetup();
      } else {
        openSetup();
      }
    }
  } else if (touch.taps && now - touch.upAt > TAP_GAP_MS) {
    pet.lastTouch = now;
    onTaps(touch.taps);
    touch.taps = 0;
  }
}

// ================================================================ drawing
static void drawChrome(uint32_t now) {  // battery icon and hold ring, over any screen
  drawBattery(CX, 212, now);
  drawHoldHint(touch.setupFired ? 0 : touch.held(now), portal::on());
}

static void drawPetFrame(uint32_t now) {
  if (now > pet.nextLook) {  // idle gaze
    pet.lookTX = random(-10, 11) / 10.0f;
    pet.lookTY = random(-6, 7) / 10.0f;
    pet.nextLook = now + random(1200, 4000);
  }
  pet.lookX += (pet.lookTX - pet.lookX) * 0.2f;
  pet.lookY += (pet.lookTY - pet.lookY) * 0.2f;

  float open = 1.0f;  // blink
  if (now > pet.nextBlink) {
    pet.blinkAt = now;
    pet.nextBlink = now + random(2500, 6000);
  }
  uint32_t b = now - pet.blinkAt;
  if (b < 160) open = fabsf(1.0f - b / 80.0f);

  if (pet.mood == Mood::Clock) return;  // drawn by updateMood()
  drawFace(Face{pet.mood, now, now - pet.since, pet.lookX, pet.lookY, open});
  drawChrome(now);
  displayPush();
}

static void drawSetupFrame(uint32_t now) {
  drawSetupInfo();
  drawChrome(now);
  displayPush();
}

// ================================================================ deep sleep
// us == 0: only a pat wakes it. keepScreen: hold the panel pins so the last frame stays up.
[[noreturn]] static void sleepFor(uint64_t us, bool keepScreen) {
  audio::end();
  if (keepScreen) displayHoldPins();
  else displaySleep();
  uint32_t t0 = millis();  // wait for the hand to leave the pad, or we wake straight back up
  while (touched() && millis() - t0 < 5000) delay(10);
  esp_deep_sleep_enable_gpio_wakeup(1ULL << PIN_TOUCH, ESP_GPIO_WAKEUP_GPIO_HIGH);
  if (us) esp_sleep_enable_timer_wakeup(us);
  Serial.flush();
  esp_deep_sleep_start();
  for (;;) {
  }
}

// Sleep until just after the next minute starts.
[[noreturn]] static void clockSleep() {
  uint64_t us = 0;
  if (ts::timeValid()) {
    struct timeval tv;
    gettimeofday(&tv, nullptr);
    us = (60 - tv.tv_sec % 60) * 1000000ULL - tv.tv_usec + 300000;
  } else if (ts::haveCreds()) {
    us = 15ULL * 60 * 1000000;  // no time yet: try the internet again in 15 min
  }
  sleepFor(us, true);
}

// Battery empty: "charge me", screen off, sleep. Checks again every 10 min (charging may have started).
[[noreturn]] static void flatSleep(bool show) {
  WiFi.mode(WIFI_OFF);
  if (show) {
    drawChargeMe();
    delay(2500);
  }
  sleepFor(10ULL * 60 * 1000000, false);
}

// From the sleeping face: show the clock and sleep.
[[noreturn]] static void enterClock() {
  audio::stop();
  WiFi.mode(WIFI_OFF);
  drawClock(false);
  clockSleep();
}

static bool wakeToClock = false;  // timer wake found USB power: stay up showing the clock

// Clock while awake (on USB): same screen, redrawn when the minute changes.
static void enterAwakeClock() {
  audio::stop();
  setMood(Mood::Clock);
  pet.clockMin = -1;
  pet.clockAt = 0;
}

// Timer wake: redraw the clock, sync if due, sleep again. Returns only if patted meanwhile.
static void clockWake() {
  delay(20);  // USB plug detection needs a few ms of frames
  if (battery.flat() && !onUsb()) flatSleep(false);
  drawClock(false);
  if (ts::syncDue()) {
    drawClock(true);
    ts::syncBlocking(touched);
    drawClock(false);
  }
  if (touched()) return;
  if (onUsb()) {
    wakeToClock = true;
    return;
  }
  clockSleep();
}

// ================================================================ mood timing
static void updateMood(uint32_t now) {
  uint32_t in = now - pet.since;
  uint32_t idle = now - pet.lastTouch;
  const MoodDef& d = MOODS[(int)pet.mood];
  switch (pet.mood) {
    case Mood::Idle:
      if (!portal::on() && idle > SLEEPY_AFTER_MS) setMood(Mood::Sleepy);
      break;
    case Mood::Sleepy:
      if (in > SLEEPY_MS) {
        if (portal::on()) setMood(Mood::Idle);
        else if (!ts::busy() && !touch.down) onUsb() ? enterAwakeClock() : enterClock();
      }
      break;
    case Mood::Clock: {
      if (!onUsb() && !ts::busy()) enterClock();  // unplugged: back to the minute-wake deep sleep
      time_t t = time(nullptr);
      int min = int(t / 60);
      uint32_t every = clockGreeting() ? 120 : 60000;  // morning greeting: keep the steam moving
      if (min != pet.clockMin || now - pet.clockAt > every) {
        pet.clockMin = min;
        pet.clockAt = now;
        drawClock(ts::busy());
      }
      // daily sync; with no time yet, retry every 15 min
      if (ts::syncDue() && (!pet.syncTryAt || ts::timeValid() || now - pet.syncTryAt > 15UL * 60 * 1000)) {
        pet.syncTryAt = now;
        ts::startSync();
      }
      break;
    }
    case Mood::Love:
      if (!touch.down && in > d.ms) setMood(d.next);
      break;
    default:
      if (in > d.ms) setMood(d.next);
      break;
  }
}

// ================================================================ setup / loop
void setup() {
  Serial.begin(115200);
  pinMode(PIN_TOUCH, INPUT);
  battery.begin();
  ts::begin();

  esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();
  bool timerWake = cause == ESP_SLEEP_WAKEUP_TIMER;
  if (!displayBegin(timerWake)) Serial.println("[display] no RAM for the canvas");
  if (timerWake) clockWake();  // returns only if patted during the minute wake, or on USB

  audio::begin();
  delay(20);  // USB plug detection needs a few ms of frames
  if (battery.flat() && !onUsb()) flatSleep(true);

  portal::begin();
  randomSeed(esp_random());
  uint32_t now = millis();
  pet.lastTouch = now;
  setMood(Mood::Hello);
  if (wakeToClock) enterAwakeClock();
  else if (touched()) {  // the pat that woke it is the hello, not a tap (holding on still counts)
    touch.down = touch.swallow = true;
    touch.downAt = touch.lastEdge = now;
  }
  if (ts::syncDue()) ts::startSync();  // power-on (time lost) or due: in the background
  Serial.printf(CAT_NAME " up (build " __DATE__ " " __TIME__ "), wake cause %d, time %s, free heap %u\n", (int)cause,
                ts::timeValid() ? "set" : "not set", ESP.getFreeHeap());
}

void loop() {
  uint32_t now = millis();
  if (portal::on()) {
    switch (portal::update(now, touch.down)) {
      case portal::Event::ClosedByPage: closeSetup(); break;
      case portal::Event::IdleTimeout:
        closeSetup();
        setMood(Mood::Sleepy);  // unused: straight to the nap, then the clock
        break;
      default: break;
    }
  }
  static ts::State lastState = ts::State::Idle;
  ts::update();
  if (ts::state() != lastState) {
    lastState = ts::state();
    if (portal::on() && lastState == ts::State::Ok) audio::play(SND_OK);
  }
  pollTouch(now);
  battery.update(now);
  if (battery.flat() && !onUsb()) flatSleep(true);
  updateMood(now);

  static uint32_t nextFrame = 0;
  if (now >= nextFrame) {
    bool setupScreen = portal::on() && pet.mood == Mood::Idle && !touch.down;
    nextFrame = now + (setupScreen ? 500 : FRAME_MS);  // setup text: 2 fps leaves the loop free for the web server
    if (setupScreen) drawSetupFrame(now);
    else drawPetFrame(now);
  }
  delay(1);
}
