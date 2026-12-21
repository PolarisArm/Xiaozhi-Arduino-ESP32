# Xiaozhi integration cleanup

## Removed
- lib/button, lib/esp_codec_dev, lib/esp-wifi-connect
- lib/esp-ml307: AT modem + ML307/EC801E drivers (kept: the plain-WiFi socket layer, see "Kept")
- lib/esp_audio_codec, lib/esp_audio_effects: every chip folder except esp32s3, test apps, examples
- xiaozhi-library: led/, display/lvgl_display (gif, jpg), lcd/oled/emote displays, all boards except
  common + deskbuddy (deskbuddy IS the adapted bread-compact-wifi: raw I2S simplex, no codec),
  codec-chip drivers (es8311/8374/8388/8389/box), blufi, afsk, camera/video, knob, button, ML307/NT26/RNDIS
  boards, axp2101/sy6970/battery helpers, other locales (en-US only), stale scripts and platformio.txt
- include/: lvgl port + emoji/cbin fonts; stray root xiaozhi_user_config.h

## Kept on purpose
- lib/esp_audio_effects (esp32s3 .a only): audio_service.cc uses esp_ae_rate_cvt (sample-rate converter)
- lib/esp-ml307 (trimmed): provides Http / WebSocket / Mqtt / Tcp / Ssl / Udp used by the protocols

## Changed
- WifiBoard rewritten on Arduino WiFi.h (WiFi.begin / onEvent / RSSI). No hotspot portal: credentials come
  from WIFI_SSID / WIFI_PASS (Xiaozhi.setWifi) or from the flash credentials Arduino WiFi saved.
  Xiaozhi.enterWifiConfig() now means "reconnect".
- esp-sr (wake word / AFE) compiled out behind XIAOZHI_USE_WAKE_WORD=0 (esp-sr is not in the Arduino core).
- LED hooks removed from Board / Application.
- platformio.ini: include paths + -L/-l for the esp32s3 archives (they were missing before), no duplicate
  XIAOZHI_BOARD_ID defines.
- src/Net.h: networkUp() = WiFi.status() == WL_CONNECTED.

## U8g2 bridge
Already in place: DeskDisplay (lib/.../display/desk_display.*) implements Xiaozhi's Display, stores status /
emotion / chat / popup thread-safely, and AssistantApp (src/apps) reads it and draws with U8g2 on the loop
task, so only one task touches I2C. No further class was needed.

## Build-fix rounds (from your compile logs)
Cause: the bundled `esp-ml307` is older than `xiaozhi-library`, so a few APIs differ.

Round 1
- audio_service.cc: `IsAfeWakeWord()` guarded with XIAOZHI_USE_WAKE_WORD (AfeWakeWord needs esp-sr)
- wifi_board.cc: include audio/audio_codec.h (AudioCodec was only forward-declared)
- ota.cc: `CreateHttp()` returns a raw `Http*`, now wrapped in `std::unique_ptr<Http>` (both call sites);
  `GetLastError()` replaced by `ESP_FAIL`
- esp-ml307 headers: added `Mqtt::GetLastError()` (always 0) and `WebSocket::GetLastError()` (set on connect failure)

Round 2
- protocols: `CreateMqtt` / `CreateUdp` / `CreateWebSocket` return raw pointers here, so the members are
  assigned with `.reset(...)` (mqtt_protocol.cc:82 and :242, websocket_protocol.cc:95)

## Open notes
- Not yet compiled by me; each round above came from your build output.
- src/r.cpp (fully commented-out old Adafruit sketch) still makes the dependency scanner build the Adafruit
  GFX/SSD1306 libraries. Delete or move it to stop that.
- Possible next failures: `mqtt_client.h` / `esp_crt_bundle.h` missing in pioarduino (fallback: WebSocket only),
  or undefined `esp_opus_*` / `esp_ae_*` at link time (check the -L/-l flags in platformio.ini).
- src/config.h holds the Wi-Fi password in plain text.

## Project layout + mic fix (round 3)
- Mic level: `NoAudioCodec::Read()` shift changed from `>> 12` to `>> 16` (the default was +24 dB and clipped
  speech, which hurt recognition).
