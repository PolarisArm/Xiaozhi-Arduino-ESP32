# Emotions, faces and the Xiaozhi mapping

Everything below is implemented in `include/face/`. Not yet built or run on the device by me (host test of the mapping and registry only).

## Files

| File | Job |
|---|---|
| `Look.h` | the numbers that describe one face picture (eye size, pupils, lids, ...) |
| `Emotions.h` | built-in emotions (`enum Emo`), their `Preset`, and `registerEmotion()` for custom ones |
| `EmotionMap.h` | **the one table** Xiaozhi emotion name -> DeskBot emotion, plus `linkXiaozhiEmotion()` |
| `FaceStyle.h`, `Face.h` | `FaceStyle` = interface of a face renderer; `Face` = the built-in "eyes" face |
| `Faces.h` | face registry: `registerFace()`, `setActiveFace()`, `makeFace()` |
| `Custom.h` | **your file**: register your emotions, faces and links here |

The apps (`BuddyApp`, `AssistantApp`) never draw eyes themselves and never contain the mapping. They only ask:
`emotionFromXiaozhi(name)` for the emotion, `preset(emo)` for its data, and the active `FaceStyle` to draw.

## How a Xiaozhi emotion reaches the screen
1. Xiaozhi sends an emotion name with a reply (and a status icon name with alerts).
2. `DeskDisplay::SetEmotion()` stores it and raises `emotion_version`.
3. `AssistantApp` notices the new version (it checks about 10 times a second), calls `emotionFromXiaozhi()`, and switches to that emotion.
4. A timed emotion (`Preset::timed`) lasts `ms` and then falls back to the normal face; the others stay until the next change.
5. No name, an empty name or an unknown name gives `XIAOZHI_DEFAULT_EMOTION` (`E_IDLE`, the normal face). It never fails.

## Mapping table (identical to the table in `EmotionMap.h`)

| Xiaozhi name | DeskBot emotion | | Xiaozhi name | DeskBot emotion |
|---|---|---|---|---|
| neutral | `E_IDLE` | | surprised | `E_OOH` |
| happy | `E_HAPPY` | | shocked | `E_OOH` |
| laughing | `E_HAPPY` | | thinking | `E_THINK` |
| funny | `E_HAPPY` | | confused | `E_THINK` |
| cool | `E_HAPPY` | | embarrassed | `E_SCARED` |
| relaxed | `E_HAPPY` | | silly | `E_DIZZY` |
| delicious | `E_HAPPY` | | sleepy | `E_SLEEPY` |
| confident | `E_HAPPY` | | cloud_slash (alert icon) | `E_SAD` |
| loving | `E_LOVE` | | circle_xmark (alert icon) | `E_SAD` |
| kissy | `E_LOVE` | | microchip_ai (alert icon) | `E_THINK` |
| winking | `E_WINK` | | triangle_exclamation (alert icon) | `E_SCARED` |
| sad | `E_SAD` | | any other name, e.g. `link` | `E_IDLE` (default) |
| crying | `E_SAD` | | | |
| angry | `E_ANGRY` | | | |

These links reproduce what the old hard-coded code did; a host test checks every line.

## Built-in emotions
`E_IDLE` (glances around), `E_HAPPY`, `E_LOVE`, `E_ANGRY`, `E_SAD`, `E_SLEEPY`, `E_SLEEP`, `E_DIZZY`, `E_SCARED`, `E_OOH`,
plus the small idle actions `E_SQUINT`, `E_THINK`, `E_YAWN`, `E_WINK`. Each is a case in `builtinPreset()` (`Emotions.h`).

## What an emotion (`Preset`) defines
| Field | Meaning |
|---|---|
| `look` | the face picture (see `Look.h`) |
| `fx` | drawings on top: `FX_TEAR, FX_SWEAT, FX_STARS, FX_ZZZ, FX_ANGER, FX_HEARTS, FX_SPARKLE` (combine with `|`) |
| `text` | text line at the bottom (Buddy app) |
| `glance` | pupils wander / follow the tilt (normal face) |
| `timed`, `ms` | lasts `ms` milliseconds, then back to normal |
| `idleAction` | may be picked at random while idle (Buddy app) |
| `ease` | transition speed: 0 = normal, 2 = twice as fast, 0.5 = half as fast |
| `mini` | optional small drawing for the chat header of the Assistant app |

The default expression is `E_IDLE` (neutral) and `XIAOZHI_DEFAULT_EMOTION`. The face never jumps: it eases from the current look to the target look.

## Add a new emotion (no app file changes)
In `include/face/Custom.h`, inside `registerCustomAssets()`:
```cpp
Preset p;                                   // starts as the neutral face
p.look.eyeH = 36; p.look.eyeW = 32; p.look.pupil = 9; p.look.lookX = 0; p.look.lookY = -0.2f;
p.fx = FX_SPARKLE;
p.timed = true; p.ms = 2000;                // lasts 2 s
p.ease = 1.5f;                              // a bit snappier than normal
Emo excited = registerEmotion("excited", p);

linkXiaozhiEmotion("laughing", excited);    // Xiaozhi's "laughing" now shows it (replaces the built-in link)
```
Optional small face for the chat header (a 20 x 9 px box around `cx`, `cy`):
```cpp
static void miniExcited(U8G2& d, int cx, int cy) { d.drawDisc(cx - 5, cy, 3); d.drawDisc(cx + 5, cy, 3); }
...
p.mini = miniExcited;
```
Limits: 16 custom emotions (`MAX_CUSTOM_EMOTIONS`), 16 run-time links (`MAX_EMOTION_LINKS`). `registerEmotion()` returns `E_IDLE` when full.
To show it from your own code: `feel(excited)` style calls exist in `BuddyApp`; the Assistant app switches on its own from Xiaozhi.

## Add a new face
A face is a class that draws a `Look`. Example (a face made of two dots), in your own header that `Custom.h` includes:
```cpp
class DotsFace : public FaceStyle {
 public:
  void draw(U8G2& d, unsigned long now, float blink, int bounce, uint8_t fx, const char* text) override {
    int r = blink > 0.6f ? 1 : (int)(cur.eyeH / 4);        // `cur` = the current Look, already eased
    int y = 27 + bounce + (int)(cur.lookY * 3);
    int dx = (int)(cur.lookX * 3);
    d.setDrawColor(1);
    d.drawDisc(64 - 20 + dx, y, r);
    d.drawDisc(64 + 20 + dx, y, r);
    if (text) { d.setFont(u8g2_font_6x10_tr); d.drawStr((128 - d.getStrWidth(text)) / 2, 62, text); }
  }
};
inline FaceStyle* makeDotsFace() { return new DotsFace(); }
```
Register and select it:
```cpp
// Custom.h, in registerCustomAssets():
registerFace("dots", makeDotsFace);
// app/app_config.h:
#define FACE_STYLE "dots"
```
`main.cpp` calls `registerCustomAssets()` and then `setActiveFace(FACE_STYLE)` in `setup()`. The apps create the face the first time they need it, so both calls must happen in `setup()` before the first screen is drawn (they do). Up to 8 faces (`MAX_FACES`). A face that needs other images or another display type can keep its own data inside its class; it only has to implement `draw()` (and optionally `snap()` / `step()`).

## Not done
- The face pictures are still the eyes' `Look` numbers; a bitmap-based face has to bring its own drawing code (the interface allows it).
- Other displays (not 128x64 SSD1306) are not covered here; see `docs/ADDING_A_BOARD.md`.
