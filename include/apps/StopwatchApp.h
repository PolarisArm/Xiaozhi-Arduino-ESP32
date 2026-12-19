#pragma once
#include "../App.h"

// single = start / stop, double = lap (while running) or reset (while stopped).
// Keeps running while you are in the menu.
class StopwatchApp : public App {
 public:
  void onButton(Btn e) override {
    unsigned long now = millis();
    if (e == B_SINGLE) {
      if (_running) { _acc += now - _startT; _running = false; }
      else          { _startT = now; _running = true; }
    } else if (e == B_DOUBLE) {
      if (_running) {
        unsigned long t = elapsed(now);
        _lapDelta = t - _lapTotal;
        _lapTotal = t;
        _laps++;
      } else {
        _acc = 0; _laps = 0; _lapTotal = 0; _lapDelta = 0;
      }
    }
  }

  void draw(U8G2& d, unsigned long now) override {
    unsigned long ms = elapsed(now);

    // header: state icon + text, lap count on the right
    d.setFont(u8g2_font_5x7_tr);
    if (_running) d.drawTriangle(1, 0, 1, 7, 7, 3);
    else { d.drawBox(1, 0, 2, 8); d.drawBox(5, 0, 2, 8); }
    d.drawStr(11, 8, _running ? "RUNNING" : (_acc ? "PAUSED" : "READY"));
    if (_laps) {
      char lc[16];
      snprintf(lc, sizeof(lc), "LAP %u", _laps);
      d.drawStr(127 - d.getStrWidth(lc), 8, lc);
    }

    // big time: MM:SS with small .cc, blinking colon while running
    char a[4], b[4], c[6];
    snprintf(a, sizeof(a), "%02lu", (ms / 60000) % 100);
    snprintf(b, sizeof(b), "%02lu", (ms / 1000) % 60);
    snprintf(c, sizeof(c), ".%02lu", (ms / 10) % 100);
    d.setFont(u8g2_font_helvB24_tr);
    int wa = d.getStrWidth(a), wb = d.getStrWidth(b);
    d.setFont(u8g2_font_helvB12_tr);
    int wc = d.getStrWidth(c);
    int x = (128 - (wa + 10 + wb + 3 + wc)) / 2;
    const int BASE = 35;

    d.setFont(u8g2_font_helvB24_tr);
    d.drawStr(x, BASE, a);
    d.drawStr(x + wa + 10, BASE, b);
    if (!_running || (now / 500) % 2 == 0) {
      d.drawBox(x + wa + 3, BASE - 15, 3, 3);
      d.drawBox(x + wa + 3, BASE - 6, 3, 3);
    }
    d.setFont(u8g2_font_helvB12_tr);
    d.drawStr(x + wa + 10 + wb + 3, BASE, c);

    // progress bar = seconds within the current minute
    d.drawFrame(4, 39, 120, 5);
    int fill = (int)(116.0f * (ms % 60000) / 60000.0f);
    if (fill > 0) d.drawBox(6, 41, fill, 1 + 1);

    // last lap
    d.setFont(u8g2_font_5x7_tr);
    if (_laps) {
      char t[12], dl[12], line[40];
      fmt(t, sizeof(t), _lapTotal);
      fmt(dl, sizeof(dl), _lapDelta);
      snprintf(line, sizeof(line), "L%u %s +%s", _laps, t, dl);
      drawCentered(d, 53, line);
    }
    drawCentered(d, 62, _running ? "click:stop  2x:lap"
                      : (_acc ? "click:go  2x:reset" : "click:start"));
  }

 private:
  bool _running = false;
  unsigned long _startT = 0, _acc = 0, _lapTotal = 0, _lapDelta = 0;
  unsigned int _laps = 0;

  unsigned long elapsed(unsigned long now) { return _acc + (_running ? now - _startT : 0); }

  static void fmt(char* out, size_t n, unsigned long ms) {
    snprintf(out, n, "%02lu:%02lu.%02lu", (ms / 60000) % 100, (ms / 1000) % 60, (ms / 10) % 100);
  }
};
