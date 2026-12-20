#pragma once
// Draws WifiManager's current notice (connected + IP address, setup network, address to open) as a box at the
// bottom of the screen, on top of whatever app is showing. Called once per frame from main.cpp.
#include <Arduino.h>
#include <U8g2lib.h>
#include "../net/WifiManager.h"

inline void drawWifiBanner(U8G2& d, unsigned long now) {
  const WifiNotice& n = wifiManager.notice();
  if (!n.active(now)) return;

  const String* line[3] = {&n.line1, &n.line2, &n.line3};
  int count = n.line3.length() ? 3 : (n.line2.length() ? 2 : 1);
  int h = count * 11 + 5, y0 = 64 - h;

  d.setDrawColor(0);
  d.drawBox(0, y0 - 1, 128, h + 1);               // clear what is under the box
  d.setDrawColor(1);
  d.drawFrame(0, y0, 128, h);
  d.setFont(u8g2_font_6x10_tr);
  for (int i = 0; i < count; i++) {
    String s;                                     // the font only has ASCII
    for (size_t k = 0; k < line[i]->length() && s.length() < 20; k++) {
      char c = (*line[i])[k];
      s += ((uint8_t)c >= 32 && (uint8_t)c < 127) ? c : '?';
    }
    d.drawStr((128 - d.getStrWidth(s.c_str())) / 2, y0 + 10 + i * 11, s.c_str());
  }
}
