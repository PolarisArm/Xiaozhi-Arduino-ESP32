#pragma once
#include <Arduino.h>
#include "config.h"

// B_PRESS only appears in raw mode (see poll): fires the instant the button is pressed.
enum Btn { B_NONE, B_SINGLE, B_DOUBLE, B_TRIPLE, B_LONG, B_PRESS };

// One push button -> single / double / triple / long press events.
// Call poll() every loop; it returns B_NONE most of the time.
// poll(true) = raw mode for games: B_PRESS instantly on press, no double/triple click
// detection (so no 300 ms wait); B_LONG still works.
class Button {
 public:
  void begin() { pinMode(BUTTON_PIN, INPUT_PULLUP); }

  Btn poll(bool raw = false) {
    unsigned long now = millis();
    bool reading = digitalRead(BUTTON_PIN);

    switch (_state) {
      case S_IDLE:
        if (reading == LOW) { _debounceT = now; _state = S_DEBOUNCE_PRESS; }
        break;

      case S_DEBOUNCE_PRESS:
        if (reading == HIGH) {
          _state = _clicks ? S_WAIT : S_IDLE;   // bounce: keep pending clicks
        } else if (now - _debounceT >= DEBOUNCE_MS) {
          _pressT = now;
          _longDone = false;
          _state = S_PRESSED;
          if (raw) return B_PRESS;
        }
        break;

      case S_PRESSED:
        if (!_longDone && now - _pressT >= LONG_PRESS_MS) {
          _longDone = true;
          _clicks = 0;
          return B_LONG;
        }
        if (reading == HIGH) { _debounceT = now; _state = S_DEBOUNCE_RELEASE; }
        break;

      case S_DEBOUNCE_RELEASE:
        if (reading == LOW) {
          _state = S_PRESSED;
        } else if (now - _debounceT >= DEBOUNCE_MS) {
          if (_longDone || raw) {
            _clicks = 0;
            _state = S_IDLE;
          } else {
            _clicks++;
            _clickT = now;
            _state = S_WAIT;
          }
        }
        break;

      case S_WAIT:
        if (reading == LOW) {
          _debounceT = now;
          _state = S_DEBOUNCE_PRESS;
        } else if (now - _clickT >= MULTI_CLICK_GAP_MS) {
          int c = _clicks;
          _clicks = 0;
          _state = S_IDLE;
          return c == 1 ? B_SINGLE : (c == 2 ? B_DOUBLE : B_TRIPLE);
        }
        break;
    }
    return B_NONE;
  }

 private:
  enum State { S_IDLE, S_DEBOUNCE_PRESS, S_PRESSED, S_DEBOUNCE_RELEASE, S_WAIT };
  State _state = S_IDLE;
  unsigned long _debounceT = 0, _pressT = 0, _clickT = 0;
  bool _longDone = false;
  int _clicks = 0;
};
