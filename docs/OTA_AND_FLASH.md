# Flash memory layout and OTA updates

Numbers below come from `partitions.csv`, your upload log and `tools/check_partitions.py`. Anything I could not verify is marked **unverified**.

## Hardware
ESP32-S3 N16R8: **16 MB flash** (the upload log says `Auto-detected flash size: 16MB`) and 8 MB octal PSRAM (not part of the flash layout).
Firmware size at the last build you sent (with the Wi-Fi manager, Settings app and emotion framework): 1,816,818 bytes, 44.0% of one app slot; static RAM 60,292 of 327,680 bytes (18.4%).

## Layout (`partitions.csv`, used by the build)
| Region | Offset | Size | What it holds |
|---|---|---|---|
| bootloader | 0x0000 | up to 0x8000 | second-stage bootloader (written by the upload) |
| partition table | 0x8000 | 4 KB | this table |
| `nvs` | 0x9000 | 16 KB | key-value storage: saved Wi-Fi, Xiaozhi settings, volume, device UUID, Dino high score |
| `otadata` | 0xE000 | 8 KB | says which app slot boots (the OTA switch); `boot_app0.bin` is written here |
| `ota_0` | 0x20000 | 4,128,768 B (3.94 MB) | firmware slot A |
| `ota_1` | 0x410000 | 4,128,768 B (3.94 MB) | firmware slot B |
| *unused* | 0x800000 | **8 MB** | nothing allocated |

```
0x000000 +----------------+
         | bootloader     |
0x008000 | partition table|
0x009000 | nvs 16K        |
0x00E000 | otadata 8K     |
0x020000 | ota_0  3.94 MB |  <- firmware runs from here (USB upload writes slot A)
0x410000 | ota_1  3.94 MB |  <- the other slot, target of an OTA update
0x800000 | UNUSED 8 MB    |
0x1000000+----------------+
```
Check it yourself: `python tools/check_partitions.py partitions.csv --firmware-bytes 1816818`.

## How firmware gets updated
1. **USB (PlatformIO upload).** Always works. It writes the bootloader, the table, `boot_app0.bin` and `firmware.bin` (to `ota_0`). The `nvs` partition is not touched, so saved Wi-Fi and settings stay.
2. **Xiaozhi server OTA.** The code is there (`Ota::Upgrade`: downloads into the *other* slot with `esp_ota_begin/write/end`, then `esp_ota_set_boot_partition`, then reboot). It is **switched off**: `XIAOZHI_ALLOW_FIRMWARE_OTA` is 0, so the server can never replace your firmware. When it is 1: at every boot the device asks the server for the version; if the server names a newer firmware URL it downloads it. The running slot is never modified, and the boot slot only changes after the whole image was written and checked, so an interrupted download leaves the current firmware running.
3. **ArduinoOTA from your PC (`pio run -e ota -t upload`).** Implemented in `include/net/OtaUpdate.h`, host-tested, not yet tried on the device. It writes the other app slot with the Arduino `Update` library and reboots; the OLED shows a progress bar. Password in `app/app_config.h` (`OTA_PASSWORD`) and in `[env:ota]`. Upload from a web page is not implemented.

## Rollback
**Verified on your PC:** the Arduino bootloader has `CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE=y` (line 424 of `framework-arduinoespressif32-libs/esp32s3/sdkconfig`). So the two-slot layout supports safe updates with automatic rollback:
- A firmware installed by OTA (`esp_ota_set_boot_partition`) starts as "pending verification". The firmware confirms itself with `Ota::MarkCurrentVersionValid()`, which `Application` calls only **after a successful version check with the Xiaozhi server**, so it needs Wi-Fi and a reachable server. If the new firmware resets or crashes before that, the bootloader returns to the previous slot at the next reset.
- A firmware flashed over USB is not "pending" (its `otadata` state is undefined), so it is not rolled back. This is how the ESP-IDF bootloader works as far as I know; not tested on your board.
- Consequence if you ever enable server OTA: a new firmware that cannot get online after boot (for example no Wi-Fi) is rolled back at the next reset, even if it otherwise works.
- Today nothing is pending, because server OTA is off (`XIAOZHI_ALLOW_FIRMWARE_OTA 0`), so rollback never triggers.

## Do Wi-Fi and settings survive an update?
Yes. OTA writes only the app slots and `otadata`; a USB upload of the firmware leaves `nvs` alone. They are lost only if you erase the whole flash (`pio run -t erase`) or change the `nvs` offset/size in the table.
| NVS namespace | Content | Written by |
|---|---|---|
| `wifi` | `ssid`, `pass` (your home network) | `WifiStore.h`. Xiaozhi also reads the key `ota_url` from the same namespace (an optional override of the server address); the two do not share keys |
| `audio`, `display`, `board` | volume, display settings, device UUID | Xiaozhi |
| `mqtt`, `websocket` | server connection details received at activation | Xiaozhi |
| `assets` | unused here | Xiaozhi |
| `dino` | high score | Dino app |
NVS is not encrypted.

## Fixed: `otadata` position
The first table had `otadata` at 0xD000 and a `phy_init` entry at 0xF000, but PlatformIO writes `boot_app0.bin` (the initial `otadata`, 8 KB) at **0xE000**: your build log shows `0xe000 | boot_app0.bin`. That write landed on the second half of `otadata` and on `phy_init`. It did no harm while server OTA is off, but after a real OTA update a later USB upload could keep booting the old slot, because only half of `otadata` was reset.
Now `otadata` is at 0xE000 and the unused `phy_init` entry is gone. `nvs`, both slots and the app offset (0x20000) are unchanged, so saved Wi-Fi and settings stay. The Arduino core's own tables use `otadata` at 0xE000 and have no `phy_init`. One normal USB upload writes the new table; **not yet tested on the board** (check that it boots and still connects without asking for Wi-Fi again).

## Limits when the firmware grows
- One slot is 4,128,768 bytes. Over that the build stops with "program size greater than maximum allowed". At 1.82 MB there are 2.31 MB free per slot.
- The OTA slots must stay equal and 64 KB aligned; app partitions must not overlap `otadata` or `nvs`.
- If you ever need more: `docs/partitions.16mb-proposal.csv` (two 6 MB slots, 64 KB crash dump, 3.75 MB spare storage; validated with the checker, not applied; it already uses the corrected `otadata` position). Changing offsets needs a USB flash, and OTA cannot do it.
