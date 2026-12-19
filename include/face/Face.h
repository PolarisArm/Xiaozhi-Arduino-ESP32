#pragma once
#include <Arduino.h>
#include <U8g2lib.h>
#include <math.h>
#include "Look.h"
#include "Emotions.h"

// Draws the face from a Look. It knows nothing about emotions or buttons:
// BuddyApp decides the target Look, the Face eases toward it and draws it.
class Face {
 public:
  Look cur;                                   // what is drawn right now

  void snap(const Look& t) { cur = t; }
  void step(const Look& target, float k, float kSlow) { cur.approach(target, k, kSlow); }

  // blink: 0..1 (1 = closed)   bounce: vertical offset in px   fx: FX_ flags   text: bottom line or nullptr
  void draw(U8G2& d, unsigned long now, float blink, int bounce, uint8_t fx, const char* text) {
    const Look& L = cur;
    float melt = fmaxf(L.heart, L.spiral);                      // the eyes melt into hearts / spirals
    int w = (int)lroundf(L.eyeW);
    int h = (int)lroundf(L.eyeH * (1.0f - melt) * (1.0f - 0.92f * blink));
    int cy = EYE_Y + bounce + (int)lroundf(L.offY + L.lookY * 3);
    int shakePx = (int)lroundf(L.shake * sinf(now / 40.0f));
    int half = (int)lroundf(L.eyeW / 2 + L.gap / 2);
    int dx = (int)lroundf(L.offX + L.lookX * 3) + shakePx;      // the eyes follow the look a little
    int cxL = 64 - half + dx, cxR = 64 + half + dx;

    d.setDrawColor(1);
    drawEye(d, cxL, cy, w, h, true);
    drawEye(d, cxR, cy, w, h, false);
    if (L.heart > 0.3f)  { heart(d, cxL, cy - 4, L.heart, now);  heart(d, cxR, cy - 4, L.heart, now); }
    if (L.spiral > 0.3f) { spiral(d, cxL, cy, L.spiral, 1, now); spiral(d, cxR, cy, L.spiral, -1, now); }
    effects(d, now, fx, cxL, cxR, cy, w, h);

    if (text) {
      d.setFont(u8g2_font_6x10_tr);
      d.drawStr((128 - d.getStrWidth(text)) / 2, 62, text);
    }
    d.setDrawColor(1);
  }

 private:
  static const int EYE_Y = 27;                // vertical center of the eyes

  // ---- one eye: white rounded shape, black pupil with shine, black lids on top ----
  void drawEye(U8G2& d, int cx, int cy, int w, int h, bool left) {
    if (h < 2 || w < 2) return;
    const Look& L = cur;
    int x = cx - w / 2, y = cy - h / 2;
    fillRound(d, x, y, w, h, (int)lroundf(L.rTop), (int)lroundf(L.rBot));

    d.setDrawColor(0);

    float wk = left ? L.winkL : L.winkR;
    int pr = (int)lroundf(L.pupil);
    if (pr > (h - 2) / 2) pr = (h - 2) / 2;                      // never bigger than the eye (blinking)
    if (pr >= 2 && wk < 0.3f) {
      int mx = w / 2 - pr - 3, my = h / 2 - pr - 3;              // how far the pupil can move
      if (mx < 0) mx = 0;
      if (my < 0) my = 0;
      int px = cx + (int)lroundf(L.lookX * mx), py = cy + (int)lroundf(L.lookY * my);
      d.drawDisc(px, py, pr);
      if (pr >= 4) {                                             // shine
        d.setDrawColor(1);
        d.drawDisc(px + pr / 2, py - pr / 2, pr >= 7 ? 2 : 1);
        d.setDrawColor(0);
      }
    }

    int lidPx = (int)lroundf(L.lid * h);                         // flat upper lid
    if (lidPx > 0) d.drawBox(x - 1, y - 1, w + 2, lidPx + 1);

    int s = (int)lroundf(L.slant);                               // tilted upper lid
    if (s != 0) {
      bool dropRight = (left == (s > 0));
      d.drawTriangle(x - 1, y - 1, x + w, y - 1, dropRight ? x + w : x - 1, y + abs(s));
    }

    if (L.cheek > 0.05f) {                                       // lower lid pushes up: arch  ^
      int R = w * 3 / 4;
      d.drawDisc(cx, y + h + R - (int)(L.cheek * h * 0.75f), R);
    }

    if (wk > 0.02f) {                                            // wink: bowl  U
      int R = w * 3 / 4;
      d.drawDisc(cx, y + (int)(h * 0.55f * wk) - R, R);
    }

    d.setDrawColor(1);
  }

