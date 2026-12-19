#pragma once
#include <Arduino.h>
#include <U8g2lib.h>
#include "Button.h"
#include "Mpu.h"
#include "ui/Icons.h"

// Every screen/feature is an App. Implement the hooks you need.
class App {
 public:
  virtual ~App() {}
  virtual void onEnter() {}                       // app became active
  virtual void onExit() {}                        // app is being left
  virtual bool wantsRawPress() { return false; }  // true = instant B_PRESS events (games), no click counting
  virtual void onButton(Btn e) {}                 // B_SINGLE / B_DOUBLE / B_TRIPLE (B_LONG opens the menu globally), B_PRESS in raw mode
  virtual void onMotion(MotionEvent e, float arg) {}   // fall / shake events, only the active app gets them
  virtual void update(unsigned long now) {}       // called every loop, keep it non-blocking
  virtual void draw(U8G2& d, unsigned long now) = 0;  // called ~30x/s, screen is already cleared
};

struct AppEntry { const char* name; App* app; IconFn icon; };   // icon may be left out (generic icon)

class AppManager {
 public:
  void begin(App* menu, App* home) { _menu = menu; _last = home; launch(home); }
  App* current() { return _cur; }
  App* last()    { return _last; }   // app that was active before the menu opened

  void launch(App* a) {
    if (_cur) _cur->onExit();
    _cur = a;
    _cur->onEnter();
  }
  void openMenu()  { if (_cur == _menu) return; _last = _cur; launch(_menu); }

  // Long press anywhere opens the menu; everything else goes to the active app.
  void handle(Btn e) {
    if (e == B_LONG && _cur != _menu) openMenu();
    else _cur->onButton(e);
  }

 private:
  App *_cur = nullptr, *_menu = nullptr, *_last = nullptr;
};

extern AppManager appManager;   // defined in main.cpp

// Time comparisons that keep working when millis() wraps around (every 49.7 days).
// Use these instead of  now >= t  /  now < t.
inline bool timeReached(unsigned long now, unsigned long t) { return (long)(now - t) >= 0; }   // now is at or after t
inline bool timePassed(unsigned long now, unsigned long t)  { return (long)(now - t) > 0; }    // now is after t

inline void drawCentered(U8G2& d, int baselineY, const char* s) {
  d.drawStr((128 - d.getStrWidth(s)) / 2, baselineY, s);
}
