#pragma once
#include <U8g2lib.h>
#include <math.h>

// Menu icons. Each draws centered at (cx, cy) inside a size x size box (size ~14..28),
// using only lines/circles so it scales smoothly. To add one: write a function with this
// signature and pass it as the third field of the app's entry in main.cpp.
typedef void (*IconFn)(U8G2& d, int cx, int cy, int size);

inline void iconBuddy(U8G2& d, int cx, int cy, int S) {      // two eyes with pupils
  int ew = S * 2 / 5, eh = S * 2 / 3, gap = S / 8;
  int r = ew / 3 < 1 ? 1 : ew / 3;
  for (int i = 0; i < 2; i++) {
    int ex = (i == 0) ? cx - gap / 2 - ew : cx + gap / 2 + 1;
    d.drawRBox(ex, cy - eh / 2, ew, eh, r);
    if (S >= 20) {
      d.setDrawColor(0);
      d.drawDisc(ex + ew * 2 / 3, cy - eh / 5, S / 8 < 2 ? 2 : S / 8);
      d.setDrawColor(1);
    }
  }
}

inline void iconClock(U8G2& d, int cx, int cy, int S) {
  int r = S / 2;
  d.drawCircle(cx, cy, r);
  d.drawCircle(cx, cy, r - 1);
  d.drawLine(cx, cy, cx, cy - r * 3 / 5);          // minute hand
  d.drawLine(cx, cy, cx + r / 2, cy + r / 6);      // hour hand
  d.drawDisc(cx, cy, 1);
}

inline void iconStopwatch(U8G2& d, int cx, int cy, int S) {
  int r = S * 2 / 5, c = cy + S / 10;
  d.drawCircle(cx, c, r);
  d.drawCircle(cx, c, r - 1);
  d.drawBox(cx - S / 10, cy - S / 2, S / 5 + 1, S / 5);   // crown button
  d.drawLine(cx, c, cx + r / 2, c - r / 2);               // hand
  d.drawDisc(cx, c, 1);
}

inline void iconDino(U8G2& d, int cx, int cy, int S) {
  d.drawBox(cx, cy - S / 2, S / 2, S / 4);                          // head
  d.drawBox(cx - S / 4, cy - S / 4, S / 2, S * 5 / 12);              // neck + body
  d.drawTriangle(cx - S / 4, cy - S / 8, cx - S / 2, cy - S / 4, cx - S / 4, cy + S / 8);   // tail
  int lw = S / 8 < 2 ? 2 : S / 8;
  d.drawBox(cx - S / 6, cy + S / 6, lw, S / 3);                      // legs
  d.drawBox(cx + S / 12, cy + S / 6, lw, S / 3);
  d.drawHLine(cx - S / 2, cy + S / 2, S);                            // ground
  if (S >= 24) { d.setDrawColor(0); d.drawPixel(cx + S / 4, cy - S * 3 / 8); d.setDrawColor(1); }  // eye
}

inline void iconMotion(U8G2& d, int cx, int cy, int S) {   // bubble level
  int r = S / 2, g = S / 6;
  d.drawCircle(cx, cy, r);
  d.drawLine(cx - r, cy, cx - g, cy);
  d.drawLine(cx + g, cy, cx + r, cy);
  d.drawLine(cx, cy - r, cx, cy - g);
  d.drawLine(cx, cy + g, cx, cy + r);
  d.drawDisc(cx + S / 8, cy - S / 10, S / 8 < 1 ? 1 : S / 8);
}

inline void iconAssistant(U8G2& d, int cx, int cy, int S) {   // speech bubble with three dots
  int w = S, h = S * 3 / 4, x = cx - w / 2, y = cy - S / 2;
  d.drawRFrame(x, y, w, h, S / 6);
  d.drawRFrame(x + 1, y + 1, w - 2, h - 2, S / 6 > 1 ? S / 6 - 1 : 1);
  d.drawTriangle(x + w / 4, y + h - 2, x + w / 4 + S / 5, y + h - 2, x + w / 4, y + h + S / 5);   // tail
  int r = S / 12 < 1 ? 1 : S / 12;
  for (int i = -1; i <= 1; i++) d.drawDisc(cx + i * (S / 4), y + h / 2, r);
}

inline void iconSettings(U8G2& d, int cx, int cy, int S) {   // gear
  int r = S * 3 / 10, t = S / 2;
  d.drawCircle(cx, cy, r);
  d.drawCircle(cx, cy, r > 3 ? r / 3 : 1);
  for (int i = 0; i < 8; i++) {                                   // 8 teeth
    float a = i * 0.7853982f;
    int x1 = cx + (int)(cosf(a) * r), y1 = cy + (int)(sinf(a) * r);
    int x2 = cx + (int)(cosf(a) * t), y2 = cy + (int)(sinf(a) * t);
    d.drawLine(x1, y1, x2, y2);
    d.drawLine(x1 + 1, y1, x2 + 1, y2);
  }
}

inline void iconGeneric(U8G2& d, int cx, int cy, int S) {   // used when an app has no icon
  d.drawRFrame(cx - S / 2, cy - S / 2, S, S, S / 5);
  d.drawDisc(cx, cy, S / 8 < 1 ? 1 : S / 8);
}