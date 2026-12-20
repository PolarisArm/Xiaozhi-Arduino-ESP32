#pragma once
#include <string.h>
#include "Face.h"

// ---------------------------------------------------------------------------
// FACE REGISTRY. The firmware ships one face, "eyes" (Face.h). More faces are added with registerFace()
// from include/face/Custom.h; FACE_STYLE in app/app_config.h picks the one that is used.
// ---------------------------------------------------------------------------
typedef FaceStyle* (*FaceFactory)();           // returns a new face (the app keeps it for good)

#define MAX_FACES 8

struct FaceEntry { const char* name; FaceFactory make; };
struct FaceTable { FaceEntry e[MAX_FACES]; uint8_t n = 0; const char* active = "eyes"; };

inline FaceStyle* makeEyesFace() { return new Face(); }

inline FaceTable& faceTable() {
  static FaceTable t;
  static bool init = false;
  if (!init) { init = true; t.e[0].name = "eyes"; t.e[0].make = makeEyesFace; t.n = 1; }
  return t;
}

// Adds a face (or replaces the factory of a face with the same name). false = the table is full.
inline bool registerFace(const char* name, FaceFactory make) {
  FaceTable& t = faceTable();
  for (uint8_t i = 0; i < t.n; i++) if (!strcmp(t.e[i].name, name)) { t.e[i].make = make; return true; }
  if (t.n >= MAX_FACES) return false;
  t.e[t.n].name = name;
  t.e[t.n].make = make;
  t.n++;
  return true;
}

// Chooses the face the apps use. false = no face with that name (the current one stays).
inline bool setActiveFace(const char* name) {
  FaceTable& t = faceTable();
  for (uint8_t i = 0; i < t.n; i++) if (!strcmp(t.e[i].name, name)) { t.active = t.e[i].name; return true; }
  return false;
}

// Used by the apps: a new instance of the active face.
inline FaceStyle* makeFace() {
  FaceTable& t = faceTable();
  for (uint8_t i = 0; i < t.n; i++) if (!strcmp(t.e[i].name, t.active)) return t.e[i].make();
  return t.e[0].make();
}
