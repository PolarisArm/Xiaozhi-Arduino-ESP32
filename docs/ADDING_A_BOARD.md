# Adding a new board

A board is described in **one pins file** plus (only if the hardware is different) one small **Xiaozhi board class**.
Boards never share pin files, so changing one cannot break another.

## Where things live

| What | Where |
|---|---|
| Board selection (one flag) | `platformio.ini` -> `build_flags` -> `-DDESKBOT_BOARD_<NAME>` |
| Board list / include switch | `include/boards/board_select.h` |
| Pins, display size, audio rates (the board's hardware) | `include/boards/<board>/pins.h` |
| Copy-me template | `include/boards/_template/pins.h` |
| Xiaozhi hardware class (audio codec, display object) | `lib/xiaozhi-library/src/boards/<board>/<board>_board.cc` |
| Xiaozhi board id | `lib/xiaozhi-library/src/boards/board_ids.h` and `include/xiaozhi_user_config.h` |
| Settings shared by all boards (timing, time zone, features) | `include/config/*.h` |

## Steps

1. **Create the folder.** Copy `include/boards/_template/` to `include/boards/<yourboard>/` (lowercase, no spaces).
2. **Name and specs.** In `pins.h` set `DESKBOT_BOARD_NAME`, `DISPLAY_WIDTH`, `DISPLAY_HEIGHT`.
3. **GPIO pins.** Fill every `#define`. Rules for ESP32-S3 N16R8: do not use GPIO 26-37 (flash/PSRAM), 19/20 (USB), 0, 3, 45, 46 (strapping). Use each pin once. For a different chip, check its datasheet first.
4. **Inputs and outputs.** Button: `BUTTON_PIN` (to GND, internal pull-up). Motion sensor: `MPU_ADDR`, `SDA_PIN`, `SCL_PIN`.
5. **Display, audio, buttons, LEDs.**
   - Display: the sketch draws with U8g2 in `src/main.cpp`; for a panel other than SSD1306 128x64 I2C change the `U8G2_...` constructor there.
   - Audio: microphone pins `AUDIO_I2S_MIC_GPIO_*`, speaker pins `AUDIO_I2S_SPK_GPIO_*`, rates, and `AUDIO_MIC_SHIFT` (16 = unity gain for an INMP441).
   - LEDs: this firmware has no LED driver. Define your pin in `pins.h` and write the driver in your own app.
6. **Register the board.**
   - Add a line to `include/boards/board_select.h`:
     ```cpp
     #elif defined(DESKBOT_BOARD_MYBOARD)
       #include "boards/myboard/pins.h"
     ```
   - Add an id in `lib/xiaozhi-library/src/boards/board_ids.h` (`#define BOARD_ID_MYBOARD 2`).
   - Map it in `include/xiaozhi_user_config.h`:
     ```cpp
     #elif defined(DESKBOT_BOARD_MYBOARD)
       #define XIAOZHI_BOARD_ID   BOARD_ID_MYBOARD
       #define XIAOZHI_BOARD_TYPE "myboard"
     ```
     (change the first `#if` there to `#if ... #elif ...`).
   - If the audio/display hardware is the same kind as the Desk buddy (INMP441 + I2S amp), copy
     `lib/xiaozhi-library/src/boards/deskbuddy/` to `.../boards/myboard/`, rename the class, and change
     `#if XIAOZHI_BOARD_ID == BOARD_ID_MYBOARD`. Its `config.h` only has to include `boards/board_select.h`.
     Different audio hardware (a codec chip) means writing a different `GetAudioCodec()` there; that code is not in this project.
7. **Select and compile.** In `platformio.ini` replace `-DDESKBOT_BOARD_DESKBUDDY` with `-DDESKBOT_BOARD_MYBOARD`
   (or make a second `[env:myboard]` with its own flag, `board = ...` and partition table) and build:
   `pio run -e <env>`.

## Checks
- Build error "No board selected": the `-DDESKBOT_BOARD_...` flag is missing or misspelled.
- Two functions on one pin: re-read the pin list; each GPIO appears once.
- A new board must be built and tested by you on hardware; this guide was written for the Desk buddy and not yet exercised with a second board.