- src/ now holds main.cpp only. All DeskBot headers moved to include/ with the same sub-folders
  (apps/, face/, ui/), so every existing #include keeps working. Docs -> docs/DeskBot.md, old sketches and
  notes (r.cpp, m.txt, ma.txt) -> old/ (not compiled, so the Adafruit libraries are no longer pulled in).
- platformio.ini: `build_src_filter = +<main.cpp>`.

## Phase 2: boards and configuration (not yet built by me)
- Hardware in ONE place per board: `include/boards/deskbuddy/pins.h` (OLED I2C, button, MPU address, mic and
  speaker pins, audio rates, `AUDIO_MIC_SHIFT`). Pins are the ones you gave me: mic WS 40 / SCK 42 / SD 41,
  speaker DIN 7 / BCLK 5 / LRC 6, OLED SDA 8 / SCL 9, button 10.
- Board chosen by one flag, `-DDESKBOT_BOARD_DESKBUDDY` in platformio.ini (`include/boards/board_select.h`).
  `include/boards/_template/pins.h` + `docs/ADDING_A_BOARD.md` explain adding another board.
- `lib/.../boards/deskbuddy/config.h` now only includes the project's board file (no duplicate pins).
- `include/xiaozhi_user_config.h` maps the board flag to Xiaozhi's board id.
- Shared settings split: `config/features.h` (BOOT_ANIMATION), `config/tuning.h` (button, motion, tilt, menu,
  FRAME_MS), `config/app_config.h` (time zone / NTP). `include/config.h` just includes them all, so existing code is unchanged.
- **Wi-Fi credentials removed from the source** (`WIFI_SSID` / `WIFI_PASS` and the `Xiaozhi.setWifi()` call in main.cpp).
  Until the Wi-Fi manager (Phase 3) exists the device reconnects only with credentials Arduino WiFi already saved in
  flash from an earlier connection. A freshly erased flash cannot join any network until Phase 3.
- Mic shift is now `AUDIO_MIC_SHIFT` (default 16) from the board file instead of a literal in `no_audio_codec.cc`.
- Stale Wi-Fi comments updated.
- Checked on the host only: the config headers compile and `#error` fires when no board flag is set.

## Phase 3: Wi-Fi manager, Settings, activation code (not yet built by me)
- `include/net/WifiManager.h`: saved-network connect, retries, reconnect, setup network (`DeskBot-Setup`) with a
  captive-portal page (scan, connect, result), credentials saved in NVS only after a successful connect.
  Uses Arduino `WebServer`, `DNSServer`, `Preferences`. Settings in `config/app_config.h`. See `docs/WIFI_MANAGER.md`.
- `WifiBoard`: `SetExternalManager(true)` (via `Xiaozhi.useExternalWifi()`): Xiaozhi no longer calls `WiFi.begin()`,
  it only reports connect / disconnect. The "Scanning Wi-Fi" popup is not shown in this mode.
- `Display::SetActivationInfo()` (+ `DeskDisplay` state `activated`, `activation_code`, `activation_message`);
  `Application` calls it when the code is shown and when activation finishes.
- `include/apps/SettingsApp.h`: pages Wi-Fi, Xiaozhi (verification code / activated), Device (MAC, heap, PSRAM, uptime,
  build date, FPS). Menu entry "Settings" with a gear icon (`iconSettings`).
- Assistant app triple click now calls `wifiManager.reconnect()`.
- **First boot after this change opens the setup network**: the Arduino-saved credentials of earlier builds are not
  migrated. Enter the Wi-Fi once on the setup page.
- Rough balance check of the new files only; no compile.

## Phase 3b: one config file, two folders (decision from you)
Replaces the layout described in Phase 2 / 3 above:
```
include/config.h                 THE config file; the only one code includes
include/hardware/                the board
    board_select.h               picks the board from -DDESKBOT_BOARD_<NAME>
    deskbuddy/pins.h             pins, display size, audio rates for this board
    _template/pins.h             copy-me for a new board
    xiaozhi_board.h              board id for Xiaozhi (was include/xiaozhi_user_config.h)
include/app/app_config.h         everything else: features, timing, motion/tilt, menu, time zone, Wi-Fi setup
```
- `include/boards/`, `include/config/` (three files, now merged into `app/app_config.h`) and the root
  `include/xiaozhi_user_config.h` are gone. `xiaozhi_config.h` now looks for `hardware/xiaozhi_board.h`.
