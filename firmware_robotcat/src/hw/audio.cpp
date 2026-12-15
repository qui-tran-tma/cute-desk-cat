// Fixed-point synth: the C3 has no FPU, so the per-sample path is integer only.
#include "hw/audio.h"

#include "config.h"
#include "pins.h"

#if PIN_BUZZER < 0  // else src/hw/audio_piezo.cpp
#include <driver/i2s.h>

namespace audio {

static const i2s_port_t PORT = I2S_NUM_0;
static const int FRAMES = 256;
static const uint32_t K_INC = uint32_t(4294967296.0 / AUDIO_RATE);  // phase step per Hz

static int16_t SINE[256];
static TaskHandle_t task = nullptr;

// set by play()/stop(), picked up by the task
static const Note* volatile pendSeq = nullptr;
static volatile bool pendLoop = false;
static volatile uint32_t pendGen = 0;
static volatile bool busy = false;

// task-side state
static const Note* seq = nullptr;
static bool loopSeq = false;
static uint32_t seenGen = 0, idx = 0, t = 0, phase = 0, rng = 0x12345678;
static int32_t lp = 0;

static inline int32_t sine(uint32_t p) { return SINE[p >> 24]; }

static inline int32_t noise() {
  rng ^= rng << 13;
  rng ^= rng >> 17;
  rng ^= rng << 5;
  return int16_t(rng);
}

static int16_t sample() {
  if (seenGen != pendGen) {
    seenGen = pendGen;
    seq = pendSeq;
    loopSeq = pendLoop;
    idx = t = 0;
  }
  if (!seq) {
    busy = false;
    return 0;
  }
  const Note& n = seq[idx];
  if (n.ms == 0) {
    if (loopSeq && idx) idx = t = 0;
    else seq = nullptr;
    return 0;
  }
  uint32_t len = uint32_t(n.ms) * AUDIO_RATE / 1000;
  if (t >= len) {
    idx++;
    t = 0;
    return 0;
  }
  uint32_t f = n.f0 + int32_t(n.f1 - n.f0) * int32_t(t) / int32_t(len);
  phase += f * K_INC;

  int32_t s;
  switch (n.wave) {
    case Wave::Sine: s = sine(phase); break;
    case Wave::Tri: {
      int32_t p = phase >> 16;  // 0..65535
      s = p < 32768 ? p * 2 - 32768 : 98303 - p * 2;
      break;
    }
    case Wave::Square: s = (phase & 0x80000000u) ? 16000 : -16000; break;
    case Wave::Voice: s = (sine(phase) * 4 + sine(phase * 2) * 2 + sine(phase * 3)) / 7; break;
    case Wave::Noise: s = noise(); break;
    case Wave::Purr: {
      lp += (noise() - lp) >> 5;          // low-pass: rumble
      int32_t am = (sine(phase) + 32767) >> 1;  // 0..32767, pulses at f
      s = (lp * 4) * am >> 15;
      break;
    }
    default: s = 0;
  }
  // 5 ms fade in/out per note: no clicks
  uint32_t a = min<uint32_t>(len / 4, AUDIO_RATE / 200) + 1;
  int32_t env = 256;
  if (t < a) env = t * 256 / a;
  else if (len - t < a) env = (len - t) * 256 / a;
  t++;
  s = s * env >> 8;
  s = s * (n.vol * VOLUME) / 10000;
  return constrain(s, -32767, 32767);
}

static void audioTask(void*) {
  static int16_t buf[FRAMES * 2];
  for (;;) {
    for (int i = 0; i < FRAMES; i++) buf[2 * i] = buf[2 * i + 1] = sample();
    size_t w;
    i2s_write(PORT, buf, sizeof buf, &w, portMAX_DELAY);
  }
}

void begin() {
  for (int i = 0; i < 256; i++) SINE[i] = int16_t(32767 * sinf(i * 2 * PI / 256));
  i2s_config_t c = {};
  c.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX);
  c.sample_rate = AUDIO_RATE;
  c.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
  c.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;  // same sample both sides: SD n.c. plays (L+R)/2
  c.communication_format = I2S_COMM_FORMAT_STAND_I2S;
  c.dma_buf_count = 4;
  c.dma_buf_len = FRAMES;
  c.use_apll = false;
  c.tx_desc_auto_clear = true;
  if (i2s_driver_install(PORT, &c, 0, nullptr) != ESP_OK) {
    Serial.println("[audio] i2s install failed");
    return;
  }
  i2s_pin_config_t p = {};
  p.mck_io_num = I2S_PIN_NO_CHANGE;
  p.bck_io_num = PIN_I2S_BCLK;
  p.ws_io_num = PIN_I2S_LRC;
  p.data_out_num = PIN_I2S_DIN;
  p.data_in_num = I2S_PIN_NO_CHANGE;
  i2s_set_pin(PORT, &p);
  xTaskCreate(audioTask, "audio", 4096, nullptr, 5, &task);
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
  delay(30);  // let the task flush silence
  vTaskSuspend(task);
  i2s_zero_dma_buffer(PORT);
  i2s_stop(PORT);
}

}  // namespace audio
#endif  // PIN_BUZZER < 0
