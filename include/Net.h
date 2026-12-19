#pragma once
#include <WiFi.h>

// true when the WiFi station is connected and has an IP address. The connection itself is made by
// Xiaozhi's WifiBoard with the standard Arduino WiFi class (credentials saved on the device), so apps only ask, they never call WiFi.begin() themselves.
inline bool networkUp() {
  return WiFi.status() == WL_CONNECTED;
}
