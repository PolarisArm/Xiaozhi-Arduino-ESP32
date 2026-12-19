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
4. If you use your own `platformio.ini`, keep the build flag `-DU8G2_16BIT` (it is in the one in this folder). It lets U8g2 clip shapes that are partly outside the screen (menu icons at the edges, cacti leaving the screen, the bouncing face). Newer U8g2 versions turn it on by themselves on the ESP32; older ones do not.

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
| Motion | next page | - | - | open the menu |

The menu starts on the app you came from, so long press + long press = go back.

## Voice assistant (Xiaozhi)

The Xiaozhi AI assistant runs in the background (its own FreeRTOS tasks). The **Assistant** app in the
menu shows it on the OLED with U8g2: the Buddy eyes follow Xiaozhi's emotion, and what you / Xiaozhi say
is word-wrapped and scrolls by itself. There is no LVGL, no codec chip and no button library.

| Wiring (ESP32-S3 N16R8) | GPIO |
|---|---|
| INMP441 WS / SCK / SD (L/R pin to GND) | 4 / 5 / 6 |
| I2S speaker amp (MAX98357A) DIN / BCLK / LRC | 7 / 15 / 16 |
| OLED SDA / SCL, push button | 8 / 9, 10 |

Change the audio pins in `lib/xiaozhi-library/src/boards/deskbuddy/config.h`.

Assistant app controls: **single click** start/stop the conversation, **double click** volume
(20/40/60/80/100), **triple click** reconnect WiFi, **long press** menu.

WiFi: `WIFI_SSID` / `WIFI_PASS` in `src/config.h` are used with the standard Arduino `WiFi` class.
Leave `WIFI_SSID` empty to reuse the credentials Arduino WiFi saved in flash earlier. The first time, Xiaozhi shows an activation
code on the screen: enter it on the Xiaozhi website to link the device.

The Xiaozhi server can no longer replace this firmware (`XIAOZHI_ALLOW_FIRMWARE_OTA` is 0).
The assistant speaks English (`assets/lang_config.h` was regenerated for en-US with
`scripts/generate_lang_config.py` and `generate_sound_data.py`).

## Buddy face and emotions

The face is drawn in one style: two rounded-square eyes, each with a black pupil and a small white shine, no mouth. Emotions change the eye shape, lids, pupil, and small drawings around the face.

| Emotion | Triggered by | Looks like |
|---|---|---|
| Idle | default | open eyes, pupils wander (rest position is up-right), blinks (1 in 5 is a double blink) |
| Happy | single click | arched eyes `^ ^`, twinkling sparkles (2 s) |
| Love | double click | heart eyes, small hearts rising at the sides (3 s) |
| Dizzy | triple click | spiral eyes, head swaying in a circle, three stars circling above (2.5 s) |
| Angry | 3 single clicks within 4 s | glaring tilted eyes, trembling, anger mark, text "DON'T DO IT AGAIN!" (2.5 s) |
| Sad | no input for 25 s | droopy eyes with big pupils looking down, a falling tear |
| Sleepy | no input for 45 s | heavy half-closed lids, slow blinks |
| Asleep | no input for 60 s | closed eyes, floating "z"; any press wakes it |
| Scared | it falls (motion sensor) | wide eyes, tiny pupils, trembling, sweat drop. Text "OH NO!" while falling, "HELP!" after landing (1.5 s each) |
| Dizzy (after a fall) | right after "HELP!" | the dizzy face with the text "OUCH..." (2.5 s) |
| Dizzy then angry (shaken) | you shake it | dizzy for as long as you shake, then angry for 3 s |
| Looks around | tilted past the dead band (12 degrees) | pupils (and eyes a little) look the way it leans: up, down, left, right |
| Oooooh | tilted to an extreme (50 degrees) | big eyes with big shiny pupils, sparkles, text "OOOOH!" (4 s, then it gets used to it) |
| Squint, Think, Yawn, Wink | random, every 5-10 s while idle | narrow eyes / pupils up-right / eyes squeezed / one eye closed as a bowl `U` |

Every button press also makes the buddy bounce and widen its eyes for a moment.
Motion events only reach the buddy while the Buddy screen is active. A drop wakes it up, and so does shaking it.

**Startup animation:** at power-up the screen shows a thin line on each side that grows, the eyes pop open, look left, look right, look at you and blink, then it says "HELLO!" (about 4 s). A button press skips it. Switch it off with `BOOT_ANIMATION 0` in `config.h`.

