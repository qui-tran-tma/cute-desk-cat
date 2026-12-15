// GC9A01 240x240 round TFT through LovyanGFX. Frames are drawn into `canvas` (a full-screen
// sprite, 16-bit if it fits in RAM, else 8-bit) and sent with displayPush().
#pragma once
#define LGFX_USE_V1
#include <LovyanGFX.hpp>

#include "config.h"
#include "pins.h"

class LGFX : public lgfx::LGFX_Device {
  lgfx::Panel_GC9A01 panel_;
  lgfx::Bus_SPI bus_;

 public:
  LGFX() {
    auto b = bus_.config();
    b.spi_host = SPI2_HOST;
    b.spi_mode = 0;
    b.freq_write = TFT_SPI_HZ;
    b.freq_read = 16000000;
    b.spi_3wire = true;
    b.use_lock = true;
    b.dma_channel = SPI_DMA_CH_AUTO;
    b.pin_sclk = PIN_TFT_SCL;
    b.pin_mosi = PIN_TFT_SDA;
    b.pin_miso = -1;
    b.pin_dc = PIN_TFT_DC;
    bus_.config(b);
    panel_.setBus(&bus_);

    auto p = panel_.config();
    p.pin_cs = PIN_TFT_CS;
    p.pin_rst = PIN_TFT_RST;
    p.pin_busy = -1;
    p.panel_width = 240;
    p.panel_height = 240;
    p.offset_x = 0;
    p.offset_y = 0;
    p.offset_rotation = 0;
    p.readable = false;
    p.invert = true;  // GC9A01 modules are IPS: colours are inverted without this
    p.rgb_order = false;
    p.dlen_16bit = false;
    p.bus_shared = false;
    panel_.config(p);
    setPanel(&panel_);
  }
};

extern LGFX tft;
extern LGFX_Sprite canvas;

static const int SCR = 240, CX = 120, CY = 120;

// keep: timer wake from the clock. Re-init without the reset pulse, so the clock on the panel stays
// until it is redrawn. false: no RAM for the canvas.
bool displayBegin(bool keep = false);
void displayPush();    // canvas -> screen
void displaySleep();   // black, panel sleep. The backlight has no pin and stays lit
// Before deep sleep: hold CS and RST high, so the panel keeps showing the last frame (the clock).
// displayBegin() lets go of them again.
void displayHoldPins();

// Battery icon centred at cx, top y, with a bolt when plugged in. Into the canvas.
void drawBattery(int cx, int y, uint32_t now);

// Ring filling round the screen edge while the head is held, towards Wi-Fi setup on/off.
// held: ms, 0 = not held. Into the canvas.
void drawHoldHint(uint32_t held, bool setupOn);

// Setup-mode screen: what to join, and the home sync state. Into the canvas, not sent.
void drawSetupInfo();

// Clock + date, a whole screen, sent. A third as bright at night (NIGHT_FROM..NIGHT_TO) and nudged
// by a pixel or two each minute. 8:30-9:00 it greets OWNER_NAME with a coffee instead.
void drawClock(bool syncing);

// True 8:30-9:00 (GREET_FROM..GREET_TO): drawClock() shows the coffee greeting, whose steam
// moves, so the awake clock redraws it often.
bool clockGreeting();

// Battery empty screen, sent.
void drawChargeMe();
