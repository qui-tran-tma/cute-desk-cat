#include "net/portal.h"

#include <DNSServer.h>
#include <WebServer.h>
#include <WiFi.h>
#include <esp_wifi.h>

#include "app.h"
#include "config.h"
#include "hw/battery.h"
#include "hw/drive.h"
#include "net/portal_page.h"
#include "net/timesync.h"
#include "persona/persona.h"

namespace portal {

static WebServer server(80);
static DNSServer dns;
static bool s_on = false, s_closeReq = false, s_routes = false;
static uint32_t s_lastReq = 0;

static void logReq() {
  wifi_sta_list_t l;
  int rssi = (esp_wifi_ap_get_sta_list(&l) == ESP_OK && l.num) ? l.sta[0].rssi : 0;
  Serial.printf("[web] %s %s from %s, signal %d dBm\n", server.method() == HTTP_POST ? "POST" : "GET",
                server.uri().c_str(), server.client().remoteIP().toString().c_str(), rssi);
}

static void webHit() {
  logReq();
  s_lastReq = millis();
  app::noteActivity();
}

static String jsonEsc(const String& s) {
  String o;
  for (char c : s) {
    if (c == '"' || c == '\\') o += '\\';
    if ((uint8_t)c >= 0x20) o += c;
  }
  return o;
}

static String fmtTime(time_t t, bool withDate) {
  if (t < 1700000000) return "not set";
  struct tm tm;
  localtime_r(&t, &tm);
  char b[32];
  const char* f = ts::h24() ? (withDate ? "%H:%M, %a %d %b" : "%H:%M") : (withDate ? "%I:%M %p, %a %d %b" : "%I:%M %p");
  strftime(b, sizeof(b), f, &tm);
  return b;
}

static void setupRoutes() {
  server.on("/", [] {
    webHit();
    server.send_P(200, "text/html", PAGE);
  });
  server.on("/config", [] {
    webHit();
    server.send(200, "application/json",
                "{\"name\":\"" + jsonEsc(PERSONA.name) + "\",\"ap\":\"" + jsonEsc(PERSONA.apSsid) +
                    "\",\"ssid\":\"" + jsonEsc(ts::ssid()) + "\",\"tz\":\"" + jsonEsc(ts::tz()) +
                    "\",\"h24\":" + (ts::h24() ? "true" : "false") +
                    ",\"drive\":" + (Drive::fitted() ? "true" : "false") + "}");
  });
  server.on("/scan", [] {
    webHit();
    int n = WiFi.scanComplete();
    if (n == WIFI_SCAN_RUNNING) {
      server.send(200, "application/json", "{\"busy\":true}");
    } else if (n < 0) {  // scan failed: no list (a new scan here would drop the phone)
      server.send(200, "application/json", "{\"nets\":[]}");
    } else {
      String j = "{\"nets\":[";
      int k = 0;
      for (int i = 0; i < n; i++) {
        String s = WiFi.SSID(i);
        if (!s.length() || j.indexOf("\"" + jsonEsc(s) + "\"") >= 0) continue;  // hidden / duplicate
        j += (k++ ? ",\"" : "\"") + jsonEsc(s) + "\"";
      }
      j += "]}";
      server.send(200, "application/json", j);
    }
  });
  server.on("/settime", [] {
    webHit();
    ts::setFromPhone((time_t)strtoll(server.arg("t").c_str(), nullptr, 10));
    server.send(204);
  });
  server.on("/save", HTTP_POST, [] {
    webHit();
    ts::setFromPhone((time_t)strtoll(server.arg("t").c_str(), nullptr, 10));
    ts::save(server.arg("ssid"), server.arg("pass"), server.arg("tz"), server.arg("h24") == "1");
    Serial.printf("[setup] saved: home Wi-Fi \"%s\" (password %u chars), tz %s, %s\n", ts::ssid().c_str(),
                  server.arg("pass").length(), ts::tz().c_str(), ts::h24() ? "24 h" : "12 h");
    server.send(200, "application/json", "{\"ok\":true}");
    if (ts::haveCreds()) ts::startSync();
  });
  server.on("/status", [] {  // polled by the page: not "use", so no webHit()
    logReq();
    String sync;
    switch (ts::state()) {
      case ts::State::Connecting: sync = "connecting to " + ts::ssid() + "..."; break;
      case ts::State::Syncing: sync = "getting the time..."; break;
      default:
        if (!ts::haveCreds()) sync = "no home Wi-Fi saved";
        else if (ts::state() == ts::State::Failed && !ts::everSynced()) sync = "failed: check the name and password";
        else if (ts::everSynced()) sync = "ok, last sync " + fmtTime(ts::lastSync(), true);
        else sync = "not synced yet";
    }
    char b[64];
    snprintf(b, sizeof(b), "\"v\":%.2f,\"pct\":%d,\"chg\":%s,\"full\":%s", battery.v, battery.percent(),
             battery.charging() ? "true" : "false", battery.full() ? "true" : "false");
    server.send(200, "application/json",
                "{" + String(b) + ",\"time\":\"" + fmtTime(time(nullptr), true) + "\",\"sync\":\"" + jsonEsc(sync) + "\"}");
  });
  server.on("/drive", [] {
    webHit();
    int l = server.arg("l").toInt(), r = server.arg("r").toInt();
    if (app::mood() == Mood::Sleepy) app::setMood(Mood::Idle);
    if (l == 0 && r == 0) drive.stop();
    else drive.remote(l, r);
    server.send(204);
  });
  server.on("/mood", [] {
    webHit();
    String m = server.arg("m");
    if (m == "happy") app::setMood(Mood::Happy);
    else if (m == "excited") app::setMood(Mood::Excited);
    else if (m == "zoomies") app::setMood(Mood::Zoomies);
    else if (m == "grumpy") app::setMood(Mood::Grumpy);
    else if (m == "love") app::setMood(Mood::Love);
    else if (m == "sleep") app::setMood(Mood::Sleepy);
    else app::setMood(Mood::Idle);
    server.send(204);
  });
  server.on("/done", [] {
    logReq();
    server.send(204);
    s_closeReq = true;  // close from loop(), not inside the handler
  });
  // Captive portal: any other URL (phone connectivity checks included) goes to the page.
  server.onNotFound([] {
    // Phone captive-portal checks land here (iPhone /hotspot-detect.html, Android /generate_204).
    // Answer with the page itself, not a redirect: the iPhone "Log In" sheet then shows it straight
    // away, where a redirect often makes it give up and leave the network.
    webHit();
    server.sendHeader("Cache-Control", "no-store");
    server.send_P(200, "text/html", PAGE);
  });
}

void start() {
  // Scan home networks first, before any phone joins: a scan hops channels and drops AP clients.
  WiFi.mode(WIFI_AP_STA);
  WiFi.setTxPower(WIFI_POWER_8_5dBm);
  WiFi.scanDelete();
  WiFi.scanNetworks(true);
  WiFi.softAP(PERSONA.apSsid, AP_PASS);
  WiFi.setSleep(false);  // modem power save stalls / drops requests from phones on the AP
  // ESP32-C3 Super Mini: the antenna is badly matched; at full power phones see the AP but fail to join.
  WiFi.setTxPower(WIFI_POWER_8_5dBm);
  dns.start(53, "*", WiFi.softAPIP());
  if (!s_routes) {
    setupRoutes();
    s_routes = true;
  }
  server.begin();
  s_on = true;
  s_closeReq = false;
  s_lastReq = millis();
  Serial.println("[setup] access point on");
}

void stop() {
  server.stop();
  dns.stop();
  WiFi.scanDelete();
  WiFi.softAPdisconnect(true);  // a running sync keeps the station side
  s_on = false;
  Serial.println("[setup] access point off");
}

bool on() { return s_on; }

Event update(uint32_t now, bool touchDown) {
  dns.processNextRequest();
  server.handleClient();
  if (s_closeReq) {
    Serial.println("[setup] closed: Done pressed");
    return Event::ClosedByPage;
  }
  if (WiFi.softAPgetStationNum() > 0) {
    s_lastReq = now;  // a phone is joined: the 2 min only count once it has left
  } else if (now - s_lastReq > PORTAL_IDLE_MS && !ts::busy() && !touchDown) {
    Serial.println("[setup] closed: 2 min with no phone joined");
    return Event::IdleTimeout;
  }
  return Event::None;
}

// Wi-Fi events on the serial monitor: phones joining / leaving the setup AP, and the home connection.
void begin() {
  WiFi.onEvent([](arduino_event_id_t e, arduino_event_info_t info) {
    const uint8_t* m;
    switch (e) {
      case ARDUINO_EVENT_WIFI_AP_START: Serial.println("[wifi] AP started"); break;
      case ARDUINO_EVENT_WIFI_AP_STOP: Serial.println("[wifi] AP stopped"); break;
      case ARDUINO_EVENT_WIFI_AP_STACONNECTED:
        m = info.wifi_ap_staconnected.mac;
        Serial.printf("[wifi] client joined  %02x:%02x:%02x:%02x:%02x:%02x (aid %d)\n", m[0], m[1], m[2], m[3], m[4],
                      m[5], info.wifi_ap_staconnected.aid);
        break;
      case ARDUINO_EVENT_WIFI_AP_STADISCONNECTED:
        m = info.wifi_ap_stadisconnected.mac;
        Serial.printf("[wifi] client left    %02x:%02x:%02x:%02x:%02x:%02x (aid %d)\n", m[0], m[1], m[2], m[3], m[4],
                      m[5], info.wifi_ap_stadisconnected.aid);
        break;
      case ARDUINO_EVENT_WIFI_AP_STAIPASSIGNED:
        Serial.printf("[wifi] client got IP  " IPSTR "\n", IP2STR(&info.wifi_ap_staipassigned.ip));
        break;
      case ARDUINO_EVENT_WIFI_SCAN_DONE:
        Serial.printf("[wifi] scan done: %d networks\n", WiFi.scanComplete());
        break;
      case ARDUINO_EVENT_WIFI_STA_CONNECTED:
        Serial.printf("[wifi] home: joined, channel %d\n", info.wifi_sta_connected.channel);
        break;
      case ARDUINO_EVENT_WIFI_STA_GOT_IP:
        Serial.printf("[wifi] home: got IP " IPSTR "\n", IP2STR(&info.got_ip.ip_info.ip));
        break;
      case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
        Serial.printf("[wifi] home: disconnected, reason %d\n", info.wifi_sta_disconnected.reason);
        break;
      default: break;
    }
  });
}

}  // namespace portal
