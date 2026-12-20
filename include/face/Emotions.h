#pragma once
#include <stdint.h>
#include "Look.h"

// ---------------------------------------------------------------------------
// EMOTIONS. To change how an emotion looks, edit its case in preset() below.
// To add one: add it to enum Emo, give it a case in preset(), trigger it with feel(...) in BuddyApp.h.
// ---------------------------------------------------------------------------
enum Emo {
  E_IDLE,       // normal, glances around
  E_HAPPY,      // ^ ^
  E_LOVE,       // heart eyes
  E_ANGRY,      // glare
  E_SAD,        // droopy, tear
  E_SLEEPY,     // half closed
  E_SLEEP,      // closed, zzz
  E_DIZZY,      // spiral eyes
  E_SCARED,     // oh no / help
  E_OOH,        // big shiny eyes (extreme tilt, startup)
  E_SQUINT,     // idle action
  E_THINK,      // idle action
  E_YAWN,       // idle action
  E_WINK,       // idle action
  E_COUNT       // not an emotion: how many built-in ones there are. Custom emotions are numbered after it
};

// small drawings on top of the face
enum { FX_NONE = 0, FX_TEAR = 1, FX_SWEAT = 2, FX_STARS = 4, FX_ZZZ = 8, FX_ANGER = 16, FX_HEARTS = 32, FX_SPARKLE = 64 };

class U8G2;
typedef void (*MiniFaceFn)(U8G2& d, int cx, int cy);   // small drawing in the chat header: a 20 x 9 px box around cx, cy

struct Preset {
  Look look;                     // how the face looks
  uint8_t fx = FX_NONE;          // drawings on top
  const char* text = nullptr;    // text at the bottom of the screen
  bool glance = false;           // the pupils wander / follow the tilt (only the normal face)
  bool timed = false;            // true: lasts ms, then back to normal. false: stays until something changes it
  bool idleAction = false;       // a small random action while idle
  unsigned long ms = 0;          // how long a timed emotion lasts
  float ease = 0;                // transition speed: 0 = normal, 2 = twice as fast, 0.5 = slower
  MiniFaceFn mini = nullptr;     // optional small face for the chat header (nullptr = the normal small face)
};

inline Preset builtinPreset(Emo e) {
  Preset p;                      // start from the neutral face (see Look.h for the defaults)
  Look& L = p.look;
  switch (e) {
    case E_IDLE:
      p.glance = true;
      break;
    case E_HAPPY:
      L.eyeH = 30; L.cheek = 1; L.pupil = 0; L.lookX = 0; L.lookY = 0;
      p.fx = FX_SPARKLE; p.timed = true; p.ms = 2000;
      break;
    case E_LOVE:
      L.heart = 1; L.pupil = 0; L.lookX = 0; L.lookY = 0;
      p.fx = FX_HEARTS; p.timed = true; p.ms = 3000;
      break;
    case E_ANGRY:
      L.eyeH = 24; L.rTop = 4; L.slant = 12; L.pupil = 4; L.lookX = 0; L.lookY = 0.2f; L.shake = 1.0f;
      p.fx = FX_ANGER; p.text = "DON'T DO IT AGAIN!"; p.timed = true; p.ms = 2500;
      break;
    case E_SAD:                  // chosen when nobody touches it for a while
      L.eyeH = 28; L.rTop = 12; L.slant = -9; L.pupil = 8; L.lookX = 0; L.lookY = 0.6f;
      p.fx = FX_TEAR;
      break;
    case E_SLEEPY:               // chosen when nobody touches it for a while
      L.eyeH = 28; L.lid = 0.45f; L.lookX = 0; L.lookY = 0.4f;
      break;
    case E_SLEEP:                // chosen when nobody touches it for a long while
      L.eyeH = 3; L.rTop = 1; L.rBot = 1; L.pupil = 0; L.lookX = 0; L.lookY = 0;
      p.fx = FX_ZZZ;
      break;
    case E_DIZZY:
      L.spiral = 1; L.pupil = 0; L.lookX = 0; L.lookY = 0;
      p.fx = FX_STARS; p.timed = true; p.ms = 2500;
      break;
    case E_SCARED:
      L.eyeW = 32; L.eyeH = 36; L.slant = -6; L.pupil = 3; L.lookX = 0; L.lookY = 0; L.shake = 2.5f;
      p.fx = FX_SWEAT; p.timed = true; p.ms = 1500;
      break;
    case E_OOH:
      L.eyeW = 32; L.eyeH = 38; L.rTop = 12; L.rBot = 12; L.pupil = 10; L.lookX = 0.3f; L.lookY = -0.3f;
      p.fx = FX_SPARKLE;
      break;
    case E_SQUINT:
      L.eyeW = 32; L.eyeH = 12; L.rTop = 5; L.rBot = 5; L.pupil = 0;
      p.timed = true; p.idleAction = true; p.ms = 800;
      break;
    case E_THINK:
      L.eyeH = 28; L.lookX = 0.9f; L.lookY = -1.0f;
      p.timed = true; p.idleAction = true; p.ms = 1600;
      break;
    case E_YAWN:
      L.eyeH = 8; L.rTop = 4; L.rBot = 4; L.pupil = 0;
      p.timed = true; p.idleAction = true; p.ms = 1800;
      break;
    case E_WINK:
      L.winkL = 1;
      p.timed = true; p.idleAction = true; p.ms = 900;
      break;
    default:
      break;
  }
  return p;
}

