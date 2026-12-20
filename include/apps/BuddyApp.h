#pragma once
#include "../App.h"
#include "../face/Face.h"
#include "../face/Faces.h"
#include "../face/Emotions.h"

// The buddy. This file is the BEHAVIOR: what makes it feel what. How each emotion LOOKS is in
// face/Emotions.h, how the face is DRAWN is in face/Face.h.
//
//   startup           eyes grow from a line, pop open, look around, blink, "HELLO!" (a press skips it)
//   single click      happy          (3 single clicks within 4 s: angry)
//   double click      love
//   triple click      dizzy
//   any press         surprise bounce
//   falling           scared "OH NO!", landing "HELP!", then dizzy "OUCH..."
//   shaken            dizzy while shaken, then angry "DON'T DO IT AGAIN!" for 3 s
//   tilted            pupils look the way it leans (after a dead band), extreme tilt: oooooh
//   nobody around     sad after 25 s, sleepy after 45 s, asleep after 60 s (any press wakes it)
//   idle              blinks (1 in 5 double), glances, and every 5-10 s a squint, thinking, yawn or wink
class BuddyApp : public App {
 public:
  BuddyApp() {
    _nextBlink = 2500;
    _nextAction = 6000;
  }

  void onEnter() override {
    unsigned long now = millis();
    _lastActivity = now;
    if (BOOT_ANIMATION && !_bootDone && !_booting) { _booting = true; _bootStart = now; _bootStep = -1; }
    if (_emo == E_SLEEP) { _emo = E_IDLE; _text = nullptr; pop(now); }
  }

  void onButton(Btn e) override {
    unsigned long now = millis();
    if (_booting) { endBoot(now); return; }          // a press skips the startup animation
    _lastActivity = now;
    bounce();
    pop(now);
    if (_emo == E_SLEEP) { _emo = E_IDLE; _text = nullptr; return; }   // a press only wakes it

    switch (e) {
      case B_SINGLE:
        if (now - _pokeStart > 4000) { _pokeStart = now; _pokes = 0; }
        if (++_pokes >= 3) { feel(E_ANGRY); _pokes = 0; }
        else               { feel(E_HAPPY); }
        break;
      case B_DOUBLE: feel(E_LOVE);  break;
      case B_TRIPLE: feel(E_DIZZY); break;
      default: break;
    }
  }

  // Events from the MPU6500 (see Mpu.h). Only arrive while the Buddy screen is active.
  void onMotion(MotionEvent e, float arg) override {
    if (_booting) return;
    _lastActivity = millis();                        // being moved wakes it up
    switch (e) {
      case MO_FREEFALL:                              // it is falling: scared
        feel(E_SCARED, 0, "OH NO!");
        break;
      case MO_IMPACT:                                // it landed: help, then dizzy (see updateEmotion)
        feel(E_SCARED, 0, "HELP!");
        _afterScared = true;
        _bounceV = -6.0f;
        break;
      case MO_SHAKE_START:                           // being shaken: dizzy (kept alive in updateEmotion)
        feel(E_DIZZY, 600);
        break;
      case MO_SHAKE_END:                             // stopped shaking: now it is angry
        if (_emo != E_SCARED) feel(E_ANGRY, 3000);
        break;
      default: break;
    }
  }

  void update(unsigned long now) override {
    if (now - _lastStep < 33) return;                // run the animation at ~30 Hz
    _lastStep = now;

    if (_booting) {
      updateBoot(now);
      updateBlink(now, false);
    } else {
      updateEmotion(now);
      updateTilt(now);
      updateLife(now);
      updateBlink(now, true);
    }

    // the face eases toward the target look (faster during the startup animation)
    float ease = easeOf(effectiveEmo());                 // some emotions change faster or slower
    face().step(targetLook(now), fminf(1.0f, (_booting ? 0.35f : 0.28f) * ease), fminf(1.0f, (_booting ? 0.3f : 0.2f) * ease));

    _bounceV += 0.9f;                                // bounce physics (px, y grows downward)
    _bounceY += _bounceV;
    if (_bounceY >= 0) {
      _bounceY = 0;
      _bounceV = (_bounceV > 1.5f) ? -_bounceV * 0.35f : 0;
    }
  }

  void draw(U8G2& d, unsigned long now) override {
    Emo e = effectiveEmo();
    uint8_t fx = (_booting && !_bootFx) ? (uint8_t)FX_NONE : preset(e).fx;
    const char* text = (e == E_OOH && !_booting) ? "OOOOH!" : _text;
    face().draw(d, now, blinkAmt(now), (int)_bounceY, fx, text);
  }

