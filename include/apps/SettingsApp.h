#pragma once
#include <Arduino.h>
#include <string>
#include <Xiaozhi.h>
#include "../App.h"
#include "../net/WifiManager.h"

// Settings: read-only information pages plus a few actions.
//   single click = next page, double click = previous page, long press = menu (global).
//
// To add a page: write a class that derives from SettingsPage (title / draw / optional onButton),
// create one instance and add it to the `_pages` list in SettingsApp's constructor. Nothing else changes.

class SettingsPage {
 public:
  virtual ~SettingsPage() {}
  virtual const char* title() = 0;
  virtual void draw(U8G2& d, unsigned long now) = 0;          // content area is y = 16..63
  virtual void onEnter() {}
  virtual bool onButton(Btn e) { return false; }              // true = the page used the button
 protected:
  // text row i (0..3) in the content area
  static void row(U8G2& d, int i, const String& s) {
    d.setFont(u8g2_font_6x10_tr);
    d.drawStr(0, 25 + i * 11, fit(s, 21).c_str());
  }
  static String fit(const String& s, unsigned n) {            // the screen holds 21 characters of this font
    if (s.length() <= n) return s;
    return s.substring(0, n - 1) + "~";
  }
  static String ascii(const String& s) {                      // the font only has ASCII
    String o;
    for (size_t i = 0; i < s.length(); i++) o += ((uint8_t)s[i] >= 32 && (uint8_t)s[i] < 127) ? s[i] : '?';
    return o;
  }
};

// ---------------------------------------------------------------- Wi-Fi
class WifiPage : public SettingsPage {
 public:
  const char* title() override { return "Wi-Fi"; }
  void onEnter() override { _confirmUntil = 0; }

  bool onButton(Btn e) override {
    if (e != B_TRIPLE) return false;
    unsigned long now = millis();
    if (_confirmUntil && (long)(now - _confirmUntil) < 0) {   // second triple click in time: do it
      _confirmUntil = 0;
      wifiManager.forget();
    } else {
      _confirmUntil = now + 3000;                             // first triple click: ask
    }
    return true;
  }

  void draw(U8G2& d, unsigned long now) override {
    if (_confirmUntil && (long)(now - _confirmUntil) < 0) {
      row(d, 0, "Forget this Wi-Fi?");
      row(d, 1, "Triple click again");
      row(d, 2, "to erase it and");
      row(d, 3, "open the setup page");
      return;
    }
    _confirmUntil = 0;
    WifiState st = wifiManager.state();
    if (st == WifiState::ApMode || st == WifiState::ApConnecting) {
      row(d, 0, st == WifiState::ApConnecting ? "Setup: trying..." : "Setup mode");
      row(d, 1, String("Join: ") + wifiManager.apSsid());
      row(d, 2, strlen(wifiManager.apPassword()) ? String("Pass: ") + wifiManager.apPassword() : String("(open network)"));
      row(d, 3, String("Open ") + wifiManager.apIp());
      return;
    }
    row(d, 0, String("SSID: ") + ascii(wifiManager.ssid()));
    row(d, 1, String("Status: ") + wifiManager.stateText());
    row(d, 2, String("IP: ") + wifiManager.ip());
    row(d, 3, wifiManager.connected() ? String("Signal: ") + wifiManager.rssi() + " dBm" : String("3x click: forget"));
  }

 private:
  unsigned long _confirmUntil = 0;
};

// ---------------------------------------------------------------- Xiaozhi
class XiaozhiPage : public SettingsPage {
 public:
  const char* title() override { return "Xiaozhi"; }

  void draw(U8G2& d, unsigned long now) override {
    if (now - _lastPoll >= 500 || !_polled) {
      _lastPoll = now;
      _polled = true;
      DeskDisplay* dd = DeskDisplay::Instance();
      if (dd) dd->GetState(_st);
    }
    if (!Xiaozhi.isReady()) { row(d, 0, "Starting..."); return; }
    if (_st.activated) {
      row(d, 0, "Activated");
      row(d, 1, String("State: ") + Xiaozhi.getStateName());
      row(d, 2, "No code needed");
      return;
    }
    if (_st.activation_code.length()) {
      row(d, 0, "Verification code:");
      d.setFont(u8g2_font_10x20_tr);
      String c = ascii(String(_st.activation_code.c_str()));
      if (c.length() > 12) c = c.substring(0, 12);
      d.drawStr((128 - d.getStrWidth(c.c_str())) / 2, 49, c.c_str());
      d.setFont(u8g2_font_6x10_tr);
      drawCentered(d, 61, "enter it in the console");
      return;
    }
    row(d, 0, "Not activated yet");
    row(d, 1, wifiManager.connected() ? "Waiting for server" : "Waiting for Wi-Fi");
    row(d, 2, String("State: ") + Xiaozhi.getStateName());
  }

 private:
  DeskDisplay::State _st;
  unsigned long _lastPoll = 0;
  bool _polled = false;
};

// ---------------------------------------------------------------- device
class DevicePage : public SettingsPage {
 public:
  const char* title() override { return "Device"; }

  void draw(U8G2& d, unsigned long now) override {
    _frames++;
    if (now - _fpsSince >= 1000) { _fps = _frames; _frames = 0; _fpsSince = now; }
    row(d, 0, WiFi.macAddress());
    row(d, 1, String("Heap ") + ESP.getFreeHeap() / 1024 + "k PSRAM " + ESP.getFreePsram() / 1024 + "k");
    unsigned long s = now / 1000;
    row(d, 2, String("Up ") + s / 3600 + "h" + (s / 60) % 60 + "m  FPS " + _fps);
    row(d, 3, String("Build ") + __DATE__);
  }

 private:
  unsigned long _fpsSince = 0;
  uint16_t _frames = 0, _fps = 0;
};

// ---------------------------------------------------------------- the app
class SettingsApp : public App {
 public:
  SettingsApp() {
    _pages[0] = &_wifi;
    _pages[1] = &_xz;
    _pages[2] = &_dev;
  }

  void onEnter() override { _cur = 0; _pages[0]->onEnter(); }

  void onButton(Btn e) override {
    if (_pages[_cur]->onButton(e)) return;
    int n = kPages;
    if (e == B_SINGLE)      { _cur = (_cur + 1) % n; _pages[_cur]->onEnter(); }
    else if (e == B_DOUBLE) { _cur = (_cur + n - 1) % n; _pages[_cur]->onEnter(); }
  }

  void draw(U8G2& d, unsigned long now) override {
    d.setFont(u8g2_font_6x13B_tr);
    d.drawStr(0, 11, _pages[_cur]->title());
    char pg[8];
    snprintf(pg, sizeof(pg), "%d/%d", _cur + 1, kPages);
    d.setFont(u8g2_font_6x10_tr);
    d.drawStr(128 - d.getStrWidth(pg), 11, pg);
    d.drawHLine(0, 14, 128);
    _pages[_cur]->draw(d, now);
  }

 private:
  static const int kPages = 3;
  WifiPage _wifi;
  XiaozhiPage _xz;
  DevicePage _dev;
  SettingsPage* _pages[kPages];
  int _cur = 0;
};
