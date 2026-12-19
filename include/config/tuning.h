#pragma once
// Timing and feel. Board independent (pins live in include/boards/<board>/pins.h).

// ---- main loop ----
#define FRAME_MS 33        // screen refresh interval (33 ms = about 30 fps)

// ---- button timing (ms) ----
#define DEBOUNCE_MS        30
#define MULTI_CLICK_GAP_MS 300   // lower = snappier single click, harder double click
#define LONG_PRESS_MS      800

// ---- motion sensor: fall = free fall (total acceleration near 0 g) followed by a landing ----
#define FREEFALL_G      0.40f   // total acceleration below this = free fall
#define FREEFALL_MS     70      // ...for at least this long = "it is falling"
#define IMPACT_G        1.5f    // a hit harder than this ends the fall

// shake = it keeps swinging back and forth (gravity removed)
#define SHAKE_G         0.60f   // a swing must be at least this strong, in g (lower = more sensitive)
#define SHAKE_SWINGS    3       // direction changes within SHAKE_WINDOW_MS that count as shaking
#define SHAKE_WINDOW_MS 1000
#define SHAKE_HOLD_MS   400     // shaking has stopped after this long without a swing

// tilt: the eyes follow the tilt on the Buddy screen, "oooooh" at an extreme tilt
#define TILT_DEADBAND_DEG 12    // no reaction below this tilt
#define TILT_EXTREME_DEG  50    // tilt where the eyes are fully turned and it says oooooh
#define TILT_SWAP   0           // 1 = swap left/right with up/down
#define TILT_FLIP_X 0           // 1 = eyes look the other way left/right
#define TILT_FLIP_Y 0           // 1 = eyes look the other way up/down

// ---- menu layout (pixels, 64 px tall screen) ----
#define MENU_ICON_Y  20   // center of the icons
#define MENU_LABEL_Y 52   // baseline of the app name
#define MENU_DOTS_Y  59   // page dots