- Path updates in `no_audio_codec.cc`, the lib board `config.h`, `WifiManager.h`, `platformio.ini`, docs.
- Phase 5 (games / Dino) skipped by decision. Dino stays exactly as it was.

## Phase 4: emotions and faces (host-tested mapping only; not built by me)
- `face/EmotionMap.h`: the Xiaozhi -> DeskBot table in one place; `emotionFromXiaozhi()`; `linkXiaozhiEmotion()`;
  unknown / empty names give the normal face. A host test checks every line equals the old hard-coded mapping.
  `AssistantApp::emoFromName()` now just calls it.
- `face/Emotions.h`: `E_COUNT`, `registerEmotion()`, `preset()` handles custom emotions, new `Preset` fields
  `ease` (transition speed) and `mini` (chat-header face), `emotionName()`, `easeOf()`. Built-in emotions unchanged.
- `face/FaceStyle.h`, `face/Faces.h`: face interface + registry; `Face` ("eyes") derives from it, unchanged drawing.
  `BuddyApp` and `AssistantApp` draw through the active face (created on first use) and apply `ease`.
- `face/Custom.h` (empty `registerCustomAssets()`), called from `main.cpp`; `FACE_STYLE "eyes"` in `app/app_config.h`.
- `docs/EMOTIONS_AND_FACES.md`: mapping table, framework, examples.
- Phase 5 (games / Dino) skipped by decision.

## Phase 3c: Wi-Fi manager split up, IP banner (host-tested logic; not built by me)
- `WifiManager.h` was one 280-line file; now `WifiManager.h` (state machine only), `WifiStore.h` (flash),
  `WifiPortal.h` (setup network + web server), `WifiPortalPage.h` (HTML). Same behavior and same public API.
- New `ui/WifiBanner.h`, drawn from `main.cpp` after every app: shows `Wi-Fi connected` + SSID + **IP address** for 8 s,
  the setup network name/password when it opens, and the **address to open when a phone joins** the setup network.
- `tools/host_tests/`: host-side checks of the Wi-Fi state machine, the page submit logic (wrong network never
  replaces the saved one) and the emotion map. All pass on the PC with fake Arduino classes.
- The setup network name/password are constants in `app/app_config.h` (documented in `docs/WIFI_MANAGER.md`).
- If you copied zips over your project, delete the old leftovers: `include/boards/`, `include/config/` and any root `xiaozhi_user_config.h`.

## Camera and backlight code removed
- Deleted `boards/common/camera.h`, `backlight.h`, `backlight.cc`. Removed their hooks: `Board::GetCamera()/GetBacklight()`,
  the "set screen brightness" MCP tool, the camera URL handling in `McpServer::ParseCapabilities()` (now empty), and the
  brightness field in `WifiBoard::GetDeviceStatusJson()`. This device has neither. Not compiled by me.

## Library cleanup: board ids and Chinese text
- **Board ids removed.** `boards/board_ids.h` is deleted. The one flag `-DDESKBOT_BOARD_<NAME>` (platformio.ini) now selects
  the board everywhere: `board_select.h` for the pins and a plain `#if defined(DESKBOT_BOARD_DESKBUDDY)` guard in
  `deskbuddy_board.cc`. `include/hardware/xiaozhi_board.h` only holds the board type string for the Xiaozhi server.
  Adding a board is now: pins file + one line in `board_select.h` + one line in `xiaozhi_board.h` (see `docs/ADDING_A_BOARD.md`).
- **`xiaozhi_config.h` / `xiaozhi_compat.h` rewritten in English and trimmed**: removed the unused language, Wi-Fi/ML307/BluFi
  switches, the language block, and the long "defined by the core" comment lists. Kept every setting the code uses.
- **All Chinese comments and log messages in `lib/` translated to English** (about 330 lines in `Xiaozhi.h`, `ota.cc`, `board.cc`,
  `mcp_server.*`, `mqtt_protocol.cc`, the `esp-ml307` HTTP / WebSocket / TCP / TLS files, `ogg_demuxer.*`, the scripts).
  No code changed, only comments and 8 log texts. A scan of the whole project finds no Chinese text left.
