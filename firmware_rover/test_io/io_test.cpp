// Kitten Rover bench test: touch pad, buzzer and I2C OLED.
// Shows "Ready" at boot. Touch -> buzz 1 s -> show "Hello" for 3 s -> "Ready".
// Build/flash:  pio run -e iotest -t upload && pio device monitor

#include <Arduino.h>
#include <U8g2lib.h>
#include <Wire.h>

// No I2C pins in the constructor: scanI2C() starts Wire on the right pins first. Giving U8g2 the
// pins too makes it switch them to plain GPIO outputs, which kills the already-running bus.
#ifdef OLED_SSD1306
U8G2_SSD1306_128X64_NONAME_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE);
#else
U8G2_SH1106_128X64_NONAME_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE);
#endif

static const uint8_t CH_BUZZ = 0;
static const uint32_t BUZZ_HZ = 2700;  // near the resonance of most small piezos

static void show(const char *text) {
  oled.clearBuffer();
  oled.setFont(u8g2_font_ncenB18_tr);
  oled.drawStr((128 - oled.getStrWidth(text)) / 2, 40, text);
  oled.sendBuffer();
}

// Status byte: bit 6 = display off, low nibble identifies the controller (0x8 = SH1106).
static void printOledStatus(const char *when) {
  Wire.beginTransmission(0x3C);
  Wire.write(0x00);
  Wire.endTransmission();
  if (Wire.requestFrom(0x3C, 1) == 1) {
    uint8_t st = Wire.read();
    Serial.printf("OLED status %s: 0x%02X (display %s)\n", when, st, (st & 0x40) ? "OFF" : "ON");
  } else {
    Serial.printf("OLED status %s: no reply\n", when);
  }
}

static void scanI2C() {
  Wire.begin(PIN_OLED_SDA, PIN_OLED_SCL);
  int found = 0;
  for (uint8_t addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.printf("I2C device at 0x%02X\n", addr);
      found++;
    }
  }
  if (!found) {
    Serial.println("No I2C device found: check SDA/SCL/VCC/GND");
    // Same scan with the two wires exchanged, to catch a swapped SDA/SCL.
    Wire.end();
    Wire.begin(PIN_OLED_SCL, PIN_OLED_SDA);
    for (uint8_t addr = 1; addr < 127; addr++) {
      Wire.beginTransmission(addr);
      if (Wire.endTransmission() == 0) Serial.printf("SWAPPED wires: device at 0x%02X\n", addr);
    }
    Serial.println("swapped scan done");
    Wire.end();
    Wire.begin(PIN_OLED_SDA, PIN_OLED_SCL);
  }
}

void setup() {
  Serial.begin(115200);
  delay(1500);  // let USB CDC enumerate so the scan output is visible
  Serial.println("\nIO test: touch -> buzz 1 s -> Hello 3 s");

  pinMode(PIN_TOUCH, INPUT_PULLDOWN);  // TTP223 output is active high

  ledcSetup(CH_BUZZ, BUZZ_HZ, 10);
  ledcAttachPin(PIN_BUZZER, CH_BUZZ);
  ledcWriteTone(CH_BUZZ, 0);

  scanI2C();
  printOledStatus("before init");
  oled.setBusClock(100000);  // gentle on jumper wires
  oled.begin();
#ifndef OLED_SSD1306
  // Also enable the SSD1306 charge pump, so the panel lights up whichever controller it has.
  oled.sendF("ca", 0x8D, 0x14);
  oled.sendF("c", 0xAF);
#endif
  oled.setContrast(255);
  printOledStatus("after init");
  oled.sendF("c", 0xA5);  // every pixel on, regardless of buffer contents
  delay(2000);
  oled.sendF("c", 0xA4);
  show("Ready");  // proves the display works before any touch
}

void loop() {
  if (digitalRead(PIN_TOUCH) != HIGH) {
    delay(10);
    return;
  }

  Serial.println("touch");
  ledcWriteTone(CH_BUZZ, BUZZ_HZ);
  delay(1000);
  ledcWriteTone(CH_BUZZ, 0);

  show("Hello");
  delay(3000);
  show("Ready");

  while (digitalRead(PIN_TOUCH) == HIGH) delay(10);  // wait for release so a hold does not retrigger
}
