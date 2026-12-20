#pragma once
// ---------------------------------------------------------------------------------------------
// Wi-Fi manager: decides when to connect, retry, or open the setup network. Three helpers do the rest:
//   WifiStore   the saved network in flash          (WifiStore.h)
//   WifiPortal  the setup network + web page        (WifiPortal.h, WifiPortalPage.h)
//   WifiNotice  a short message for the OLED        (shown by ui/WifiBanner.h)
//
// States (WifiState) and how they change:
//
//   Connecting     saved network, first tries              -> Connected          on success
//                                                          -> ApMode             after WIFI_MAX_RETRIES failures
//   Connected      link is up                              -> Reconnecting       when the link is lost
//   Reconnecting   link lost, trying again                 -> Connected | ApMode (same as Connecting)
//   ApMode         setup network is open, nothing running  -> ApConnecting       page submitted, or timed retry of the saved network
//   ApConnecting   a connection test is running            -> Connected          (a typed network is saved now)
//                                                          -> ApMode             on failure (the old saved network is untouched)
//
// Nothing here blocks: call begin() in setup() and loop(millis()) in loop().
// The setup network's name and password are NOT saved on the device: they are constants in app/app_config.h.
// Only the home network (typed on the page) is saved, by WifiStore.
// ---------------------------------------------------------------------------------------------
#include <Arduino.h>
#include <WiFi.h>
#include "../app/app_config.h"
#include "WifiStore.h"
#include "WifiPortal.h"

enum class WifiState : uint8_t { Idle, Connecting, Reconnecting, Connected, ApMode, ApConnecting };

// A short message that ui/WifiBanner.h shows over whatever app is on screen.
struct WifiNotice {
  String line1, line2, line3;
  unsigned long until = 0;
  bool active(unsigned long now) const { return until != 0 && (long)(now - until) < 0; }
};

class WifiManager {
 public:
  WifiManager() {
    _portal.onSubmit = [this](const String& s, const String& p) { return submitFromPage(s, p); };
    _portal.statusJson = [this]() { return pageStatusJson(); };
    _portal.busy = [this]() { return _state == WifiState::ApConnecting; };
  }

  // ---------------------------------------------------------------- run
  void begin() {
    WiFi.persistent(false);          // credentials live in WifiStore, not in Arduino's own copy
    WiFi.setAutoReconnect(false);    // this class counts the retries
    _saved = _store.load();
    unsigned long now = millis();
    if (_saved.valid()) {
      Serial.printf("[wifi] saved network \"%s\", connecting\n", _saved.ssid.c_str());
      WiFi.mode(WIFI_STA);
      _attempts = 0;
      _state = WifiState::Connecting;
      beginAttempt(_saved, now);
    } else {
      Serial.println("[wifi] no saved network, opening the setup network");
      openPortal(now);
    }
  }

  void loop(unsigned long now) {
    _portal.loop();
    if (!due(now, _nextPoll)) return;
    _nextPoll = now + 250;

    watchPhones(now);
    bool up = WiFi.status() == WL_CONNECTED;

    switch (_state) {
      case WifiState::Connecting:
      case WifiState::Reconnecting:
        if (up) onConnected(now);
        else if (attemptTimedOut(now)) {
          if (++_attempts >= WIFI_MAX_RETRIES) { Serial.println("[wifi] giving up, opening the setup network"); openPortal(now); }
          else { Serial.printf("[wifi] attempt %u failed\n", (unsigned)_attempts); beginAttempt(_saved, now); }
        }
        break;

      case WifiState::Connected:
        if (!up) {
          Serial.println("[wifi] link lost");
          _attempts = 0;
          _state = WifiState::Reconnecting;
          beginAttempt(_saved, now);
        }
        break;

      case WifiState::ApMode:           // the setup network is open; now and then try the saved network again
        if (_saved.valid() && due(now, _nextSavedRetry)) {
          Serial.println("[wifi] setup mode: trying the saved network again");
          _attempt = Attempt::Saved;
          _state = WifiState::ApConnecting;
          beginAttempt(_saved, now);
        }
        break;

      case WifiState::ApConnecting:
        if (up) onConnected(now);
        else if (attemptTimedOut(now)) onAttemptFailed(now);
        break;

      default: break;
    }

    if (_portal.active() && _closePortalAt && due(now, _closePortalAt)) {   // setup network is not needed any more
      _portal.stop();
      _closePortalAt = 0;
      Serial.println("[wifi] setup network closed");
    }
  }

  // ---------------------------------------------------------------- what screens ask
  WifiState state() const { return _state; }
  bool connected() const { return WiFi.status() == WL_CONNECTED; }
  bool hasCredentials() const { return _saved.valid(); }
  bool apActive() const { return _portal.active(); }
  String ssid() const { return connected() ? WiFi.SSID() : _saved.ssid; }   // the current network, else the saved one
  String ip() const { return connected() ? WiFi.localIP().toString() : String("-"); }
  int rssi() const { return connected() ? WiFi.RSSI() : 0; }
  const char* apSsid() const { return WIFI_AP_SSID; }
  const char* apPassword() const { return WIFI_AP_PASSWORD; }
  String apIp() const { return _portal.ip(); }
  const WifiNotice& notice() const { return _notice; }
  const char* stateText() const {
    switch (_state) {
      case WifiState::Connecting:   return "Connecting";
      case WifiState::Reconnecting: return "Reconnecting";
      case WifiState::Connected:    return "Connected";
      case WifiState::ApMode:       return "Setup mode";
      case WifiState::ApConnecting: return "Trying...";
      default:                      return "Off";
    }
  }

