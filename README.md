# DeskBot: desk buddy with the Xiaozhi voice assistant

An ESP32-S3 desk companion with an animated face, a clock, a stopwatch, a game, a motion sensor, a Settings screen
and the **Xiaozhi** voice assistant, controlled by **one push button** and shown on a small OLED.

This README describes what is in the code. A feature is only marked *confirmed* when it was seen working on the real device.

| Feature | Status |
|---|---|
| Face, menu, Time, Stopwatch, Dino, Motion apps | working |
| Xiaozhi assistant (mic, speaker, Opus, WebSocket) | working (confirmed) |
| Wi-Fi manager (setup network + page, saved in flash), Settings app, IP banner | working (confirmed) |
| Emotion mapping and the custom emotion / face framework | working (confirmed); custom examples in the docs were not built |
| Clock from its own NTP sync (independent of Xiaozhi) | working (confirmed) |
| New partition table (`otadata` at 0xE000) | working (confirmed: boots, Wi-Fi kept) |
| Update over Wi-Fi from the PC (ArduinoOTA, `[env:ota]`) | **new: written and host-tested, not yet built or tried on the device** |

---

## 1. Overview
Everything on screen is an **App** (a class with `onEnter / onExit / onButton / update / draw`). `main.cpp` only knows that interface: it reads the button, calls the current app, and draws one frame about every 33 ms. Xiaozhi runs in its own FreeRTOS tasks in the background and only writes its state into a display object (`DeskDisplay`); the Assistant app reads it and draws it, so **only the Arduino loop task ever touches the OLED**.

## 2. Hardware requirements
| Part | Notes |
|---|---|
| ESP32-S3 N16R8 board | 16 MB flash, 8 MB octal PSRAM. PlatformIO board `4d_systems_esp32s3_gen4_r8n16` |
| 0.96" OLED, SSD1306, 128x64, I2C | driven by U8g2 |
| Push button | to GND, internal pull-up |
| MPU6500 motion sensor (I2C) | optional, same I2C bus as the OLED; raw register code, no library |
| INMP441 I2S microphone | no codec chip; its L/R pin must be tied to GND (left channel) |
| MAX98357A I2S amplifier + speaker | optional if you do not need sound |

