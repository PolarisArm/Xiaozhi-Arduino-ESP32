# Desk buddy

A desk companion with an animated face, a menu, a clock, a stopwatch, a dino game and a motion sensor (it notices falls and shaking), controlled by **one push button**.

- Board: ESP32-S3 N16R8 (16 MB flash, 8 MB octal PSRAM)
- Display: 0.96" SSD1306 OLED, 128x64, I2C
- Input: one push button
- Motion sensor: MPU6500 on the same I2C bus (raw register code, no library)
- Build: PlatformIO + Arduino framework, library `olikraus/U8g2`

## Wiring

| Part | Pin |
|---|---|
| Button | GPIO10 to GND (internal pull-up, no resistor) |
| OLED SDA | GPIO8 |
| OLED SCL | GPIO9 |
| OLED VCC / GND | 3V3 / GND |
| MPU6500 SDA / SCL | GPIO8 / GPIO9 (same wires as the OLED) |
| MPU6500 VCC / GND | 3V3 / GND |
| MPU6500 AD0 | GND = address 0x68 (3V3 = 0x69, then set `MPU_ADDR` in `config.h`) |
| MPU6500 INT | not used |

Avoid GPIO35-37 (used by the octal PSRAM). All pins are set in `src/config.h`.

## First run

1. Open the folder in PlatformIO and upload.
2. For the Time app, set `WIFI_SSID`, `WIFI_PASS` (and `TZ_POSIX` if not UTC+6) in `src/config.h`.
3. `-DARDUINO_USB_CDC_ON_BOOT=1` in `platformio.ini` sends Serial over the native USB port. Remove it if you use the UART port.

## Controls

Button events: **single**, **double**, **triple** click and **long** press (hold ~0.8 s).
A single click is recognized after a short wait (300 ms) so a double click can be told apart. Change `MULTI_CLICK_GAP_MS` in `config.h` to trade snappiness against easy double clicks.
Games use **raw mode** instead: the press is reported instantly (`B_PRESS`), with no waiting and no double/triple click. An app asks for it by returning `true` from `wantsRawPress()`.

| Where | single | double | triple | long |
|---|---|---|---|---|
| Any app | app specific | app specific | app specific | open the menu |
| Menu | next app | previous app | - | open the centered app |
| Buddy | happy (3 quick = angry) | love | dizzy | open the menu |
| Time | switch face | 12h / 24h | - | open the menu |
| Stopwatch | start / stop | lap (running) or reset (stopped) | - | open the menu |
| Dino (raw) | jump / start / retry / resume (instant press) | - | - | open the menu |
| Motion | - | - | - | open the menu |

The menu starts on the app you came from, so long press + long press = go back.

## Buddy moods

| Mood | Triggered by | Looks like |
|---|---|---|
| Idle | default | open eyes, blinks (1 in 5 is a double blink), glances left/right |
| Happy | single click | squeezed smiling eyes, smile (2 s) |
| Angry | 3 single clicks within 4 s | tilted eyes, shaking, frown (2.5 s) |
| Love | double click | pulsing heart eyes, smile (3 s) |
| Dizzy | triple click | rotating spiral eyes, wobbly mouth (2.5 s) |
| Sad | no input for 25 s | drooping eyes, looks down, falling tear |
| Sleepy | no input for 45 s | heavy lids, slow blinks |
| Asleep | no input for 60 s | closed eyes, floating "z"; any press wakes it |
| Oh no / Help | falls (motion sensor) | wide scared eyes with tiny pupils, trembling, open mouth, sweat drop. Text "OH NO!" while falling, "HELP!" after the landing (1.5 s each) |
| Dizzy (fall) | right after "HELP!" | spiral eyes, wobbly mouth (2.5 s) |
| Dizzy (shake) | shaking it | spiral eyes for as long as you shake |
| Angry (shake) | a shake that lasted 0.6 s or more, once it stops | tilted eyes, frown, text "I AM ANGRY!" (3 s) |

Motion events only reach the buddy while the Buddy screen is active. A drop wakes it up, and so does shaking it.

Every button press also makes the buddy bounce and widen its eyes for a moment.
While idle it randomly squints, looks up "thinking", or yawns (every 5-10 s).

## Time faces

Single click switches between two faces, double click toggles 12h / 24h:
1. **Analog + digital:** analog clock with a smooth sweeping second hand on the left; date, digital time, AM/PM or 24H tag, seconds and a seconds bar on the right.
2. **Big digital:** large HH:MM with blinking colon and seconds, date on top, a seconds progress line, and a weekday strip with today highlighted.

Before the time is synced the screen shows a clock icon with "Connecting WiFi..." / "Syncing time..." (or "No WiFi set" if `config.h` has no SSID).

## Motion sensor (MPU6500)

`Mpu.h` talks to the sensor with plain I2C register reads (no library). The sensor measures 200 times a second and keeps every sample in its own 512 byte buffer (FIFO), which `main.cpp` empties every loop. That way no sample is lost while the OLED is busy.

