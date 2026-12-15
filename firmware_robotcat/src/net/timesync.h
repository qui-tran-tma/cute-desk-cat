// Saved settings (home Wi-Fi, time zone, 12/24 h) and the daily NTP sync.
#pragma once
#include <Arduino.h>

namespace ts {

enum class State : uint8_t { Idle, Connecting, Syncing, Ok, Failed };

void begin();  // load settings from NVS, apply the time zone. Call once per boot (also on timer wakes)
void save(const String& ssid, const String& pass, const String& tz, bool h24);

bool haveCreds();
bool h24();
const String& ssid();
const String& tz();

bool timeValid();             // the clock has been set (NTP or phone) since power-on
bool everSynced();            // NTP has succeeded since power-on
time_t lastSync();
void setFromPhone(time_t epoch);  // only used while NTP has never succeeded
bool syncDue();

void startSync();             // non-blocking: connect, NTP, Wi-Fi back off (AP kept if it was on)
void update();                // call from loop() while a sync runs
bool busy();
State state();
bool syncBlocking(bool (*abortFn)());  // for the minute wake: returns true on success

}  // namespace ts