## 3. Supported board
One board: **deskbuddy** (above). Pins: [section 7](#7-gpio-and-hardware-configuration). To add another: [section 15](#15-adding-a-new-board).

## 4. Project structure
```
platformio.ini            build settings, the active board flag
partitions.csv            flash layout (section 20)
src/main.cpp              the only file in src/: setup, loop, app list
include/
  config.h                THE config file: includes the two folders below
  hardware/               the board
    board_select.h          picks the board (-DDESKBOT_BOARD_<NAME>)
    deskbuddy/pins.h        pins, display size, audio rates of this board
    _template/pins.h        copy-me for a new board
    xiaozhi_board.h         board type string sent to the Xiaozhi server
  app/app_config.h        every other setting (features, timing, time zone, Wi-Fi setup)
  App.h Button.h Mpu.h Net.h image.h
  apps/                   Buddy, Clock, Stopwatch, Dino, Motion, Assistant, Settings, Menu
  face/                   Look.h Emotions.h EmotionMap.h FaceStyle.h Face.h Faces.h Custom.h
  net/                    WifiManager.h WifiStore.h WifiPortal.h WifiPortalPage.h TimeSync.h
  ui/                     Icons.h WifiBanner.h
lib/
  xiaozhi-library/        Xiaozhi (audio service, protocols, OTA client, MCP, board code)
  esp-ml307/              HTTP / WebSocket / MQTT / TCP / TLS socket layer (the modem part was removed)
  esp_audio_codec/        Opus encoder/decoder (precompiled esp32s3 archive + headers)
  esp_audio_effects/      sample-rate converter (precompiled esp32s3 archive + headers)
docs/                     one document per topic (below)
tools/                    check_partitions.py, host_tests/ (tests that run on the PC)
old/                      old sketches, not built
```
Documents: `ADDING_A_BOARD.md`, `WIFI_MANAGER.md`, `EMOTIONS_AND_FACES.md`, `OTA_AND_FLASH.md`, and `CHANGES.md` (the full history of the cleanup, in the project root).

## 5. Development environment
- VS Code + the PlatformIO extension.
- Platform `pioarduino` (`platform-espressif32` stable, Arduino-ESP32 3.x), set in `platformio.ini`.
- A USB cable to the board. On Windows, if the build log prints "Firmware metrics can not be shown", set the terminal code page to UTF-8; this is only cosmetic.
- The first build downloads the toolchain and U8g2 and takes several minutes.

## 6. Dependencies
| What | Version / source | Needed |
|---|---|---|
| pioarduino platform | `platform-espressif32` stable zip (URL in `platformio.ini`) | yes |
| U8g2 | `olikraus/U8g2 ^2.36.18` (`lib_deps`) | yes |
| Arduino-ESP32 libraries `WiFi`, `WebServer`, `DNSServer`, `Preferences`, `Wire` | ship with the core | yes |
| ESP-IDF parts used through the core: `mqtt_client`, `esp_tls`, `esp_ota`, `esp_sntp`, `cJSON` | ship with the core (the build links them) | yes |
| `lib/esp_audio_codec` (Opus) | precompiled `libesp_audio_codec.a`, esp32s3 | yes |
| `lib/esp_audio_effects` (sample-rate converter) | precompiled `libesp_audio_effects.a`, esp32s3 | yes |
| esp-sr (wake word, echo cancellation) | **not used**: not in the Arduino core; compiled out (`XIAOZHI_USE_WAKE_WORD=0`) | no |
| LVGL, 4G modem, LEDs, camera | removed | no |

The two audio libraries are in `lib_ignore` and linked with `-L/-l` flags in `platformio.ini`, so PlatformIO does not build them.

## 7. GPIO and hardware configuration
All in `include/hardware/deskbuddy/pins.h`. Avoid GPIO 26-37 (flash + octal PSRAM), 19/20 (USB), 0, 3, 45, 46 (strapping).

| Function | Macro | GPIO |
|---|---|---|
| OLED SDA / SCL | `SDA_PIN` / `SCL_PIN` | 8 / 9 (shared with the MPU6500) |
| Push button | `BUTTON_PIN` | 10 (to GND) |
| MPU6500 address | `MPU_ADDR` | 0x68 (0x69 if AD0 is tied to 3V3) |
| Mic WS / SCK / SD | `AUDIO_I2S_MIC_GPIO_WS/SCK/DIN` | 40 / 42 / 41 |
| Speaker DIN / BCLK / LRC | `AUDIO_I2S_SPK_GPIO_DOUT/BCLK/LRCK` | 7 / 5 / 6 |
| Sample rates | `AUDIO_INPUT_SAMPLE_RATE` / `AUDIO_OUTPUT_SAMPLE_RATE` | 16000 / 24000 |
| Mic gain | `AUDIO_MIC_SHIFT` | 16 (INMP441 sample `>>` 16 = unity; 14 = +12 dB). A shift of 12 clipped speech and hurt recognition |

Microphone and speaker use two separate I2S ports (simplex), mono left channel.

## 8. Wi-Fi manager and the setup network
Details: `docs/WIFI_MANAGER.md`. Short version:
- **No Wi-Fi credentials in the source.** Boot with a saved network: connect. Nothing saved, or 5 failed attempts: open the setup network **`DeskBot-Setup`** (password `deskbot-setup`, set in `app/app_config.h`).
- Join it from a phone; the page opens by itself, or browse to `http://192.168.4.1/`. Pick or type the network, enter the password, press Connect. It is saved in flash **only after it connected**, then the setup network closes. No restart.
- It reconnects by itself if the link drops. Settings -> Wi-Fi -> triple click twice = forget the saved network.
- On the OLED: the setup network name and password when it opens, the address to open when a phone joins, and `Wi-Fi connected` + **IP address** after you set up a network. Normal boots show no banner (the IP is on the Settings Wi-Fi page).
- The setup password is public in the source and the saved network is not encrypted. Set your own `WIFI_AP_PASSWORD`.

Files: `WifiManager.h` (decisions), `WifiStore.h` (flash), `WifiPortal.h` + `WifiPortalPage.h` (web page).

## 9. Xiaozhi integration
Xiaozhi is a voice assistant service: the device streams the microphone (Opus, 16 kHz) to the server over a WebSocket (MQTT + UDP is also compiled in; the server chooses) and plays the answer (Opus, 24 kHz). The library is the original `xiaozhi-esp32` code ported to Arduino, with these changes: one board (`deskbuddy`, raw I2S), Wi-Fi owned by `WifiManager` (`Xiaozhi.useExternalWifi()`), no wake word, no LED/camera/backlight/4G, English only.
- **Start:** `Xiaozhi.begin()` in `setup()` starts its tasks. Single click in the Assistant app starts or stops a conversation; double click changes the volume.
- **Activation:** at boot the device asks the server (`XIAOZHI_OTA_VERSION_URL`, default `https://api.tenclass.net/xiaozhi/ota/`). A new device gets a **verification code** that you enter in the server's control panel. Settings -> Xiaozhi shows it (`Activated` afterwards). The code exists only until activation.
- **Server firmware updates are off** (`XIAOZHI_ALLOW_FIRMWARE_OTA 0`): the server can never replace your firmware. The server's time is **not** used for the clock.
- **Display bridge:** `DeskDisplay` (in the library, thread-safe) stores status, emotion, chat text, popups and the activation code; `AssistantApp` draws them.
- Settings: `lib/xiaozhi-library/src/xiaozhi_config.h` (each one is documented there).

## 10. Xiaozhi to DeskBot emotion mapping
The one table is `include/face/EmotionMap.h`. Unknown or empty names give the normal face (`E_IDLE`). Full table in `docs/EMOTIONS_AND_FACES.md`:

| Xiaozhi | DeskBot |
|---|---|
| neutral | `E_IDLE` |
| happy, laughing, funny, cool, relaxed, delicious, confident | `E_HAPPY` |
| loving, kissy | `E_LOVE` |
| winking | `E_WINK` |
| sad, crying (and alert icons cloud_slash, circle_xmark) | `E_SAD` |
| angry | `E_ANGRY` |
| surprised, shocked | `E_OOH` |
| thinking, confused (and microchip_ai) | `E_THINK` |
| embarrassed (and triangle_exclamation) | `E_SCARED` |
| silly | `E_DIZZY` |
| sleepy | `E_SLEEPY` |

## 11. Custom emotions and faces
Everything goes in `include/face/Custom.h`, in `registerCustomAssets()`; no app file changes. Full examples in `docs/EMOTIONS_AND_FACES.md`.
```cpp
// a new emotion
Preset p;                                // starts as the neutral face
p.look.eyeH = 36; p.look.pupil = 9;      // shape (all fields: face/Look.h)
p.fx = FX_SPARKLE; p.timed = true; p.ms = 2000; p.ease = 1.5f;
Emo excited = registerEmotion("excited", p);
linkXiaozhiEmotion("laughing", excited); // Xiaozhi's "laughing" now shows it

// a new face: derive from FaceStyle, implement draw(), then
registerFace("dots", makeDotsFace);      // and set FACE_STYLE "dots" in app/app_config.h
```
Limits: 16 custom emotions, 16 run-time links, 8 faces.

## 12. Display and animation system
- U8g2 `U8G2_SSD1306_128X64_NONAME_F_HW_I2C` (full buffer), I2C at 400 kHz, one frame every `FRAME_MS` (33 ms, about 30 fps).
- The face is a `Look` (eye size, corner radii, pupils, lids, cheeks, hearts, spirals...). An emotion is a `Preset` (a `Look` + effects `FX_TEAR/SWEAT/STARS/ZZZ/ANGER/HEARTS/SPARKLE` + text + duration + `ease`). The face never jumps: it eases the current `Look` toward the target each frame (`FaceStyle::step`).
- Apps draw through the active `FaceStyle`; the built-in face is "eyes". A timed emotion lasts `ms`, then the normal face returns.
- `ui/WifiBanner.h` draws short messages over any app; `ui/Icons.h` holds the menu icons.
- Button events (`Button.h`): single, double, triple, long press; `poll(true)` is raw mode for games (instant press, no click counting).

## 13. Available apps and games
| App | What it does | Controls |
|---|---|---|
| Buddy | animated face; reacts to clicks, falls, shaking, tilt, being alone | click = happy, double = love, triple = dizzy |
| Time | clock, analog + digital or big digital, from NTP | click = switch face, double = 12h / 24h |
| Stopwatch | keeps running while you are in the menu | click = start/stop, double = lap / reset |
| **Dino** (the only game) | endless runner, high score kept in flash | click = jump, hold = menu |
| Motion | live MPU6500 values and a graph to tune falls and shakes | click = switch page |
| Assistant | Xiaozhi conversation | click = talk/stop, double = volume, triple = reconnect Wi-Fi |
| Settings | Wi-Fi, Xiaozhi code, device info | click = next page, double = previous |

Long press opens the menu from every app. In the menu: click = next, double = previous, long press = open.

## 14. Adding an app or a game
There is no separate games framework (it was left out on purpose): a game is an app. Create `include/apps/MyGame.h` with a class derived from `App` (`onEnter`, `onButton`, `update`, `draw`; override `wantsRawPress()` to get instant presses), create one instance in `main.cpp` and add one line to `ENTRIES`:
```cpp
MyGame myGame;
{"My game", &myGame, iconGeneric},
```
Dino (`DinoApp.h`) is the reference: raw presses, high score in `Preferences`.

## 15. Adding a new board
Short: copy `include/hardware/_template/` to `include/hardware/<name>/`, fill in `pins.h`, add one line each in `hardware/board_select.h` and `hardware/xiaozhi_board.h`, and put `-DDESKBOT_BOARD_<NAME>` in `platformio.ini`. If the audio or display hardware differs, copy `lib/xiaozhi-library/src/boards/deskbuddy/`. Steps in `docs/ADDING_A_BOARD.md`. Only the Desk buddy board has been built; a second board has not been tried.

## 16. Settings menu
Menu -> Settings. Single click = next page, double click = previous page.
- **Wi-Fi:** SSID, status, IP, signal; in setup mode the network name, password and address. Triple click twice = forget the network.
- **Xiaozhi:** the verification code while activation is pending, `Activated` afterwards.
- **Device:** MAC, free heap and PSRAM, uptime, build date, FPS (about 30 is normal).

To add a page: derive from `SettingsPage` and add it in the `SettingsApp` constructor (`include/apps/SettingsApp.h`).

## 17. Global configuration reference
`include/config.h` includes `hardware/board_select.h` (the pins above) and `app/app_config.h`:

| Setting | Default | Meaning |
|---|---|---|
| `BOOT_ANIMATION` | 1 | start-up face animation |
| `FACE_STYLE` | "eyes" | active face |
| `FRAME_MS` | 33 | frame interval |
| `DEBOUNCE_MS`, `MULTI_CLICK_GAP_MS`, `LONG_PRESS_MS` | 30, 300, 800 | button timing |
| `FREEFALL_G`, `FREEFALL_MS`, `IMPACT_G` | 0.40, 70, 1.5 | fall detection |
| `SHAKE_G`, `SHAKE_SWINGS`, `SHAKE_WINDOW_MS`, `SHAKE_HOLD_MS` | 0.60, 3, 1000, 400 | shake detection |
| `TILT_DEADBAND_DEG`, `TILT_EXTREME_DEG`, `TILT_SWAP`, `TILT_FLIP_X/Y` | 12, 50, 0, 0, 0 | tilt response and axis flips |
| `MENU_ICON_Y`, `MENU_LABEL_Y`, `MENU_DOTS_Y` | 20, 52, 59 | menu layout |
| `TZ_POSIX`, `NTP_SERVER` | `<+06>-6`, `pool.ntp.org` | time zone (UTC+6) and time server |
| `WIFI_AP_SSID`, `WIFI_AP_PASSWORD` | DeskBot-Setup, deskbot-setup | setup network (`""` password = open) |
| `WIFI_MAX_RETRIES`, `WIFI_CONNECT_TIMEOUT_MS` | 5, 12000 | attempts before setup mode |
| `WIFI_AP_HOLD_MS`, `WIFI_AP_RETRY_MS` | 15000, 60000 | keep the setup network after success; retry the saved network |
| `OTA_ENABLED`, `OTA_HOSTNAME`, `OTA_PASSWORD` | 1, deskbot, deskbot-ota | update over Wi-Fi (empty password = off); same password in `[env:ota]` |

Xiaozhi's own settings are in `xiaozhi_config.h`. Shared state lives in the global instances `wifiManager`, `timeSync` (defined in `main.cpp`) and `Xiaozhi` (library).

## 18. Build and flash
```
pio run                      # build
pio run -t upload            # build + flash over USB
pio run -e ota -t upload     # build + update over Wi-Fi (see section 19)
pio device monitor           # serial log, 115200 baud
```
Last measured build: flash 1,816,818 bytes (44.0% of one app slot), static RAM 60,292 bytes (18.4%). After a change of `partitions.csv`, flash by USB once (the table is written at 0x8000). To start clean, delete `.pio/build`.
Tests that run on the PC without the board: `tools/host_tests/README.md`.

## 19. OTA update mechanism
Two ways to update, both available:
1. **USB** (`pio run -t upload`): always works, and is the recovery path.
2. **Over Wi-Fi from your PC** (`pio run -e ota -t upload`): ArduinoOTA (`include/net/OtaUpdate.h`). It runs once Wi-Fi is up (not in setup mode). The OLED shows "Updating firmware" with a progress bar, then the device reboots. Requirements: the PC is on the same Wi-Fi; `--auth` in `[env:ota]` equals `OTA_PASSWORD` (`app/app_config.h`); `upload_port` is `deskbot.local` or the IP from Settings -> Wi-Fi. On Windows allow the PlatformIO Python through the firewall (the device connects back to the PC). **Change the default password.**

Not used: the Xiaozhi server's own firmware OTA (`Ota::Upgrade`), which is **disabled** (`XIAOZHI_ALLOW_FIRMWARE_OTA 0`); the server can never replace your firmware.
The bootloader has automatic rollback enabled (verified: `CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE=y`). I believe the Arduino core confirms a new image at start-up, so an update that boots but misbehaves is not rolled back; this was not tested. Wi-Fi and settings are in `nvs` and survive updates. Details: `docs/OTA_AND_FLASH.md`.

## 20. Flash memory and partitions
16 MB flash, layout from `partitions.csv` (check with `python tools/check_partitions.py partitions.csv --firmware-bytes 1816818`):
```
0x000000 bootloader | 0x008000 partition table | 0x009000 nvs 16 KB | 0x00E000 otadata 8 KB
0x020000 ota_0 3.94 MB | 0x410000 ota_1 3.94 MB | 0x800000..0x1000000 unused 8 MB
```
`nvs` holds the saved Wi-Fi, Xiaozhi settings (volume, device UUID, server details) and the Dino high score. `otadata` selects the boot slot. Optional bigger layout: `docs/partitions.16mb-proposal.csv` (not used).

## 21. Troubleshooting
| Problem | Cause / fix |
|---|---|
| No `DeskBot-Setup` network | the board runs an older firmware (compare the flash size in the build log), or a saved network connected. The serial monitor shows `[wifi] ...` lines at boot |
| Setup page does not open by itself | browse to `http://192.168.4.1/`; some phones need mobile data off |
| Time wrong by hours | the clock must only come from `TimeSync` (NTP) and `TZ_POSIX`. It stays on "Syncing time" if UDP port 123 is blocked |
| Speech often not recognized | microphone clipping: raise `AUDIO_MIC_SHIFT` (try 16, then 17); keep the mic away from the speaker; the INMP441 L/R pin must be at GND |
| Hiss while it speaks | amplifier supply/gain: 5 V supply, 100 uF + 0.1 uF at the amp, GAIN pin; check that mic and speaker pins do not overlap |
| Build error about a missing `board_ids.h`, `camera.h` or `backlight.h` | old files left in the project: unzip into a fresh folder, delete `.pio/build` |
| Build error "No board selected" | `-DDESKBOT_BOARD_DESKBUDDY` missing in `platformio.ini` |
| Assistant stays on "Starting" | no Wi-Fi yet (setup mode), or the server cannot be reached |
| `pio run -e ota` cannot find the device | PC and device on the same Wi-Fi? Device not in setup mode? Use the IP instead of `deskbot.local`; allow Python in the Windows firewall; password equal in both places |
| Everything feels slow | Settings -> Device shows FPS; about 30 is normal |

## 22. Extending and contributing
- Keep hardware (pins) in `include/hardware/<board>/`, everything else in `app/app_config.h`; do not hard-code pins or timings in apps.
- New screens are apps; new settings pages are `SettingsPage` classes; new emotions and faces go in `face/Custom.h`.
- Only the Arduino loop task may use the display and U8g2. Other tasks write state, the loop reads it.
- Keep loop code non-blocking.
- After changing the Wi-Fi logic, the emotion map or the partitions, run the PC tests (`tools/host_tests`) and `tools/check_partitions.py`, and add a note to `CHANGES.md`.
- Left out on purpose: wake word (needs esp-sr), a games framework, a second board, encryption of the saved Wi-Fi password.