- **Fall:** total acceleration |a| is about 0 g while falling. Below `FREEFALL_G` for `FREEFALL_MS` = falling (`MO_FREEFALL`). The fall ends with `MO_IMPACT` when |a| goes above `IMPACT_G`, or when gravity is back for 15 ms (soft landing or caught). No impact within 1.5 s = it gives up.
- **Shake:** the shake strength is a smoothed value of how far |a| is from 1 g. Above `SHAKE_ON` = `MO_SHAKE_START`; below `SHAKE_OFF` = `MO_SHAKE_END`, with the shake duration. A fall is never counted as a shake (shaking is ignored for 1.5 s after a landing).
- All limits are at the top of `config.h` under "motion sensor". Make the buddy harder to anger by raising `SHAKE_ON` or `SHAKE_MIN_MS`.
- **Motion page** (menu): temperature, a status word (still / moving / SHAKING / FALLING), acceleration in g, rotation in degrees per second, total |a|, pitch and roll, and a bubble that moves when you tilt it. If the sensor does not answer it shows "MPU6500 not found" with the address.
- Test falls over something soft (a bed or a cushion). A table drop is a real impact, so keep the height small.

## Dino game

- Click to start, click to jump, click to retry. Hold to open the menu; coming back from the menu **pauses** the game (click to resume).
- The speed rises with your score. Cacti come in two sizes. After score 250 **birds** appear flying over a standing dino: do not jump for those.
- Your jump can be buffered: a click just before landing jumps again on landing.
- Every 700 points the screen inverts (night mode). The high score is saved in flash and survives power off.
- The original bitmaps are scaled down on screen (dino 18x19, cacti 8x16 and 15x16), leaving headroom above the dino. The dino has a running animation.
- Tuning (top of the private section in `DinoApp.h`): `DINO_W/DINO_H`, `CACTUS_H`, `CACTUS1_W`, `CACTUS2_W` (sizes, hitboxes follow automatically), `GRAV` / `JUMP_V` (jump height and hang time), `SPEED0`, `SPEED_PER_POINT`, `SPEED_MAX` (difficulty), `BIRD_FROM_SCORE`, `BIRD_Y`, `NIGHT_MODE`.

## Project layout (what is for what)

```
platformio.ini        board, PSRAM/flash settings, library
src/
  config.h            pins, button timing, motion thresholds, menu layout, WiFi, timezone. Change settings here.
  Button.h            button state machine -> events (single/double/triple/long, or raw press)
  Mpu.h               MPU6500 driver (raw I2C), fall and shake detection, event queue
  App.h               App base class, AppManager (long press = menu), AppEntry
  main.cpp            display setup, app list (ENTRIES), main loop
  ui/Icons.h          menu icons drawn with lines/circles (scalable)
  apps/
    BuddyApp.h        the animated face and all moods
    MenuApp.h         icon carousel menu with sliding animation
    ClockApp.h        NTP clock, two faces (needs WiFi)
    StopwatchApp.h    stopwatch with laps and progress bar
    DinoApp.h         dino runner game
    MotionApp.h       live MPU6500 values page
```

Rules that keep it working:
- Never block: no `delay()` in `update()`, `draw()` or `onButton()`.
- `draw()` only draws; the screen is cleared before every frame (~30 fps).
- State that must survive the menu (like a running stopwatch) lives inside the app object. Only the active app gets `update()` calls, so a game is effectively paused in the menu.

## How the Buddy face works

`BuddyApp.h` does not draw moods directly. Each mood and idle action only sets **target values** in `pose()`: eye width/height, lid, slant, cheek, mouth width/curve/open, look direction, heart and spiral amount. Every value then eases toward its target about 30 times a second, which is why changes look smooth.

Where to tweak:
- A mood's look: its `case` in `pose()` (for example angry: `slant`, `h`, `mw`, `mc`).
- Timings: sad/sleepy/sleep at 25/45/60 s in `update()`, mood durations in `onButton()`.
- Speed of changes: the easing factor `k` in `stepEase()` (higher = snappier).
- Add a mood: add it to `enum Mood`, give it a `case` in `pose()`, trigger it in `onButton()` or from `update()`.

## Add a new app

1. Create `src/apps/MyApp.h` with `class MyApp : public App`. Implement `draw()`, plus `onButton`, `update`, `onEnter`, `onExit` as needed. For a game return `true` from `wantsRawPress()` and react to `B_PRESS`.
2. Optional: add an icon function to `ui/Icons.h` (`void iconMy(U8G2& d, int cx, int cy, int size)`).
3. In `main.cpp`: include the file, create one instance, and add `{"Name", &myApp, iconMy}` to `ENTRIES`. Leave the icon out (`0`) to get a generic icon.

## Roadmap

- Ideas: pick-up and tilt reactions (the sensor already gives pitch and roll), react to a fall from any screen, Pomodoro timer, settings screen (brightness), buzzer, a second game.

## Asking Claude for help

Start a new chat and attach or paste this README plus the files involved. Say what you want in one clear sentence and what you see on the OLED. Templates:

- **New app:** "Here is my deskbuddy README and App.h. Add a [Pomodoro] app: [25 min work, 5 min break, single click start/pause]. Include a menu icon."
- **Change a look:** "Here is BuddyApp.h. Make the [angry] mood [less tilted and shorter]. Only change that mood."
- **Game tuning:** "Here is DinoApp.h. Make the game [easier at the start / faster later / no night mode]."
- **Bug:** "Here is [file]. I do [action] and the OLED shows [what you see], but I expected [what you expect]. Serial output: [paste]."
- **Hardware:** "I added [a buzzer on GPIO 5]. Here is the README and main.cpp. Make the buddy [beep when it falls]."
- **Sensor tuning:** "Here is config.h. The buddy [gets angry too easily / does not notice small drops]. Retune the motion limits."
- **Graphics:** "Here is [MenuApp.h / StopwatchApp.h / ClockApp.h]. Redesign the screen: [what you want]. Keep the controls the same."

Ask for changes to one file at a time and say "only return the changed files". Update this README whenever controls or files change, so it always matches the code.