// ---------------------------------------------------------------------------
// CUSTOM EMOTIONS. registerEmotion() adds one at run time (from include/face/Custom.h), so no app has to change.
// ---------------------------------------------------------------------------
#define MAX_CUSTOM_EMOTIONS 16

struct CustomEmotion { const char* name; Preset preset; };
inline CustomEmotion* customEmotionTable() { static CustomEmotion t[MAX_CUSTOM_EMOTIONS]; return t; }
inline uint8_t& customEmotionCount() { static uint8_t n = 0; return n; }

// Returns the new emotion, or E_IDLE when the table is full.
inline Emo registerEmotion(const char* name, const Preset& p) {
  uint8_t& n = customEmotionCount();
  if (n >= MAX_CUSTOM_EMOTIONS) return E_IDLE;
  customEmotionTable()[n].name = name;
  customEmotionTable()[n].preset = p;
  return (Emo)(E_COUNT + n++);
}

// The face data of any emotion, built-in or custom (an unknown number gives the neutral face).
inline Preset preset(Emo e) {
  int i = (int)e - (int)E_COUNT;
  if (i < 0) return builtinPreset(e);
  if (i < (int)customEmotionCount()) return customEmotionTable()[i].preset;
  return builtinPreset(E_IDLE);
}

inline float easeOf(Emo e) {                  // transition speed multiplier of an emotion (1 = normal)
  float x = preset(e).ease;
  return x > 0 ? x : 1.0f;
}

inline const char* emotionName(Emo e) {
  static const char* const names[E_COUNT] = {"idle", "happy", "love", "angry", "sad", "sleepy", "sleep",
                                             "dizzy", "scared", "ooh", "squint", "think", "yawn", "wink"};
  int i = (int)e;
  if (i >= 0 && i < (int)E_COUNT) return names[i];
  i -= (int)E_COUNT;
  if (i < (int)customEmotionCount()) return customEmotionTable()[i].name;
  return "?";
}

// ---------------------------------------------------------------------------
// STARTUP ANIMATION. A list of steps: at that time the face switches to that emotion.
// A press skips it. Turn it off with BOOT_ANIMATION 0 in config.h.
// ---------------------------------------------------------------------------
struct BootStep {
  uint16_t at;             // ms after start
  Emo emo;                 // emotion to show
  bool useLook;            // true: use lookX / lookY below instead of the emotion's own look
  float lookX, lookY;
  bool blink;              // blink at the start of this step
  bool fx;                 // show the emotion's drawings (zzz, sparkles...)
  const char* text;        // text at the bottom
};

static const BootStep BOOT_SCRIPT[] = {
  {    0, E_SLEEP, false, 0,     0, false, false, nullptr  },   // a thin line on each side, like a screen turning on
  {  800, E_OOH,   false, 0,     0, false, true,  nullptr  },   // the eyes pop open
  { 1500, E_IDLE,  true, -0.9f,  0, false, false, nullptr  },   // look left
  { 2050, E_IDLE,  true,  0.9f,  0, false, false, nullptr  },   // look right
  { 2600, E_IDLE,  true,  0,     0, true,  false, nullptr  },   // look at you, blink
  { 3000, E_HAPPY, false, 0,     0, false, true,  "HELLO!" },   // greeting
};
static const unsigned long BOOT_END_MS = 4200;