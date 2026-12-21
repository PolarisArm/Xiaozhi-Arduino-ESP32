#pragma once
// ============================================================================
// APP SETTINGS: everything that is the same on every board.
// (Pins and other hardware belong to the board: include/hardware/<board>/pins.h)
// ============================================================================

// ---- features ----
#define BOOT_ANIMATION 1   // 1 = animated face on start, 0 = off (a button press skips it)

// ---- face ----
#define FACE_STYLE "eyes"   // which face is drawn ("eyes" is built in; more: registerFace() in include/face/Custom.h)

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

// ---- time ----
#define TZ_POSIX   "<+06>-6"     // POSIX TZ string, this one is UTC+6
#define NTP_SERVER "pool.ntp.org"

// ---- update over Wi-Fi (include/net/OtaUpdate.h) ----
// The same password goes into [env:ota] in platformio.ini (upload_flags = --auth=...). It is public in the source: set your own.
#define OTA_ENABLED  1                  // 0 = no update over Wi-Fi, USB only
#define OTA_HOSTNAME "deskbot"          // the device is reachable as deskbot.local
#define OTA_PASSWORD "deskbot-ota"      // must not be empty (empty = update over Wi-Fi stays off)

// ---- Wi-Fi manager (include/net/WifiManager.h) ----
// There are NO home Wi-Fi credentials in the source: you enter them once on the setup page and they are
// saved in the device's flash. The setup page is served by the device's own access point (AP).
#define WIFI_AP_SSID            "DeskBot-Setup"    // name of the setup network
#define WIFI_AP_PASSWORD        "deskbot-setup"    // 8..63 characters; "" = open network (no password)
#define WIFI_MAX_RETRIES        5                  // failed attempts before the setup network starts
#define WIFI_CONNECT_TIMEOUT_MS 12000              // one attempt (5 x 12 s = about 60 s)
#define WIFI_AP_HOLD_MS         15000              // keep the setup network this long after success so the phone sees the result
#define WIFI_AP_RETRY_MS        60000              // in setup mode with saved credentials: try the saved network again this often
