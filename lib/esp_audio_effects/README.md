# esp_audio_effects (trimmed copy)

Espressif audio effects (sample-rate conversion, bit depth, channels, EQ, mixing...). Only the ESP32-S3 archive
(`lib/esp32s3/libesp_audio_effects.a`) and the headers (`include/`) are kept. This firmware uses the sample-rate
converter (`esp_ae_rate_cvt.h`) of the Xiaozhi audio service.

It is linked with the `-L`/`-l` flags in `platformio.ini` (the folder is in `lib_ignore`, so PlatformIO does not build it).
The per-module documentation was removed; the full library is at https://github.com/espressif/esp-audio-effects.
