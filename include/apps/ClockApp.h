#pragma once
#include <time.h>
#include <sys/time.h>
#include <math.h>
#include "../App.h"
#include "../Net.h"

// Time from NTP. The WiFi connection belongs to Xiaozhi (credentials are saved on the device,
// not in the source); this app only waits for the network, then starts NTP with TZ_POSIX from
// config/app_config.h.
// single click = switch face (analog + digital / big digital), double click = 12h / 24h.
class ClockApp : public App {
 public:
  void update(unsigned long) override {
    if (!_ntpStarted && networkUp()) {
      configTzTime(TZ_POSIX, NTP_SERVER);   // also sets the time zone; Xiaozhi may already have set the time
      _ntpStarted = true;
    }
  }

  void onButton(Btn e) override {
    if (e == B_SINGLE)      _style = (_style + 1) % 2;
    else if (e == B_DOUBLE) _use24h = !_use24h;
  }

  void draw(U8G2& d, unsigned long now) override {
    struct timeval tv;
    gettimeofday(&tv, nullptr);
    if (tv.tv_sec < 1600000000) { drawWaiting(d, now); return; }
    if (!_ntpStarted && networkUp()) { configTzTime(TZ_POSIX, NTP_SERVER); _ntpStarted = true; }

    struct tm t;
    time_t sec = tv.tv_sec;
    localtime_r(&sec, &t);
    float secF = t.tm_sec + tv.tv_usec / 1000000.0f;     // smooth seconds for the sweeping hand

    if (_style == 0) drawAnalog(d, t, secF);
    else             drawDigital(d, t, secF);
  }

 private:
  bool _use24h = true, _ntpStarted = false;
  int _style = 0;

  static constexpr float PI_F = 3.14159265f;
  static const char* dayName(int i)   { static const char* const n[] = {"SUN","MON","TUE","WED","THU","FRI","SAT"}; return n[i]; }
  static const char* monthName(int i) { static const char* const n[] = {"JAN","FEB","MAR","APR","MAY","JUN","JUL","AUG","SEP","OCT","NOV","DEC"}; return n[i]; }

  static void hand(U8G2& d, int cx, int cy, float ang, int len, int tail, bool thick) {
    float s = sinf(ang), c = cosf(ang);
    int x1 = cx + (int)lroundf(len * s),  y1 = cy - (int)lroundf(len * c);
    int x0 = cx - (int)lroundf(tail * s), y0 = cy + (int)lroundf(tail * c);
    d.drawLine(x0, y0, x1, y1);
    if (thick) {
      if (fabsf(s) > fabsf(c)) d.drawLine(x0, y0 + 1, x1, y1 + 1);
      else                     d.drawLine(x0 + 1, y0, x1 + 1, y1);
    }
  }

  void drawWaiting(U8G2& d, unsigned long now) {
    iconClock(d, 64, 20, 28);
    d.setFont(u8g2_font_6x12_tr);
    bool noWifi = false;                                  // WiFi is set up by Xiaozhi (config.h or hotspot)
    const char* msg = networkUp() ? "Syncing time" : "Connecting WiFi";
    int w = d.getStrWidth(msg);
    int x = (128 - (w + 18)) / 2;
    d.drawStr(x, 50, msg);
    if (!noWifi) {
      char dots[4] = {0, 0, 0, 0};
      for (int i = 0; i < (int)((now / 400) % 4) && i < 3; i++) dots[i] = '.';
      d.drawStr(x + w, 50, dots);
    } else {
      d.setFont(u8g2_font_5x7_tr);
      drawCentered(d, 60, "edit config.h");
    }
  }

