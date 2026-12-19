#pragma once
#include "../App.h"

// Live MPU6500 page. Single click = switch between the two pages, long press = menu.
//   page 1: all values (acceleration, rotation, tilt) and a tilt bubble
//   page 2: graph of the total acceleration |a| (the last 4 seconds) to tune falls and shakes:
//           dotted lines = 1 g (still), FREEFALL_G (below it for FREEFALL_MS = falling),
//           IMPACT_G (above it = landing). A shake draws a swinging wave.
class MotionApp : public App {
 public:
  void onEnter() override {
    for (int i = 0; i < 128; i++) { _lo[i] = 1; _hi[i] = 1; }
    mpu.magMin = 9; mpu.magMax = 0;                  // forget what was recorded while another page was open
  }

  void onButton(Btn e) override {
    if (e == B_SINGLE) _page = (_page + 1) % 2;
  }

  void update(unsigned long now) override {          // keep the graph history (30 columns per second)
    if (now - _lastCol < 33) return;
    _lastCol = now;
    float lo = mpu.magMin, hi = mpu.magMax;
    if (hi < lo) { lo = hi = mpu.mag; }              // no new sample since last column
    mpu.magMin = 9; mpu.magMax = 0;
    _lo[_head] = lo; _hi[_head] = hi;
    _head = (_head + 1) & 127;
  }

  void draw(U8G2& d, unsigned long now) override {
    d.setFont(u8g2_font_5x7_tr);

    if (!mpu.found) {
      d.drawStr(0, 7, "MOTION");
      drawCentered(d, 28, "MPU6500 not found");
      char b[24];
      snprintf(b, sizeof(b), "address 0x%02X", MPU_ADDR);
      drawCentered(d, 40, b);
      drawCentered(d, 52, "check SDA / SCL wiring");
      return;
    }
    if (_page == 0) drawValues(d);
    else            drawGraph(d, now);
  }

 private:
  int _page = 0;
  float _lo[128] = {}, _hi[128] = {};
  int _head = 0;
  unsigned long _lastCol = 0;

  void drawValues(U8G2& d) {
    char b[32];
    d.drawStr(0, 7, "MOTION 1/2");

    snprintf(b, sizeof(b), "%.1fC", mpu.tempC);
    d.drawStr(127 - d.getStrWidth(b), 7, b);

    bool still = fabsf(mpu.mag - 1.0f) < 0.06f && fabsf(mpu.gx) + fabsf(mpu.gy) + fabsf(mpu.gz) < 15.0f;
    const char* st = mpu.falling ? "FALLING" : (mpu.shaking ? "SHAKING" : (still ? "still" : "moving"));
    d.drawStr(58, 7, st);
    d.drawHLine(0, 10, 128);

    d.drawStr(0, 19, "ACCEL g");
    d.drawStr(66, 19, "GYRO dps");

    snprintf(b, sizeof(b), "X %+.2f", mpu.ax);  d.drawStr(0, 29, b);
    snprintf(b, sizeof(b), "Y %+.2f", mpu.ay);  d.drawStr(0, 38, b);
    snprintf(b, sizeof(b), "Z %+.2f", mpu.az);  d.drawStr(0, 47, b);
    snprintf(b, sizeof(b), "X %+6.1f", mpu.gx); d.drawStr(66, 29, b);
    snprintf(b, sizeof(b), "Y %+6.1f", mpu.gy); d.drawStr(66, 38, b);
    snprintf(b, sizeof(b), "Z %+6.1f", mpu.gz); d.drawStr(66, 47, b);

    snprintf(b, sizeof(b), "|a| %.2f  P%+d R%+d", mpu.mag, (int)mpu.pitch, (int)mpu.roll);
    d.drawStr(0, 58, b);

    // tilt bubble: the dot moves away from the center when you tilt it
    const int BUB_X = 117, BUB_Y = 33, BUB_R = 9;
    d.drawCircle(BUB_X, BUB_Y, BUB_R);
    d.drawHLine(BUB_X - 3, BUB_Y, 7);
    d.drawPixel(BUB_X, BUB_Y - 3); d.drawPixel(BUB_X, BUB_Y - 2);
    d.drawPixel(BUB_X, BUB_Y + 2); d.drawPixel(BUB_X, BUB_Y + 3);
    float tx = mpu.ay, ty = mpu.ax;
    if (tx > 1) tx = 1;
    if (tx < -1) tx = -1;
    if (ty > 1) ty = 1;
    if (ty < -1) ty = -1;
    d.drawDisc(BUB_X + (int)(tx * 5), BUB_Y + (int)(ty * 5), 2);
  }

  static int yOf(float g) {                          // 4 g = 40 px, 0 g at y = 51
    int y = 51 - (int)(g * 10.0f);
    if (y < 11) y = 11;
    if (y > 51) y = 51;
    return y;
  }

  void drawGraph(U8G2& d, unsigned long now) {
    char b[40];
    snprintf(b, sizeof(b), "|a|%.2f dyn%.2f sw%d", mpu.mag, mpu.dyn, mpu.swings);
    d.drawStr(0, 7, b);
    d.drawStr(110, 7, "2/2");

    for (int x = 0; x < 128; x += 4) {               // reference lines
      d.drawPixel(x, yOf(1.0f));
      d.drawPixel(x, yOf(FREEFALL_G));
      d.drawPixel(x, yOf(IMPACT_G));
    }
    d.drawHLine(0, 52, 128);                         // 0 g

    for (int i = 0; i < 128; i++) {                  // oldest column on the left
      int k = (_head + i) & 127;
      int y1 = yOf(_hi[k]), y2 = yOf(_lo[k]);
      d.drawVLine(i, y1, y2 - y1 + 1);
    }

    // what happened last
    const char* name = "no events yet";
    char w[40];
    int age = (int)((now - mpu.lastEventAt) / 1000);
    if (age > 999) age = 999;                        // keep the line short
    float arg = mpu.lastArg > 99.9f ? 99.9f : mpu.lastArg;
    switch (mpu.lastEvent) {
      case MO_FREEFALL:    snprintf(w, sizeof(w), "FALLING %ds ago", age); name = w; break;
      case MO_IMPACT:      snprintf(w, sizeof(w), "LAND %.1fg %dms %ds", arg, mpu.lastFreeMs > 9999 ? 9999 : mpu.lastFreeMs, age); name = w; break;
      case MO_SHAKE_START: snprintf(w, sizeof(w), "SHAKE %ds ago", age); name = w; break;
      case MO_SHAKE_END:   snprintf(w, sizeof(w), "SHAKE %.1fs %ds ago", (mpu.lastArg > 99900.0f ? 99900.0f : mpu.lastArg) / 1000.0f, age); name = w; break;
      default: break;
    }
    d.drawStr(0, 61, name);
  }
};
