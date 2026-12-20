#ifndef XIAOZHI_CONFIG_H
#define XIAOZHI_CONFIG_H

/**
 * Xiaozhi library settings. Every value below can be changed before this file is read:
 * in the project's include/hardware/xiaozhi_board.h, or with -D flags in platformio.ini.
 */

// The board type string comes from the selected board (include/hardware/xiaozhi_board.h)
#if __has_include("hardware/xiaozhi_board.h")
#include "hardware/xiaozhi_board.h"
#endif

// Board type reported to the Xiaozhi server (console, user agent). Fallback if the board did not set one.
#ifndef XIAOZHI_BOARD_TYPE
#define XIAOZHI_BOARD_TYPE "bread-compact-wifi"
#endif

// Server that is asked for the version / activation / WebSocket address at every boot
#ifndef XIAOZHI_OTA_VERSION_URL
#define XIAOZHI_OTA_VERSION_URL "https://api.tenclass.net/xiaozhi/ota/"
#endif

// 0 (default): the Xiaozhi server is NEVER allowed to replace this firmware with its own build.
// 1: original behavior (downloads and installs whatever firmware the server offers).
#ifndef XIAOZHI_ALLOW_FIRMWARE_OTA
#define XIAOZHI_ALLOW_FIRMWARE_OTA 0
#endif

// Wake word and the audio front end (AEC / noise suppression / VAD) need the esp-sr component, which the
// Arduino core does not ship. This project starts a conversation with the button, so they are compiled out.
#ifndef XIAOZHI_USE_WAKE_WORD
#define XIAOZHI_USE_WAKE_WORD 0
#endif

#ifndef XIAOZHI_USE_AUDIO_PROCESSOR
#if XIAOZHI_USE_WAKE_WORD && (defined(CONFIG_IDF_TARGET_ESP32S3) || defined(CONFIG_IDF_TARGET_ESP32P4))
#define XIAOZHI_USE_AUDIO_PROCESSOR 1
#else
#define XIAOZHI_USE_AUDIO_PROCESSOR 0
#endif
#endif

// Echo cancellation: 0 = off, 1 = on the device, 2 = on the server
#ifndef XIAOZHI_AEC_MODE
#define XIAOZHI_AEC_MODE 0
#endif

// Send the raw microphone audio to a server for debugging (needs a server address in audio_debugger.cc)
#ifndef XIAOZHI_AUDIO_DEBUG
#define XIAOZHI_AUDIO_DEBUG 0
#endif

// Log level: 0 = none, 1 = error, 2 = warn, 3 = info, 4 = debug, 5 = verbose
#ifndef XIAOZHI_LOG_LEVEL
#define XIAOZHI_LOG_LEVEL 3
#endif

// ------------------------------------------------------------------------------------------
// The library code was written for ESP-IDF and tests the Kconfig names (CONFIG_*). These map the
// settings above onto them.
// ------------------------------------------------------------------------------------------
#if XIAOZHI_USE_AUDIO_PROCESSOR
#ifndef CONFIG_USE_AUDIO_PROCESSOR
#define CONFIG_USE_AUDIO_PROCESSOR 1
#endif
#endif

#if XIAOZHI_AEC_MODE == 1
#ifndef CONFIG_USE_DEVICE_AEC
#define CONFIG_USE_DEVICE_AEC 1
#endif
#elif XIAOZHI_AEC_MODE == 2
#ifndef CONFIG_USE_SERVER_AEC
#define CONFIG_USE_SERVER_AEC 1
#endif
#endif

#ifndef BOARD_TYPE
#define BOARD_TYPE XIAOZHI_BOARD_TYPE
#endif
#ifndef BOARD_NAME
#define BOARD_NAME XIAOZHI_BOARD_TYPE
#endif

#endif // XIAOZHI_CONFIG_H
