// Robo Cat wiring: ESP32-C3 Super Mini, GPIO numbers. Matches docs/robocat_schematic.html.
// GPIO0, 2, 3, 20 free (battery sensing not fitted; GPIO2 is a boot strapping pin).
#pragma once

// ---- GC9A01 1.28" round TFT, SPI (FSPI IOMUX pins: SCL 6, SDA 7, CS 10). No backlight pin: always on ----
#define PIN_TFT_RST 9    // also the BOOT button pad: fine, RST is an input on the TFT
#define PIN_TFT_CS 10
#define PIN_TFT_DC 5
#define PIN_TFT_SDA 7    // SPI MOSI (labelled SDA, not I2C)
#define PIN_TFT_SCL 6    // SPI clock (labelled SCL, not I2C)

// ---- TTP223 touch under the head hatch ----
#define PIN_TOUCH 4      // I/O, active high. Must stay on GPIO0-5: only those wake the C3 from deep sleep

// ---- sound: a passive piezo / speaker on GPIO1 for now, the MAX98357A later ----
// PIN_BUZZER >= 0: square-wave tones on that pin (src/hw/audio_piezo.cpp), the I2S amp is unused.
// Set it to -1 once the MAX98357A is wired (src/hw/audio.cpp). Both use GPIO1, so only one at a time.
#define PIN_BUZZER 1     // passive piezo + (through a ~100 ohm resistor), - to GND

// ---- MAX98357A I2S amp (VIN 5V, SD and GAIN not connected). Used when PIN_BUZZER is -1 ----
#define PIN_I2S_BCLK 1
#define PIN_I2S_LRC 21   // UART0 TX at boot: a few ms of boot log as clock noise, harmless
#define PIN_I2S_DIN 8    // strapping pin, but the amp input does not pull it low

// ---- battery sensing: optional, -1 = not fitted ----
// Not fitted on this build. To add later (same as the still rover):
//   VBAT: BAT+ -> 100k -> GPIO3 -> 100k -> GND (ADC1).
//   CHRG / STDBY: TP4056 LED pins, open drain, low = on. Internal pull-ups.
#define PIN_VBAT -1      // e.g. 3
#define PIN_CHRG -1      // e.g. 0  (TP4056 CHRG, red LED)
#define PIN_STDBY -1     // e.g. 20 (TP4056 STDBY, green/blue LED)
