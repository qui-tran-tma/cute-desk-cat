// 1S LiPo level (PIN_VBAT divider) and TP4056 charge status (PIN_CHRG / PIN_STDBY). All optional.
#pragma once
#include <Arduino.h>

#include "config.h"
#include "pins.h"

struct Battery {
  float v = 0;
  uint32_t next = 0;

  static bool hasLevel() { return PIN_VBAT >= 0; }
  static bool hasStatus() { return PIN_CHRG >= 0 || PIN_STDBY >= 0; }
  static bool shown() { return hasLevel() || hasStatus(); }

  void begin();
  void update(uint32_t now);
  int percent() const;  // -1 = unknown
  bool charging() const { return PIN_CHRG >= 0 && digitalRead(PIN_CHRG) == LOW; }
  bool full() const { return PIN_STDBY >= 0 && digitalRead(PIN_STDBY) == LOW && !charging(); }
  bool plugged() const { return charging() || full(); }
  // < 2.5 V: no battery, running on USB
  bool low() const { return hasLevel() && !plugged() && v > 2.5f && v < VBAT_LOW; }
  bool flat() const { return hasLevel() && !plugged() && v > 2.5f && v < VBAT_CUTOFF; }
};

extern Battery battery;

// On USB power (a computer on the Super Mini's USB-C, or the charger when CHRG/STDBY are wired)
// it never deep-sleeps: the serial port stays up for flashing and the monitor.
// A plain USB wall adapter on the Super Mini sends no USB frames, so it is not seen here.
bool onUsb();