## Time faces

Single click switches between two faces, double click toggles 12h / 24h:
1. **Analog + digital:** analog clock with a smooth sweeping second hand on the left; date, digital time, AM/PM or 24H tag, seconds and a seconds bar on the right.
2. **Big digital:** large HH:MM with blinking colon and seconds, date on top, a seconds progress line, and a weekday strip with today highlighted.

The WiFi connection starts the first time you open the Time screen (not at boot). Before the time is synced the screen shows a clock icon with "Connecting WiFi..." / "Syncing time..." (or "No WiFi set" if `config.h` has no SSID).

## Motion sensor (MPU6500)

`Mpu.h` talks to the sensor with plain I2C register reads (no library). The sensor measures 200 times a second and keeps every sample in its own 512 byte buffer (FIFO), which `main.cpp` empties every loop. That way no sample is lost while the OLED is busy.

How the detection works (all limits are in `config.h`, under "motion sensor"):
- **Fall:** the total acceleration |a| is about 0 g while falling and stays flat. Below `FREEFALL_G` for `FREEFALL_MS`, with little wobble = falling. The fall ends with a landing: |a| above `IMPACT_G`, or gravity back for 20 ms (soft landing or caught). No landing within 1.5 s = it gives up. A shake that only dips through 0 g for a moment does not count as a fall.
- **Shake:** gravity is subtracted first (a slow average of the acceleration), so a sensor offset or a tilted sensor does not matter. What is left must swing at least `SHAKE_G` hard and change direction `SHAKE_SWINGS` times within `SHAKE_WINDOW_MS`. One knock, a set-down bounce, walking or slowly lifting it does not count. Shaking ends after `SHAKE_HOLD_MS` without a swing.
- **Fall vs shake:** a fall never counts as a shake, and shaking is ignored for 1.5 s after a landing (the bounce).
- **Unplugged sensor:** if the sensor stops answering, the Motion page shows "MPU6500 not found" and the Buddy ignores tilt. It looks for the sensor again every 5 s, so plugging it back in works without a reboot.
- **Tilt:** the Buddy reads the tilt from gravity (only while it is held still). Below `TILT_DEADBAND_DEG` nothing happens; up to `TILT_EXTREME_DEG` the eyes turn gradually. If the eyes look the wrong way, change `TILT_SWAP`, `TILT_FLIP_X`, `TILT_FLIP_Y` in `config.h` (depends on how the sensor is mounted).

**Motion page** (menu), single click switches the page:
1. Values: temperature, status word (still / moving / SHAKING / FALLING), acceleration in g, rotation in degrees per second, total |a|, pitch and roll, and a tilt bubble.
2. Graph of |a| for the last 4 seconds. Dotted lines: 1 g (still), `FREEFALL_G`, `IMPACT_G`. A fall shows as a drop to the 0 g line followed by a spike; a shake draws a wave. The top line shows |a|, `dyn` (movement with gravity removed) and `sw` (swings counted); the bottom line shows the last event (landing peak in g, fall length in ms, shake length).

Tuning with the graph: do a test fall over something soft. If the graph never gets below the `FREEFALL_G` line, raise `FREEFALL_G`. If the spike is below `IMPACT_G`, lower it. For shaking, watch `dyn`: it must go above `SHAKE_G` on each swing. Test falls over a bed or cushion, never a hard floor.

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
  face/
    Look.h            the numbers that describe a face (eye size, corners, pupil, lids...)
    Emotions.h        the emotions: one preset per emotion, plus the startup animation script
    Face.h            draws a face from a Look (eyes, pupils, lids, hearts, spirals, small drawings)
  apps/
    BuddyApp.h        the behavior: what makes the buddy feel what (clicks, motion, time, idle life)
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

Three layers, each in its own file:
1. **`face/Look.h`**: a `Look` is a list of numbers (eye size, corner radii, pupil size and direction, lid, slant, cheek, wink, heart, spiral...).
2. **`face/Emotions.h`**: each emotion is a *preset* in `preset()`: it only lists what differs from the neutral face, plus the small drawings (`FX_...`), an optional text, and whether it lasts a set time. The startup animation is a short list (`BOOT_SCRIPT`) of "at this time show this emotion".
3. **`BuddyApp.h`**: the behavior. `feel(E_HAPPY)` switches emotion; `updateEmotion()`, `updateLife()`, `updateTilt()` and `updateBoot()` decide when. Every step it builds the target `Look` and the face eases toward it about 30 times a second, which is why changes always look smooth.