- **Deleted**: `lib/esp_audio_effects/docs/` (about 30 files, mostly Chinese, documentation of effects this firmware does not use),
  the Chinese `lib/esp-ml307/README.md`. `esp_audio_effects/README.md` is now a short English note.
- `generate_lang_config.py` / `generate_sound_data.py` default language is `en-US` (the only locale left).
- Not compiled by me: build it and paste the log. Host checks (config headers, Wi-Fi logic, emotion map) pass.

## Phase 6: OTA and flash layout (documentation and tools only, partitions.csv NOT changed)
- `docs/OTA_AND_FLASH.md`: layout table and diagram, update methods, rollback, what survives an update, NVS namespaces, limits.
- `tools/check_partitions.py`: checks a partition CSV (overlaps, alignment, flash size, slot usage, otadata/boot_app0 position).
  Run on the current table: OK, plus a warning (below). Negative test (overlapping slots) is reported correctly.
- Finding: `partitions.csv` has `otadata` at 0xD000, but PlatformIO writes `boot_app0.bin` at 0xE000 (seen in your build log).
  Harmless while server OTA is off. Proposed fix in `docs/partitions.recommended.csv` (not applied) and an optional bigger layout in
  `docs/partitions.16mb-proposal.csv` (not applied).
- Unverified: whether the Arduino bootloader has rollback enabled (check command in the doc).

## Fixes after the first device test
- **Time was 6 h too far ahead (12:22 AM instead of 6:22 PM).** `Ota` added the server's `timezone_offset` to the system clock, and
  `TZ_POSIX` (UTC+6) added the zone again. The clock now keeps real UTC and only `TZ_POSIX` applies the zone (`ota.cc`).
  This is a diagnosis from the numbers (shown time = real time + 6 h), not yet confirmed on the device.
- **"Wi-Fi connected + IP" banner only after first-time setup** (a network typed on the setup page). Normal boots and reconnects
  with the saved network show nothing; the IP stays on the Settings Wi-Fi page. Host tests updated.
- **`partitions.csv` changed:** `otadata` at 0xE000, `phy_init` entry removed (see `docs/OTA_AND_FLASH.md`). `nvs`, slots and app offset unchanged.
  `docs/partitions.recommended.csv` removed (it is now the real table).
- Build with the board-id / camera / backlight removal confirmed on your PC (file checks).

## Clock independent of Xiaozhi (replaces the clock fix above)
- `net/TimeSync.h`: the clock's own NTP sync, started as soon as Wi-Fi is up, whichever app is open. Applies `TZ_POSIX`.
- **Xiaozhi no longer sets the system clock** (`ota.cc`: the `settimeofday` code is gone; the server time is only noted).
  That also removes the double time-zone shift: the clock holds real UTC from NTP and `TZ_POSIX` adds UTC+6.
- `ClockApp` no longer starts NTP and does not use Xiaozhi; it waits for `timeSync.synced()`.
- `tools/host_tests/time_sync.cpp` checks: starts once and only with Wi-Fi, `synced()` follows the SNTP callback, zone applied.
- If NTP (UDP port 123) is blocked on your network the clock stays on "Syncing time".
- Not compiled by me.

## Rollback verified
- Your sdkconfig has `CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE=y`: rollback IS enabled (my earlier guess "off" was wrong).
  `docs/OTA_AND_FLASH.md` rewritten accordingly. Server OTA stays off, so nothing is ever pending today.
- `mqtt_client.h` exists in pioarduino (the build links the MQTT protocol): the earlier open question is closed.

## README
- `README.md` rewritten (22 sections) from the code as it is, with a status table of what was seen working on the device and what is still untested. Old `docs/DeskBot.md` removed (replaced by the README).

## Update over Wi-Fi (ArduinoOTA), after your "everything works"
- `include/net/OtaUpdate.h` + settings `OTA_ENABLED`, `OTA_HOSTNAME`, `OTA_PASSWORD` in `app/app_config.h`; started from `main.cpp` once Wi-Fi is up,
  progress screen on the OLED (`drawOtaProgress`), `[env:ota]` in `platformio.ini` (`pio run -e ota -t upload`). USB upload is unchanged.
- Never runs with an empty password. `README.md` status table now marks the earlier features as confirmed by you.
- Host test `tools/host_tests/ota_update.cpp` passes. Not compiled or tried on the device. Not done: showing the hostname on the Settings screen (no free row).
