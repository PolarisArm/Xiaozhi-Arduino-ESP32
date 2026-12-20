#pragma once
// The clock of this firmware. It has nothing to do with Xiaozhi: the time comes from NTP (internet time),
// started here as soon as Wi-Fi is up, whichever app is open. Xiaozhi never sets the system clock.
//
//   timeSync.begin()          once in setup(): applies the time zone (TZ_POSIX in app/app_config.h)
//   timeSync.loop(wifiUp)     every loop(): starts NTP the first time Wi-Fi is up
//   timeSync.synced()         true once NTP has set the clock (the clock is lost at every reset: no RTC chip)
#include <Arduino.h>
#include <time.h>
#include <esp_sntp.h>
#include "../app/app_config.h"

class TimeSync {
 public:
  void begin() {
    setenv("TZ", TZ_POSIX, 1);                       // local time = UTC + this zone
    tzset();
    sntp_set_time_sync_notification_cb(&TimeSync::onSynced);   // called by the SNTP task when the clock was set
  }

  void loop(bool wifiUp) {
    if (!_started && wifiUp) {
      configTzTime(TZ_POSIX, NTP_SERVER);            // starts SNTP; it keeps running and resyncs by itself
      _started = true;
    }
  }

  bool started() const { return _started; }
  bool synced() const { return _synced; }

  static void onSynced(struct timeval*) { _synced = true; }   // runs on another task: only sets a flag

 private:
  bool _started = false;
  static volatile bool _synced;
};

inline volatile bool TimeSync::_synced = false;

extern TimeSync timeSync;   // the one instance, defined in main.cpp