  void drawAnalog(U8G2& d, const struct tm& t, float secF) {
    const int CX = 31, CY = 32, R = 29;

    d.drawCircle(CX, CY, R);                              // face and ticks
    for (int i = 0; i < 12; i++) {
      float a = i * PI_F / 6;
      float s = sinf(a), c = cosf(a);
      int r2 = (i % 3 == 0) ? R - 7 : R - 4;
      d.drawLine(CX + (int)lroundf((R - 1) * s), CY - (int)lroundf((R - 1) * c),
                 CX + (int)lroundf(r2 * s),      CY - (int)lroundf(r2 * c));
    }
    hand(d, CX, CY, ((t.tm_hour % 12) + t.tm_min / 60.0f) * PI_F / 6, 14, 0, true);   // hour
    hand(d, CX, CY, (t.tm_min + secF / 60.0f) * PI_F / 30,           21, 0, true);   // minute
    hand(d, CX, CY, secF * PI_F / 30,                                 25, 6, false);  // second
    d.drawDisc(CX, CY, 2);

    // right panel: date, digital time, seconds bar
    const int PX = 97;
    char date[24], hm[12], tag[8], sec[12];
    int h = t.tm_hour;
    const char* ampm = "24H";
    if (!_use24h) { ampm = h >= 12 ? "PM" : "AM"; h %= 12; if (h == 0) h = 12; }
    snprintf(date, sizeof(date), "%s %02d %s", dayName(t.tm_wday), t.tm_mday, monthName(t.tm_mon));
    snprintf(hm, sizeof(hm), "%02d:%02d", h, t.tm_min);
    snprintf(tag, sizeof(tag), "%s", ampm);
    snprintf(sec, sizeof(sec), "%02ds", t.tm_sec);

    d.setFont(u8g2_font_5x7_tr);
    d.drawStr(PX - d.getStrWidth(date) / 2, 10, date);
    d.drawHLine(72, 14, 50);

    d.setFont(u8g2_font_helvB14_tr);
    d.drawStr(PX - d.getStrWidth(hm) / 2, 36, hm);

    d.setFont(u8g2_font_5x7_tr);
    d.drawStr(72, 47, tag);
    d.drawStr(122 - d.getStrWidth(sec), 47, sec);

    d.drawFrame(72, 51, 50, 5);
    int fill = (int)(48.0f * secF / 60.0f);
    if (fill > 0) d.drawBox(73, 52, fill, 3);
  }

  void drawDigital(U8G2& d, const struct tm& t, float secF) {
    int h = t.tm_hour;
    const char* ampm = nullptr;
    if (!_use24h) { ampm = h >= 12 ? "PM" : "AM"; h %= 12; if (h == 0) h = 12; }

    char date[40], a[12], b[12], s[12];
    snprintf(date, sizeof(date), "%s %02d %s %d", dayName(t.tm_wday), t.tm_mday, monthName(t.tm_mon), t.tm_year + 1900);
    snprintf(a, sizeof(a), "%02d", h);
    snprintf(b, sizeof(b), "%02d", t.tm_min);
    snprintf(s, sizeof(s), "%02d", t.tm_sec);

    d.setFont(u8g2_font_5x7_tr);
    drawCentered(d, 9, date);

    d.setFont(u8g2_font_helvB24_tr);
    int wa = d.getStrWidth(a), wb = d.getStrWidth(b);
    d.setFont(u8g2_font_6x12_tr);
    int ws = d.getStrWidth(s);
    int x = (128 - (wa + 10 + wb + 4 + ws)) / 2;
    const int BASE = 38;

    d.setFont(u8g2_font_helvB24_tr);
    d.drawStr(x, BASE, a);
    d.drawStr(x + wa + 10, BASE, b);
    if (((int)secF) % 2 == 0) {                          // blinking colon, once a second
      d.drawBox(x + wa + 3, BASE - 15, 3, 3);
      d.drawBox(x + wa + 3, BASE - 6, 3, 3);
    }
    d.setFont(u8g2_font_6x12_tr);
    d.drawStr(x + wa + 10 + wb + 4, BASE, s);
    if (ampm) { d.setFont(u8g2_font_5x7_tr); d.drawStr(x + wa + 10 + wb + 4, BASE - 14, ampm); }

    for (int px = 12; px < 116; px += 4) d.drawPixel(px, 44);          // seconds progress
    int fill = (int)(104.0f * secF / 60.0f);
    if (fill > 0) d.drawBox(12, 43, fill, 2);

    d.setFont(u8g2_font_5x7_tr);                                        // weekday strip, today highlighted
    static const char* const L = "SMTWTFS";
    for (int i = 0; i < 7; i++) {
      int cx0 = 8 + i * 16;
      char ch[2] = {L[i], 0};
      if (i == t.tm_wday) {
        d.drawRBox(cx0 + 1, 50, 14, 11, 2);
        d.setDrawColor(0);
        d.drawStr(cx0 + 5, 58, ch);
        d.setDrawColor(1);
      } else {
        d.drawStr(cx0 + 5, 58, ch);
      }
    }
  }
};
