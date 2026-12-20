#pragma once
#include <string.h>
#include "Emotions.h"

// ---------------------------------------------------------------------------
// XIAOZHI EMOTION -> DESKBOT EMOTION. The ONE place where the mapping lives.
// Xiaozhi sends a name ("happy", "thinking"...) with every reply; DeskDisplay stores it and the Assistant app
// asks emotionFromXiaozhi() what face that is. An unknown or empty name gives XIAOZHI_DEFAULT_EMOTION.
// To change a link: edit its line. To link a new name (or a custom emotion): linkXiaozhiEmotion() in Custom.h.
// ---------------------------------------------------------------------------
#define XIAOZHI_DEFAULT_EMOTION E_IDLE

struct EmotionLink { const char* xiaozhi; Emo emo; };

static const EmotionLink XIAOZHI_EMOTION_TABLE[] = {
  // emotions Xiaozhi sends
  {"neutral",     E_IDLE},
  {"happy",       E_HAPPY},   {"laughing",  E_HAPPY},  {"funny",     E_HAPPY},  {"cool",      E_HAPPY},
  {"relaxed",     E_HAPPY},   {"delicious", E_HAPPY},  {"confident", E_HAPPY},
  {"loving",      E_LOVE},    {"kissy",     E_LOVE},
  {"winking",     E_WINK},
  {"sad",         E_SAD},     {"crying",    E_SAD},
  {"angry",       E_ANGRY},
  {"surprised",   E_OOH},     {"shocked",   E_OOH},
  {"thinking",    E_THINK},   {"confused",  E_THINK},
  {"embarrassed", E_SCARED},
  {"silly",       E_DIZZY},
  {"sleepy",      E_SLEEPY},
  // status icons Xiaozhi puts on its alerts
  {"cloud_slash", E_SAD},     {"circle_xmark", E_SAD}, {"microchip_ai", E_THINK}, {"triangle_exclamation", E_SCARED},
};

// links added at run time (they win over the table above)
#define MAX_EMOTION_LINKS 16
struct EmotionLinks { EmotionLink e[MAX_EMOTION_LINKS]; uint8_t n = 0; };
inline EmotionLinks& emotionLinks() { static EmotionLinks t; return t; }

// false = the link table is full
inline bool linkXiaozhiEmotion(const char* xiaozhi, Emo emo) {
  EmotionLinks& t = emotionLinks();
  for (uint8_t i = 0; i < t.n; i++) if (!strcmp(t.e[i].xiaozhi, xiaozhi)) { t.e[i].emo = emo; return true; }
  if (t.n >= MAX_EMOTION_LINKS) return false;
  t.e[t.n].xiaozhi = xiaozhi;
  t.e[t.n].emo = emo;
  t.n++;
  return true;
}

inline Emo emotionFromXiaozhi(const char* name) {
  if (!name || !*name) return XIAOZHI_DEFAULT_EMOTION;
  const EmotionLinks& t = emotionLinks();
  for (uint8_t i = 0; i < t.n; i++) if (!strcmp(t.e[i].xiaozhi, name)) return t.e[i].emo;
  for (unsigned i = 0; i < sizeof(XIAOZHI_EMOTION_TABLE) / sizeof(XIAOZHI_EMOTION_TABLE[0]); i++)
    if (!strcmp(XIAOZHI_EMOTION_TABLE[i].xiaozhi, name)) return XIAOZHI_EMOTION_TABLE[i].emo;
  return XIAOZHI_DEFAULT_EMOTION;
}