  // rounded box with different radii for the upper and lower corners
  static int cornerInset(int r, int k) {                         // k = 1..r, rows counted from the circle's center row
    float dy = k - 0.5f;
    float dx = sqrtf((float)r * r - dy * dy);
    return (int)lroundf(r - dx);
  }
  static void fillRound(U8G2& d, int x, int y, int w, int h, int rt, int rb) {
    if (w < 1 || h < 1) return;
    if (rt > w / 2) rt = w / 2;
    if (rb > w / 2) rb = w / 2;
    if (rt > h / 2) rt = h / 2;
    if (rb > h - rt) rb = h - rt;
    for (int row = 0; row < h; row++) {
      int inset = 0;
      if (row < rt) inset = cornerInset(rt, rt - row);
      int fromBottom = h - 1 - row;
      if (fromBottom < rb) {
        int b = cornerInset(rb, rb - fromBottom);
        if (b > inset) inset = b;
      }
      if (w - 2 * inset > 0) d.drawHLine(x + inset, y + row, w - 2 * inset);
    }
  }

  // ---- eyes replaced by hearts / spirals ----
  static void heart(U8G2& d, int cx, int cy, float k, unsigned long now) {
    float pulse = 1.0f + 0.12f * sinf(now / 120.0f);
    int r = (int)lroundf(6.5f * k * pulse);
    if (r < 2) return;
    d.drawDisc(cx - r, cy - r / 2, r);
    d.drawDisc(cx + r, cy - r / 2, r);
    d.drawTriangle(cx - 2 * r, cy - r / 2 + 1, cx + 2 * r, cy - r / 2 + 1, cx, cy + 3 * r);
  }

  static void spiral(U8G2& d, int cx, int cy, float k, int dir, unsigned long now) {
    float phase = dir * fmodf(now / 150.0f, 6.2832f);
    int px = cx, py = cy;
    for (float a = 0; a < 9.0f; a += 0.5f) {
      float r = a * 1.6f * k;
      int x = cx + (int)lroundf(r * cosf(dir * a + phase));
      int y = cy + (int)lroundf(r * sinf(dir * a + phase));
      if (a > 0) { d.drawLine(px, py, x, y); d.drawLine(px, py + 1, x, y + 1); }
      px = x; py = y;
    }
  }

  // ---- small drawings on top of the face ----
  static void star(U8G2& d, int x, int y) {                      // 5x5 sparkle
    d.drawHLine(x - 2, y, 5);
    d.drawVLine(x, y - 2, 5);
    d.drawPixel(x - 1, y - 1); d.drawPixel(x + 1, y - 1);
    d.drawPixel(x - 1, y + 1); d.drawPixel(x + 1, y + 1);
  }

  static void tinyHeart(U8G2& d, int x, int y) {                 // 5x4 heart
    d.drawHLine(x - 2, y, 2); d.drawHLine(x + 1, y, 2);
    d.drawHLine(x - 2, y + 1, 5);
    d.drawHLine(x - 1, y + 2, 3);
    d.drawPixel(x, y + 3);
  }

  void effects(U8G2& d, unsigned long now, uint8_t fx, int cxL, int cxR, int cy, int w, int h) {
    if (fx & FX_TEAR) {                                          // a tear falls from the left eye
      float p = fmodf(now / 1800.0f, 1.0f);
      if (p < 0.85f) {
        int tx = cxL - 5, ty = cy + h / 2 + 1 + (int)(p * 16);
        d.drawDisc(tx, ty, 2);
        d.drawTriangle(tx - 2, ty - 1, tx + 2, ty - 1, tx, ty - 6);
      }
    }
    if (fx & FX_SWEAT) {                                         // sweat drop
      int sx = cxR + w / 2 + 6, sy = 12 + (int)((now / 90) % 7);
      d.drawDisc(sx, sy, 2);
      d.drawTriangle(sx - 2, sy - 1, sx + 2, sy - 1, sx, sy - 6);
    }
    if (fx & FX_STARS) {                                         // three stars circling above the head
      for (int i = 0; i < 3; i++) {
        float a = now / 260.0f + i * 2.094f;
        star(d, 64 + (int)lroundf(26 * cosf(a)), 6 + (int)lroundf(3 * sinf(a)));
      }
    }
    if (fx & FX_ZZZ) {                                           // floating z
      d.setFont(u8g2_font_6x10_tr);
      int t = (now / 600) % 3;
      d.drawStr(102, 24, "z");
      if (t >= 1) d.drawStr(110, 16, "Z");
      if (t >= 2) d.drawStr(118, 8, "Z");
    }
    if ((fx & FX_ANGER) && ((now / 250) & 1)) {                  // anger mark, blinking
      d.drawLine(108, 14, 114, 14); d.drawLine(108, 19, 114, 19);
      d.drawLine(110, 12, 110, 21); d.drawLine(112, 12, 112, 21);
    }
    if (fx & FX_HEARTS) {                                        // small hearts rise at the sides
      for (int i = 0; i < 4; i++) {
        float p = fmodf(now / 1800.0f + i * 0.25f, 1.0f);
        int bx = (i & 1) ? 10 + (i & 2) * 4 : 118 - (i & 2) * 4;
        tinyHeart(d, bx + (int)lroundf(2 * sinf(p * 9 + i)), 56 - (int)(p * 44));
      }
    }
    if (fx & FX_SPARKLE) {                                       // twinkling sparkles
      int ph = (now / 400) % 4;
      if (ph == 0) star(d, 9, 14);
      if (ph == 1) star(d, 119, 40);
      if (ph == 2) star(d, 118, 12);
      if (ph == 3) star(d, 10, 42);
    }
  }
};