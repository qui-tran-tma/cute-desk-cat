// Setup mode: access point + captive web page (home Wi-Fi, time zone, remote control).
#pragma once
#include <Arduino.h>

namespace portal {

enum class Event : uint8_t { None, ClosedByPage, IdleTimeout };

void begin();  // once per boot: Wi-Fi event logging on the serial monitor
void start();  // access point on, page served. Network only: the caller handles mood and sound
void stop();
bool on();
// Call from loop() while on(). touchDown: a hold is in progress, so do not time out.
// On a returned event the portal is still on: the caller calls stop().
Event update(uint32_t now, bool touchDown);

}  // namespace portal
