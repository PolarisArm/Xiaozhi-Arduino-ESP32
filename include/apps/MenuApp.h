#pragma once
#include "../App.h"
#include "config.h"

/***
 * The philosophy: "everything is an App"
 * The design rests on one idea: the main loop should not know what any screen does. It only knows the App interface:
 * onEnter()  onExit()  onButton(e)  update(now)  draw(d, now)
 *  */ 


// Icon carousel. single = next, double = previous, long press = open the centered app.
// The menu starts on the app you came from, so a long press again just goes back.
class MenuApp : public App {
 public:
  MenuApp(const AppEntry* items, uint8_t count) : _items(items), _n(count) {}

  void onEnter() override {
    App* last = appManager.last();
    for (uint8_t i = 0; i < _n; i++) {
      if (_items[i].app == last) { _target = i; _pos = i; break; }   // start on current app, no slide
    }
  }

  void onButton(Btn e) override {
    switch (e) {
      case B_SINGLE: _target++; break;
      case B_DOUBLE: _target--; break;
      case B_LONG:   appManager.launch(_items[wrap(_target)].app); break;
      default: break;
    }
  }

  void draw(U8G2& d, unsigned long) override {
    const int SPACING = 46, CY = MENU_ICON_Y;

    _pos += (_target - _pos) * 0.3f;                 // slide toward the selection
    if (fabsf(_target - _pos) < 0.01f) _pos = _target;

    int base = (int)floorf(_pos);
    for (int j = base - 2; j <= base + 3; j++) {
      float dx = (j - _pos) * SPACING;
      float a = fabsf(dx) / SPACING;
      if (a > 1) a = 1;
      int S = 14 + (int)(14 * (1 - a));              // 14 px far away, 28 px when centered
      int cx = 64 + (int)dx;
      if (cx < -S || cx > 128 + S) continue;

      const AppEntry& it = _items[wrap(j)];
      d.setDrawColor(1);
      if (it.icon) it.icon(d, cx, CY, S); else iconGeneric(d, cx, CY, S);
      if (fabsf(dx) < 8) d.drawRFrame(cx - S / 2 - 5, CY - S / 2 - 5, S + 10, S + 10, 6);   // selection tile
    }

    d.setFont(u8g2_font_7x13B_tr);                   // name of the nearest app
    drawCentered(d, MENU_LABEL_Y, _items[wrap((int)floorf(_pos + 0.5f))].name);

    int sel = wrap(_target);                         // page dots
    int x0 = 64 - (_n - 1) * 4;
    for (int i = 0; i < _n; i++) {
      if (i == sel) d.drawDisc(x0 + i * 8, MENU_DOTS_Y, 1); else d.drawPixel(x0 + i * 8, MENU_DOTS_Y);
    }
  }

 private:
  const AppEntry* _items;
  int _n;
  int _target = 0;      // grows/shrinks without limit; wrap() maps it to an item
  float _pos = 0;       // eased position that follows _target

  int wrap(int i) const { return ((i % _n) + _n) % _n; }
};