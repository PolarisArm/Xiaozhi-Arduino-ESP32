#pragma once

// Everything the renderer needs to draw the face. An emotion (see Emotions.h) is just a set
// of values for these numbers. The face never jumps: its current Look eases toward the target Look.
// All sizes are pixels on the 128x64 screen.
struct Look {
  // the two eyes
  float eyeW = 30, eyeH = 32;          // size of one eye
  float rTop = 10, rBot = 8;           // corner radius of the upper and the lower corners
  float gap = 22;                      // space between the eyes
  float offX = 0, offY = 0;            // shift of both eyes
  float shake = 0;                     // sideways trembling (px)

  // pupil: a black disc with a small white shine
  float pupil = 6;                     // radius, 0 = no pupil
  float lookX = 0.7f, lookY = -0.7f;   // where the pupils look, -1..1 (the eyes also move a little)

  // lids and eye shapes
  float lid = 0;                       // upper lid, 0..1 of the eye height
  float slant = 0;                     // upper lid tilt in px: + angry, - sad
  float cheek = 0;                     // 0..1 lower lid pushes up, the eye becomes an arch  ^
  float winkL = 0, winkR = 0;          // 0..1 the eye becomes a bowl  U  (wink)

  // eyes replaced by something else
  float heart = 0, spiral = 0;         // 0..1

  // k = speed of shape changes, kSlow = speed of looking around (0..1 per step, higher = faster)
  void approach(const Look& t, float k, float kSlow) {
    eyeW += (t.eyeW - eyeW) * k;   eyeH += (t.eyeH - eyeH) * k;
    rTop += (t.rTop - rTop) * k;   rBot += (t.rBot - rBot) * k;
    gap += (t.gap - gap) * k;      shake += (t.shake - shake) * k;
    pupil += (t.pupil - pupil) * k;
    lid += (t.lid - lid) * k;      slant += (t.slant - slant) * k;
    cheek += (t.cheek - cheek) * k;
    winkL += (t.winkL - winkL) * k; winkR += (t.winkR - winkR) * k;
    offX += (t.offX - offX) * kSlow; offY += (t.offY - offY) * kSlow;
    lookX += (t.lookX - lookX) * kSlow; lookY += (t.lookY - lookY) * kSlow;
    heart += (t.heart - heart) * kSlow; spiral += (t.spiral - spiral) * kSlow;
  }
};