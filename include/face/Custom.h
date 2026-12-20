#pragma once
#include "EmotionMap.h"
#include "Faces.h"

// ---------------------------------------------------------------------------
// YOUR OWN EMOTIONS, FACES AND XIAOZHI LINKS GO HERE. Nothing else has to change.
// main.cpp calls registerCustomAssets() once in setup(). Complete examples: docs/EMOTIONS_AND_FACES.md
//
//   Preset p;                                   // start from the neutral face
//   p.look.eyeH = 36; p.look.pupil = 9;         // shape the eyes (all fields: Look.h)
//   p.fx = FX_SPARKLE; p.timed = true; p.ms = 2000;
//   Emo excited = registerEmotion("excited", p);
//   linkXiaozhiEmotion("laughing", excited);    // Xiaozhi's "laughing" now shows this face
//
//   registerFace("dots", makeDotsFace);         // a FaceStyle of your own; then set FACE_STYLE "dots" in app_config.h
// ---------------------------------------------------------------------------
inline void registerCustomAssets() {
  // (empty on purpose: the built-in emotions and the "eyes" face are used as they are)
}
