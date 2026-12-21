#pragma once
// Firmware update over Wi-Fi from your PC (ArduinoOTA, part of the Arduino core). USB upload keeps working.
//
//   PC:     pio run -e ota -t upload      (environment [env:ota] in platformio.ini; password must match OTA_PASSWORD)
//   Device: shows "Updating firmware" and a progress bar on the OLED, then reboots into the new firmware.
//
// It starts when Wi-Fi is up (not in setup mode) and costs nothing while idle. Hostname, password and the on/off
// switch are in app/app_config.h. Saved Wi-Fi and settings survive: only the app slot is written.
#include <Arduino.h>
#include <ArduinoOTA.h>
#include "../app/app_config.h"

class OtaUpdate {
 public:
  // set by main.cpp: draws the progress (0..100) on the OLED. The update runs inside handle(), so the
  // normal drawing is paused while it receives; this callback is the only thing that draws then.
  void (*drawProgress)(unsigned percent) = nullptr;

  void begin() {
    if (!OTA_ENABLED || strlen(OTA_PASSWORD) == 0) {      // never run without a password
      Serial.println("[ota] disabled (OTA_ENABLED 0 or empty OTA_PASSWORD)");
      return;
    }
    _enabled = true;
    ArduinoOTA.setHostname(OTA_HOSTNAME);
    ArduinoOTA.setPassword(OTA_PASSWORD);
    ArduinoOTA.onStart([this]() { Serial.println("[ota] update started"); _last = 1000; show(0); });
    ArduinoOTA.onProgress([this](unsigned int done, unsigned int total) { show(total ? done * 100 / total : 0); });
    ArduinoOTA.onEnd([this]() { Serial.println("[ota] done, restarting"); show(100); });
    ArduinoOTA.onError([](ota_error_t e) { Serial.printf("[ota] error %u\n", (unsigned)e); });
  }

  void loop(bool wifiUp) {
    if (!_enabled) return;
    if (!_started && wifiUp) {
      ArduinoOTA.begin();
      _started = true;
      Serial.printf("[ota] ready: host \"%s\"\n", OTA_HOSTNAME);
    }
    if (_started) ArduinoOTA.handle();
  }

  bool enabled() const { return _enabled; }
  bool ready() const { return _started; }

 private:
  bool _enabled = false, _started = false;
  unsigned _last = 1000;

  void show(unsigned pct) {
    if (pct == _last) return;                              // redraw only when the percentage changes
    _last = pct;
    if (drawProgress) drawProgress(pct);
  }
};

extern OtaUpdate otaUpdate;   // the one instance, defined in main.cpp
