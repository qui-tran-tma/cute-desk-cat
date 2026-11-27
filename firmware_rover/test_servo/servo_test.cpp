// Servo test for a 360-degree continuous-rotation servo (MG996R 360) on GPIO4.
//   pio run -e servotest -t upload && pio device monitor -e servotest
//
// Commands (type, then Enter):
//   g2      spin 2 turns, timed (g-1.5 = 1.5 turns the other way)
//   s950    calibrate: milliseconds per full turn at full speed (default 3400)
//   1000    hold a raw pulse width in microseconds (500..2500)
//   0       stop
//   c       type-check cycle: 1500 -> 1000 -> 1500 -> 2000 us, 3 s each
//             180 servo moves to an angle and stops; 360 servo keeps spinning at 1000/2000.
// Turns are open loop (time x speed), so expect some error and drift with load and voltage.
#include <Arduino.h>

#ifndef PIN_SERVO
#define PIN_SERVO 4
#endif

static const int CH = 0, BITS = 14, FREQ = 50;       // 50 Hz, 20 ms period
static const int STOP_US = 1500, FWD_US = 2000, REV_US = 1000;
static const int STEPS[] = {1500, 1000, 1500, 2000};

static bool cycling = false;
static int step = -1;
static uint32_t lastStep = 0;
static uint32_t msPerTurn = 3400;                     // measured: MG996R 360 on USB 5 V, no load
static String lineBuf;
static uint32_t runUntil = 0;                         // 0 = no timed run in progress

static void writeUs(int us) {
  ledcWrite(CH, (uint32_t)us * (1 << BITS) / 20000);
}

static void handle(String line) {
  line.trim();
  if (!line.length()) return;
  char c = line[0];
  cycling = false;
  runUntil = 0;

  if (c == 'g') {
    float turns = line.substring(1).toFloat();
    if (turns == 0) { Serial.println("usage: g2"); return; }
    uint32_t ms = (uint32_t)(fabsf(turns) * msPerTurn);
    writeUs(turns > 0 ? FWD_US : REV_US);
    runUntil = millis() + ms;
    if (!runUntil) runUntil = 1;
    Serial.printf("spin %.2f turns, %u ms\n", turns, ms);
  } else if (c == 's') {
    long v = line.substring(1).toInt();
    if (v < 100 || v > 20000) { Serial.println("usage: s950 (100..20000 ms per turn)"); return; }
    msPerTurn = v;
    writeUs(STOP_US);
    Serial.printf("%u ms per turn\n", msPerTurn);
  } else if (c == 'c') {
    cycling = true;
    step = -1;
    Serial.println("cycle");
  } else {
    long us = line.toInt();
    if (us == 0) {
      writeUs(STOP_US);
      Serial.println("stop");
    } else if (us >= 500 && us <= 2500) {
      writeUs(us);
      Serial.printf("hold %ld us\n", us);
    } else {
      Serial.println("commands: g2  s950  1000  0  c");
    }
  }
}

void setup() {
  Serial.begin(115200);
  ledcSetup(CH, FREQ, BITS);
  ledcAttachPin(PIN_SERVO, CH);
  writeUs(STOP_US);
  delay(1500);
  Serial.println("\nServo test on GPIO" + String(PIN_SERVO) + ". commands: g2  s950  1000  0  c");
}

void loop() {
  while (Serial.available()) {                        // collect keys until Enter, echo as typed
    char ch = Serial.read();
    if (ch == '\r' || ch == '\n') {
      if (lineBuf.length()) {
        Serial.println();
        handle(lineBuf);
        lineBuf = "";
      }
    } else if (ch == 8 || ch == 127) {
      if (lineBuf.length()) {
        lineBuf.remove(lineBuf.length() - 1);
        Serial.print("\b \b");
      }
    } else if (lineBuf.length() < 16) {
      lineBuf += ch;
      Serial.print(ch);
    }
  }

  if (runUntil && (int32_t)(millis() - runUntil) >= 0) {
    runUntil = 0;
    writeUs(STOP_US);
    Serial.println("done");
  }

  if (cycling && (step < 0 || millis() - lastStep >= 3000)) {
    step = (step + 1) % 4;
    lastStep = millis();
    writeUs(STEPS[step]);
    Serial.printf("%d us\n", STEPS[step]);
  }
}
