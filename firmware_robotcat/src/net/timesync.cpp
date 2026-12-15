#include "timesync.h"

#include <Preferences.h>
#include <WiFi.h>
#include <esp_attr.h>
#include <esp_sntp.h>
#include <sys/time.h>

#include "config.h"

namespace ts {

// Kept through deep sleep (lost on power-off, when the clock is lost too).
static RTC_DATA_ATTR time_t s_lastSync = 0;  // last NTP success, epoch
static RTC_DATA_ATTR time_t s_nextTry = 0;   // after a failure, epoch

static String s_ssid, s_pass, s_tz = DEFAULT_TZ;
static bool s_h24 = true;
static State s_state = State::Idle;
static uint32_t s_startMs = 0;
static volatile bool s_gotTime = false;

static void applyTz() {
  setenv("TZ", s_tz.c_str(), 1);
  tzset();
}

void begin() {
  Preferences p;
  p.begin("robocat", false);  // read-write: creates the namespace on first boot (read-only logs an error)
  s_ssid = p.getString("ssid", "");
  s_pass = p.getString("pass", "");
  s_tz = p.getString("tz", DEFAULT_TZ);
  s_h24 = p.getBool("h24", true);
  p.end();
  applyTz();
}

void save(const String& ssid, const String& pass, const String& tz, bool h24) {
  Preferences p;
  p.begin("robocat", false);
  p.putString("ssid", ssid);
  p.putString("pass", pass);
  p.putString("tz", tz);
  p.putBool("h24", h24);
  p.end();
  s_ssid = ssid;
  s_pass = pass;
  s_tz = tz.length() ? tz : String(DEFAULT_TZ);
  s_h24 = h24;
  applyTz();
  s_nextTry = 0;  // new network: try straight away
}

bool haveCreds() { return s_ssid.length() > 0; }
bool h24() { return s_h24; }
const String& ssid() { return s_ssid; }
const String& tz() { return s_tz; }

bool timeValid() { return time(nullptr) > 1700000000; }  // after Nov 2023: set by someone
bool everSynced() { return s_lastSync != 0; }
time_t lastSync() { return s_lastSync; }

void setFromPhone(time_t epoch) {
  if (everSynced() || epoch < 1700000000) return;  // NTP beats a phone
  struct timeval tv = {epoch, 0};
  settimeofday(&tv, nullptr);
}

bool syncDue() {
  if (!haveCreds() || busy()) return false;
  if (!timeValid()) return true;  // RTC_DATA is lost with the time, so this is a fresh boot
  time_t now = time(nullptr);
  if (s_nextTry && now < s_nextTry) return false;
  return !everSynced() || now - s_lastSync >= (time_t)SYNC_EVERY_S;
}

static void onTime(struct timeval*) { s_gotTime = true; }

static void finish(bool ok) {
  sntp_stop();
  bool apOn = WiFi.getMode() & WIFI_MODE_AP;
  if (apOn) {
    WiFi.disconnect(false);
    WiFi.mode(WIFI_AP);
  } else {
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
  }
  time_t now = time(nullptr);
  if (ok) {
    s_lastSync = now;
    s_nextTry = 0;
  } else {
    s_nextTry = timeValid() ? now + SYNC_RETRY_S : 0;
  }
  s_state = ok ? State::Ok : State::Failed;
  Serial.printf("[time] sync %s\n", ok ? "ok" : "failed");
}

void startSync() {
  if (!haveCreds() || busy()) return;
  bool apOn = WiFi.getMode() & WIFI_MODE_AP;
  WiFi.mode(apOn ? WIFI_AP_STA : WIFI_STA);
  WiFi.setTxPower(WIFI_POWER_8_5dBm);  // Super Mini antenna: full power is less reliable, not more
  WiFi.begin(s_ssid.c_str(), s_pass.c_str());
  s_state = State::Connecting;
  s_startMs = millis();
  Serial.printf("[time] connecting to %s\n", s_ssid.c_str());
}

void update() {
  if (!busy()) return;
  if (millis() - s_startMs > SYNC_TIMEOUT_MS) {
    finish(false);
    return;
  }
  if (s_state == State::Connecting && WiFi.status() == WL_CONNECTED) {
    s_gotTime = false;
    sntp_set_time_sync_notification_cb(onTime);
    configTzTime(s_tz.c_str(), NTP_SERVER_1, NTP_SERVER_2);  // also re-applies TZ
    s_state = State::Syncing;
  } else if (s_state == State::Syncing && s_gotTime) {
    finish(true);
  }
}

bool busy() { return s_state == State::Connecting || s_state == State::Syncing; }
State state() { return s_state; }

bool syncBlocking(bool (*abortFn)()) {
  startSync();
  while (busy()) {
    update();
    if (abortFn && abortFn()) {
      finish(false);
      return false;
    }
    delay(20);
  }
  return s_state == State::Ok;
}

}  // namespace ts
