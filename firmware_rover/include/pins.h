// Rover wiring: ESP32-C3 Super Mini, GPIO numbers.
// Shared by src/ (the rover) and test_motion/ (bench test).
// NO_MOTORS (the *_still envs): no MX1508 / N20s, the pet stays put; battery sensing on by default.
#pragma once

// ---- fitted and tested ----
#define PIN_BUZZER 1     // passive piezo + (through a resistor)
#define PIN_TOUCH 4      // TTP223 I/O, active high. Must stay on GPIO0-5: only those wake the C3 from deep sleep
#ifndef NO_MOTORS
#define PIN_ML_A 5       // MX1508 IN1 (left motor)
#define PIN_ML_B 6       // MX1508 IN2
#define PIN_MR_A 7       // MX1508 IN3 (right motor)
#define PIN_MR_B 8       // MX1508 IN4
#endif
#define PIN_OLED_SCL 9   // OLED SCK / SCL
#define PIN_OLED_SDA 10  // OLED SDA

// ---- battery sensing: optional, -1 = not fitted ----
// VBAT: BAT+ -> 100k -> GPIO3 -> 100k -> GND. Gives the battery level (ADC1, works with Wi-Fi on).
// CHRG / STDBY: the TP4056 module's two LED pins (open drain, low = on). Gives "charging" / "full".
//   Wire each to its GPIO directly; the firmware turns on the internal pull-up.
//   Avoid GPIO2, 8, 9 (strapping) and GPIO21 (UART TX, driven at boot).
#ifdef NO_MOTORS
#define PIN_VBAT 3       // divider midpoint
#define PIN_CHRG 0       // TP4056 CHRG, red LED
#define PIN_STDBY 20     // TP4056 STDBY, green/blue LED
#else
#define PIN_VBAT -1      // e.g. 3
#define PIN_CHRG -1      // e.g. 0  (TP4056 CHRG, red LED)
#define PIN_STDBY -1     // e.g. 20 (TP4056 STDBY, green/blue LED)
#endif

// Uncomment if the 1.3" module is an SSD1306 instead of an SH1106 (picture shifted by 2 px / garbage at the edge)
// #define OLED_SSD1306 1
