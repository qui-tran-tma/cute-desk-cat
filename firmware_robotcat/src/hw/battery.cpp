#include "hw/battery.h"

// 1S LiPo resting voltage at 0, 10, ... 100 %
static const float LIPO_V[11] = {3.30f, 3.50f, 3.61f, 3.69f, 3.75f, 3.79f, 3.83f, 3.88f, 3.95f, 4.05f, 4.15f};

Battery battery;

void Battery::begin() {
  if (PIN_VBAT >= 0) analogSetPinAttenuation(PIN_VBAT, ADC_11db);
  if (PIN_CHRG >= 0) pinMode(PIN_CHRG, INPUT_PULLUP);
  if (PIN_STDBY >= 0) pinMode(PIN_STDBY, INPUT_PULLUP);
  v = 0;
  next = 0;
  update(0);
}

void Battery::update(uint32_t now) {
  if (!hasLevel() || now < next) return;
  next = now + 2000;
  float mv = 0;
  for (int i = 0; i < 8; i++) mv += analogReadMilliVolts(PIN_VBAT);
  float sample = 2.0f * mv / 8 / 1000.0f;  // 100k/100k divider
  v = (v < 1.0f) ? sample : v * 0.8f + sample * 0.2f;
}

int Battery::percent() const {
  if (!hasLevel() || v < 2.5f) return -1;
  if (v <= LIPO_V[0]) return 0;
  for (int i = 1; i < 11; i++)
    if (v < LIPO_V[i]) return (i - 1) * 10 + int(10 * (v - LIPO_V[i - 1]) / (LIPO_V[i] - LIPO_V[i - 1]));
  return 100;
}

bool onUsb() { return HWCDC::isPlugged() || battery.plugged(); }