  // ---------------------------------------------------------------- what screens can ask it to do
  void reconnect() {                      // connect again with the saved network
    if (!_saved.valid()) return;
    unsigned long now = millis();
    if (_state == WifiState::ApMode || _state == WifiState::ApConnecting) { _nextSavedRetry = now; return; }
    _attempts = 0;
    _state = WifiState::Reconnecting;
    beginAttempt(_saved, now);
  }

  void forget() {                         // erase the saved network and open the setup page
    _store.erase();
    _saved = WifiCredentials();
    Serial.println("[wifi] saved network erased");
    openPortal(millis());
  }

 private:
  enum class Attempt : uint8_t { Saved, Page };    // whose network the current attempt uses

  WifiStore _store;
  WifiPortal _portal;
  WifiCredentials _saved;           // the saved network
  WifiCredentials _typed;           // the network typed on the page: saved only after it worked
  WifiNotice _notice;
  WifiState _state = WifiState::Idle;
  Attempt _attempt = Attempt::Saved;
  uint8_t _attempts = 0;
  bool _pageFailed = false;         // the last network typed on the page did not connect
  uint8_t _phones = 0;              // phones joined to the setup network (to notice a new one)
  unsigned long _attemptStart = 0, _nextPoll = 0, _nextSavedRetry = 0, _closePortalAt = 0;

  static bool due(unsigned long now, unsigned long t) { return (long)(now - t) >= 0; }
  bool attemptTimedOut(unsigned long now) const { return due(now, _attemptStart + WIFI_CONNECT_TIMEOUT_MS); }

  void beginAttempt(const WifiCredentials& c, unsigned long now) {
    WiFi.disconnect(false, false);
    WiFi.begin(c.ssid.c_str(), c.pass.c_str());
    _attemptStart = now;
  }

  void onConnected(unsigned long now) {
    if (_attempt == Attempt::Page && _state == WifiState::ApConnecting) {
      _saved = _typed;
      _store.save(_saved);
      Serial.printf("[wifi] connected to \"%s\", saved\n", _saved.ssid.c_str());
    } else {
      Serial.printf("[wifi] connected to \"%s\"\n", _saved.ssid.c_str());
    }
    bool fromPage = (_attempt == Attempt::Page);
    _state = WifiState::Connected;
    _attempt = Attempt::Saved;
    _attempts = 0;
    _pageFailed = false;
    if (_portal.active()) _closePortalAt = now + (fromPage ? WIFI_AP_HOLD_MS : 1);   // let the phone see the result first
    if (fromPage) notify("Wi-Fi connected", ssid(), String("IP ") + ip(), 8000, now);   // not on normal boots: the network is saved
  }

  void onAttemptFailed(unsigned long now) {
    Serial.println("[wifi] connection test failed");
    if (_attempt == Attempt::Page) _pageFailed = true;
    _attempt = Attempt::Saved;
    _state = WifiState::ApMode;
    _nextSavedRetry = now + WIFI_AP_RETRY_MS;
    WiFi.disconnect(false, false);
  }

  void openPortal(unsigned long now) {
    WiFi.disconnect(false, false);
    _portal.start();
    _state = WifiState::ApMode;
    _attempt = Attempt::Saved;
    _pageFailed = false;
    _closePortalAt = 0;
    _phones = 0;
    _nextSavedRetry = now + WIFI_AP_RETRY_MS;
    Serial.printf("[wifi] setup network \"%s\" at http://%s/\n", WIFI_AP_SSID, _portal.ip().c_str());
    notify("Wi-Fi setup", String("Join ") + WIFI_AP_SSID,
           strlen(WIFI_AP_PASSWORD) >= 8 ? String("pass ") + WIFI_AP_PASSWORD : String("(open network)"), 12000, now);
  }

  // When a phone joins the setup network, tell it (on the display) which address to open.
  void watchPhones(unsigned long now) {
    uint8_t n = _portal.stations();
    if (n > _phones) notify("Open in browser", String("http://") + _portal.ip(), "", 15000, now);
    _phones = n;
  }

  void notify(const String& l1, const String& l2, const String& l3, unsigned long ms, unsigned long now) {
    _notice.line1 = l1;
    _notice.line2 = l2;
    _notice.line3 = l3;
    _notice.until = now + ms;
  }

  // ---------------------------------------------------------------- called by the portal
  String submitFromPage(const String& ssid, const String& pass) {
    if (_state == WifiState::ApConnecting && _attempt == Attempt::Page) return "Already connecting, please wait.";
    Serial.printf("[wifi] page asked to connect to \"%s\"\n", ssid.c_str());
    _typed.ssid = ssid;
    _typed.pass = pass;
    _pageFailed = false;
    _attempt = Attempt::Page;
    _state = WifiState::ApConnecting;
    beginAttempt(_typed, millis());
    return "";
  }

  String pageStatusJson() {
    const char* st = "idle";
    if (_state == WifiState::ApConnecting) st = "connecting";
    else if (_state == WifiState::Connected) st = "connected";
    else if (_pageFailed) st = "failed";
    return String("{\"state\":\"") + st + "\",\"ssid\":\"" + WifiPortal::jsonEscape(ssid()) + "\",\"ip\":\"" + ip() +
           "\",\"msg\":\"" + (_pageFailed ? "Could not connect. Check the name and the password." : "") + "\"}";
  }
};

extern WifiManager wifiManager;   // the one instance, defined in main.cpp
