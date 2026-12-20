#pragma once
// Saved Wi-Fi network, kept in flash (NVS namespace "wifi", keys "ssid" and "pass").
// This is the ONLY code that reads or writes the saved credentials. NVS is not encrypted.
#include <Arduino.h>
#include <Preferences.h>

struct WifiCredentials {
  String ssid;
  String pass;
  bool valid() const { return ssid.length() > 0; }
};

class WifiStore {
 public:
  WifiCredentials load() {
    WifiCredentials c;
    Preferences p;
    p.begin(NS, false);                 // read/write so the namespace exists on the first boot
    c.ssid = p.getString("ssid", "");
    c.pass = p.getString("pass", "");
    p.end();
    return c;
  }

  void save(const WifiCredentials& c) {
    Preferences p;
    p.begin(NS, false);
    p.putString("ssid", c.ssid);
    p.putString("pass", c.pass);
    p.end();
  }

  void erase() {
    Preferences p;
    p.begin(NS, false);
    p.remove("ssid");
    p.remove("pass");
    p.end();
  }

 private:
  static constexpr const char* NS = "wifi";
};