 private:
  FaceStyle* _f = nullptr;
  FaceStyle& face() {                                  // the active face, created the first time it is needed
    if (!_f) {
      _f = makeFace();
      _f->snap(preset(E_IDLE).look);
      if (BOOT_ANIMATION) { _f->cur.eyeW = 0; _f->cur.eyeH = 2; }   // the startup animation grows the eyes from nothing
    }
    return *_f;
  }

  // --- the current emotion ---
  Emo _emo = E_IDLE;
  const char* _text = nullptr;                       // text at the bottom of the screen
  unsigned long _until = 0;                          // when a timed emotion ends
  bool _afterScared = false;                         // after "HELP!" comes the dizziness

  unsigned long _lastActivity = 0, _lastStep = 0, _popUntil = 0;
  int _pokes = 0;
  unsigned long _pokeStart = 0;

  // --- blinking, glancing, idle actions ---
  unsigned long _blinkStart = 0, _blinkDur = 150, _nextBlink = 0;
  int _blinksLeft = 0;
  unsigned long _nextAction = 0, _nextGlance = 2000;
  float _glX = 0.7f, _glY = -0.7f;

  // --- bounce ---
  float _bounceY = 0, _bounceV = 0;

  // --- tilt ---
  float _tiltX = 0, _tiltY = 0;                      // -1..1 (0 inside the dead band), eased
  bool _extreme = false, _ooh = false;
  unsigned long _extremeSince = 0;

  // --- startup animation ---
  bool _booting = false, _bootDone = false, _bootUseLook = false, _bootFx = true;
  unsigned long _bootStart = 0;
  int _bootStep = -1;
  float _bootLX = 0, _bootLY = 0;

  // ---------------------------------------------------------------- emotions
  // Switch to an emotion. ms = how long it lasts (0 = the preset's time), text = bottom line (nullptr = preset's text).
  void feel(Emo e, unsigned long ms = 0, const char* text = nullptr) {
    Preset p = preset(e);
    _emo = e;
    _until = millis() + (ms ? ms : p.ms);
    _text = text ? text : p.text;
    _afterScared = false;
  }

  Emo effectiveEmo() const { return (_emo == E_IDLE && _ooh) ? E_OOH : _emo; }

  void updateEmotion(unsigned long now) {
    if (_emo == E_DIZZY && mpu.shaking) _until = now + 600;          // stays dizzy for as long as the sensor says it is shaken

    if (preset(_emo).timed && timePassed(now, _until)) {                        // a reaction is over
      if (_emo == E_YAWN) startBlink(now, 400, 1);                   // slow blink after a yawn
      if (_emo == E_SCARED && _afterScared) feel(E_DIZZY, 2500, "OUCH...");
      else { _emo = E_IDLE; _text = nullptr; }
    }

    if (!preset(_emo).timed) {                                       // no reaction going on: follow how long nobody touched it
      unsigned long idle = now - _lastActivity;
      _emo = idle > 60000 ? E_SLEEP : idle > 45000 ? E_SLEEPY : idle > 25000 ? E_SAD : E_IDLE;
      _text = nullptr;
    }
  }

  // ---------------------------------------------------------------- life: glances and small idle actions
  bool isTilted() const { return fabsf(_tiltX) > 0.05f || fabsf(_tiltY) > 0.05f; }

  void updateLife(unsigned long now) {
    bool tilted = isTilted();
    if (tilted && preset(_emo).idleAction) { _emo = E_IDLE; _text = nullptr; }   // tilting cancels a small idle action

    if (_emo == E_IDLE && !tilted && timeReached(now, _nextAction)) {
      static const Emo actions[4] = {E_SQUINT, E_THINK, E_YAWN, E_WINK};
      Emo a = actions[random(0, 4)];
      feel(a);
      _nextAction = now + preset(a).ms + random(5000, 10000);
    }

    if (timeReached(now, _nextGlance)) {                                        // pupils wander
      static const float spots[6][2] = {{0.7f, -0.7f}, {0.7f, -0.7f}, {-0.7f, -0.5f}, {0, 0}, {0.8f, 0.3f}, {-0.8f, 0.2f}};
      int i = random(0, 6);
      _glX = spots[i][0];
      _glY = spots[i][1];
      _nextGlance = now + random(1500, 4000);
    }
  }

  // ---------------------------------------------------------------- blinking
  void startBlink(unsigned long now, unsigned long dur, int count) {
    _blinkStart = now; _blinkDur = dur; _blinksLeft = count - 1;
  }

  float blinkAmt(unsigned long now) const {
    if (!_blinkStart || !timeReached(now, _blinkStart)) return 0;
    unsigned long t = now - _blinkStart;
    if (t >= _blinkDur) return 0;
    return 1.0f - fabsf(1.0f - 2.0f * (float)t / _blinkDur);
  }

