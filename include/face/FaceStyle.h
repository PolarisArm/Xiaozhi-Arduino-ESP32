#pragma once
#include <U8g2lib.h>
#include "Look.h"

// A face renderer. The apps never draw eyes themselves: they ease a Look toward the target of the current
// emotion and ask the active FaceStyle to draw it. To make a new face, derive from FaceStyle, implement draw(),
// and register it (see Faces.h and docs/EMOTIONS_AND_FACES.md).
class FaceStyle {
 public:
  Look cur;                                   // what is drawn right now
  virtual ~FaceStyle() {}

  virtual void snap(const Look& t) { cur = t; }
  virtual void step(const Look& target, float k, float kSlow) { cur.approach(target, k, kSlow); }

  // blink: 0..1 (1 = closed)   bounce: vertical offset in px   fx: FX_ flags (Emotions.h)   text: bottom line or nullptr
  virtual void draw(U8G2& d, unsigned long now, float blink, int bounce, uint8_t fx, const char* text) = 0;
};
