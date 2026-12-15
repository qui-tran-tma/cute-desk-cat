// Sound on a passive piezo / small speaker on PIN_BUZZER: LEDC square wave, updated every 1 ms by a
// task. Same Note sequences as the I2S synth. A square wave cannot do noise, so:
//   Noise  random jumps between 2.6 and 3.8 kHz (hiss)
//   Purr   a low 180 Hz buzz switched on and off f times a second
// Volume is the PWM duty (50 % = loudest).
#include "config.h"
#include "hw/audio.h"
#include "pins.h"

#if PIN_BUZZER >= 0

namespace audio {

static const uint8_t CH = 0;
static const uint8_t RES = 10;  // duty 0..1023, 512 = 50 %

static TaskHandle_t task = nullptr;
static const Note* volatile pendSeq = nullptr;
static volatile bool pendLoop = false;
static volatile uint32_t pendGen = 0;
static volatile bool busy = false;

static uint32_t curF = 0, curDuty = 0;

static void out(uint32_t f, uint32_t duty) {
  if (f < 20 || duty == 0) {
    f = 0;
    duty = 0;
  }
  if (f && f != curF) {
    ledcChangeFrequency(CH, f, RES);
    curF = f;
  }
  if (duty != curDuty) {
    ledcWrite(CH, duty);
    curDuty = duty;
  }
}

static void piezoTask(void*) {
  const Note* seq = nullptr;
  bool loopSeq = false;
  uint32_t seenGen = 0, idx = 0, t0 = 0;
  for (;;) {
    vTaskDelay(1);
    uint32_t now = millis();
    if (seenGen != pendGen) {
      seenGen = pendGen;
      seq = pendSeq;
      loopSeq = pendLoop;
      idx = 0;
      t0 = now;
    }
    if (!seq) {
      out(0, 0);
      busy = false;
      continue;
    }
    const Note& n = seq[idx];
    if (n.ms == 0) {
      if (loopSeq && idx) {
        idx = 0;
        t0 = now;
      } else {
        seq = nullptr;
      }
      continue;
    }
    uint32_t el = now - t0;
    if (el >= n.ms) {
      idx++;
      t0 = now;
      continue;
    }
    uint32_t f = n.f0 + int32_t(n.f1 - n.f0) * int32_t(el) / int32_t(n.ms);
    uint32_t duty = (512u * n.vol * VOLUME) / 10000;
    switch (n.wave) {
      case Wave::Noise:
        if (el % 3 == 0) f = random(2600, 3800);
        else f = curF;
        break;
      case Wave::Purr: {
        uint32_t period = 1000 / max<uint32_t>(f, 1);
        f = 180;
        if (el % period > period / 2) duty = 0;
        break;
      }
      default: break;
    }
    out(f, duty);
  }
}

void begin() {
  ledcSetup(CH, 1000, RES);
  ledcAttachPin(PIN_BUZZER, CH);
  ledcWrite(CH, 0);
  curF = 1000;
  xTaskCreate(piezoTask, "piezo", 2048, nullptr, 5, &task);
}

void play(const Note* s, bool loop) {
  pendSeq = s;
  pendLoop = loop;
  busy = s != nullptr;
  pendGen = pendGen + 1;
}

void stop() { play(nullptr); }

bool playing() { return busy; }

void end() {
  if (!task) return;
  stop();
  delay(10);
  vTaskSuspend(task);
  ledcWrite(CH, 0);
  ledcDetachPin(PIN_BUZZER);
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);
}

}  // namespace audio
#endif  // PIN_BUZZER >= 0