  void updateBlink(unsigned long now, bool allowNew) {
    if (_blinkStart && timeReached(now, _blinkStart + _blinkDur)) {
      if (_blinksLeft > 0) { _blinksLeft--; _blinkStart = now + 40; }
      else                 { _blinkStart = 0; }
    }
    if (allowNew && !_blinkStart && timeReached(now, _nextBlink) && _emo != E_SLEEP) {   // 1 in 5 is a double blink
      bool sleepy = (_emo == E_SLEEPY);
      startBlink(now, sleepy ? 450 : 150, random(0, 5) == 0 ? 2 : 1);
      _nextBlink = now + (sleepy ? random(1500, 3000) : random(2000, 5000));
    }
  }

  // ---------------------------------------------------------------- tilt (from the motion sensor)
  static float tiltAmount(float g) {                                 // g = acceleration along one axis, -1..1
    if (g > 1) g = 1;
    if (g < -1) g = -1;
    float deg = asinf(g) * 57.29578f;
    float a = fabsf(deg);
    if (a < TILT_DEADBAND_DEG) return 0;                             // dead band
    float t = (a - TILT_DEADBAND_DEG) / (TILT_EXTREME_DEG - TILT_DEADBAND_DEG);
    if (t > 1) t = 1;
    return deg < 0 ? -t : t;
  }

  void updateTilt(unsigned long now) {
    if (!mpu.found) { _tiltX = _tiltY = 0; _extreme = _ooh = false; return; }
    if (!mpu.falling && !mpu.shaking && fabsf(mpu.mag - 1.0f) < 0.35f) {   // only while it is held still enough
      float sx = TILT_SWAP ? mpu.ax : mpu.ay;
      float sy = TILT_SWAP ? mpu.ay : mpu.ax;
      if (TILT_FLIP_X) sx = -sx;
      if (TILT_FLIP_Y) sy = -sy;
      _tiltX += (tiltAmount(sx) - _tiltX) * 0.2f;
      _tiltY += (tiltAmount(sy) - _tiltY) * 0.2f;
    }
    float m = fmaxf(fabsf(_tiltX), fabsf(_tiltY));
    if (!_extreme && m > 0.97f) { _extreme = true; _extremeSince = now; }
    else if (_extreme && m < 0.85f) _extreme = false;
    _ooh = _extreme && (now - _extremeSince < 4000);                 // oooooh lasts 4 s, then it gets used to it
    if (_ooh && _emo != E_IDLE && !preset(_emo).timed) _lastActivity = now;   // a big tilt wakes it up
  }

  // ---------------------------------------------------------------- startup animation
  void updateBoot(unsigned long now) {
    unsigned long t = now - _bootStart;
    int n = (int)(sizeof(BOOT_SCRIPT) / sizeof(BOOT_SCRIPT[0]));
    int idx = 0;
    for (int i = 0; i < n; i++) if (t >= BOOT_SCRIPT[i].at) idx = i;
    if (idx != _bootStep) {                                          // a new step starts
      _bootStep = idx;
      const BootStep& s = BOOT_SCRIPT[idx];
      _emo = s.emo;
      _text = s.text;
      _bootUseLook = s.useLook;
      _bootLX = s.lookX;
      _bootLY = s.lookY;
      _bootFx = s.fx;
      if (s.blink) startBlink(now, 160, 1);
    }
    if (t >= BOOT_END_MS) endBoot(now);
  }

  void endBoot(unsigned long now) {
    _booting = false;
    _bootDone = true;
    _bootUseLook = false;
    _emo = E_IDLE;
    _text = nullptr;
    _lastActivity = now;
    _nextBlink = now + 2000;
    _nextAction = now + 6000;
  }

  // ---------------------------------------------------------------- the target look for this moment
  Look targetLook(unsigned long now) {
    Emo e = effectiveEmo();
    Preset p = preset(e);
    Look L = p.look;
    if (p.glance) {                                                  // the normal face: pupils wander, or follow the tilt
      L.lookX = isTilted() ? _tiltX : _glX;
      L.lookY = isTilted() ? _tiltY : _glY;
    }
    if (e == E_OOH && isTilted()) { L.lookX = _tiltX; L.lookY = _tiltY; }   // oooooh: still looks the way it leans
    if (e == E_DIZZY) {                                              // the head sways in a circle
      L.offX = 3 * sinf(now / 300.0f);
      L.offY = 2 * cosf(now / 300.0f);
    }
    if (!timeReached(now, _popUntil)) { L.eyeH += 5; L.eyeW += 2; }               // surprise after a press
    if (_booting && _bootUseLook) { L.lookX = _bootLX; L.lookY = _bootLY; }
    return L;
  }

  void bounce() { _bounceV = -3.5f; }
  void pop(unsigned long now) { _popUntil = now + 350; }
};