Where to tweak:
- How an emotion looks: its `case` in `preset()` (for example angry: `eyeH`, `slant`, `pupil`, `shake`).
- How long it lasts, what text or drawings it has: the same case (`p.ms`, `p.text`, `p.fx`).
- When it happens: `BuddyApp.h` (`onButton`, `onMotion`, the 25/45/60 s timers in `updateEmotion`).
- Speed of changes: the two numbers in `_face.step(...)` in `update()` (higher = snappier).
- Eye size and spacing of the neutral face: the defaults at the top of `Look.h`.
- Add an emotion: add it to `enum Emo`, give it a `case` in `preset()`, trigger it with `feel(...)` in `BuddyApp.h`.
- Change the startup animation: edit `BOOT_SCRIPT` (time, emotion, look direction, text).

## Add a new app

1. Create `src/apps/MyApp.h` with `class MyApp : public App`. Implement `draw()`, plus `onButton`, `update`, `onEnter`, `onExit` as needed. For a game return `true` from `wantsRawPress()` and react to `B_PRESS`.
2. Optional: add an icon function to `ui/Icons.h` (`void iconMy(U8G2& d, int cx, int cy, int size)`).
3. In `main.cpp`: include the file, create one instance, and add `{"Name", &myApp, iconMy}` to `ENTRIES`. Leave the icon out (`0`) to get a generic icon.

## Check that your files are current

The project was built in many steps, so it is easy to miss a file when copying. `MANIFEST.txt` lists every file with a fingerprint. From the project folder run:

```
python tools/verify_files.py
```

(in the PlatformIO terminal `python` works). It prints `OK`, `CHANGED` or `MISSING` for each file. `CHANGED` means that file is not the listed version: copy it again (or you edited it on purpose). Line endings do not matter.

## Roadmap (ideas for next)

- **Sound:** a small buzzer for beeps (greeting at startup, "oh no" when falling, a happy chirp, alarm).
- **Alarm / timers:** alarm clock with the buddy waking you up, Pomodoro timer where the buddy sleeps during the break.
- **Settings page:** brightness, sleep timeout, startup animation on/off, tilt direction calibration, WiFi, time zone.
- **Moods that last:** energy and affection levels that rise with attention and fall over time, so the buddy gets bored, clingy or sleepy.
- **Pick-up and put-down, tap detection** (the MPU6500 can do both): happy when lifted, a double tap on the case to wake it.
- **React to events from any screen:** falls and shakes already work on the Buddy screen only.
- **Day and night:** sleepy at night, sparkly in the morning, using the clock.
- **Weather and info:** WiFi weather with a matching face (sun, rain), or a notification mode.
- **Games:** a second game (flappy, snake), high scores kept in flash like the dino.
- **Update over WiFi** (OTA) so you can upload without the cable.
- **More faces:** a few eye styles you can choose in settings.

## Asking Claude for help

Start a new chat and attach or paste this README plus the files involved. Say what you want in one clear sentence and what you see on the OLED. Templates:

- **New app:** "Here is my deskbuddy README and App.h. Add a [Pomodoro] app: [25 min work, 5 min break, single click start/pause]. Include a menu icon."
- **Change an emotion's look:** "Here is face/Emotions.h. Make the [angry] preset [less tilted and shorter]. Only change that preset."
- **Change when something happens:** "Here is BuddyApp.h. Make the buddy [sad after 40 s instead of 25 s]."
- **Game tuning:** "Here is DinoApp.h. Make the game [easier at the start / faster later / no night mode]."
- **Bug:** "Here is [file]. I do [action] and the OLED shows [what you see], but I expected [what you expect]. Serial output: [paste]."
- **Hardware:** "I added [a buzzer on GPIO 5]. Here is the README and main.cpp. Make the buddy [beep when it falls]."
- **Sensor tuning:** "Here is config.h. On the Motion graph a drop goes down to [0.3 g] and the landing spike is [2 g]. The buddy [does not notice it / gets angry too easily]. Retune the motion limits."
- **Graphics:** "Here is [MenuApp.h / StopwatchApp.h / ClockApp.h]. Redesign the screen: [what you want]. Keep the controls the same."

Ask for changes to one file at a time and say "only return the changed files". Update this README whenever controls or files change, so it always matches the code.