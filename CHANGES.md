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
