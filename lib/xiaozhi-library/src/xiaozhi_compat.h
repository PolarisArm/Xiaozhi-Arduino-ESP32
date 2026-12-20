#ifndef XIAOZHI_COMPAT_H
#define XIAOZHI_COMPAT_H

/**
 * Xiaozhi Arduino library - ESP-IDF Kconfig compatibility.
 *
 * Maps the settings in xiaozhi_config.h onto the CONFIG_* macros the original code tests.
 * The CONFIG_IDF_TARGET_*, CONFIG_FREERTOS_*, CONFIG_SPIRAM_* ... macros come from the Arduino-ESP32
 * core (sdkconfig.h) and are not defined here.
 */

#include "xiaozhi_config.h"

// esp-sr stand-in: the type only has to exist; without esp-sr no model list is ever created
#if !XIAOZHI_USE_WAKE_WORD
struct srmodel_list_t;
#endif

#ifndef CONFIG_OTA_URL
#define CONFIG_OTA_URL XIAOZHI_OTA_VERSION_URL
#endif

#if XIAOZHI_AUDIO_DEBUG
#ifndef CONFIG_USE_AUDIO_DEBUGGER
#define CONFIG_USE_AUDIO_DEBUGGER 1
#endif
#endif

#ifndef CONFIG_SEND_WAKE_WORD_DATA
#define CONFIG_SEND_WAKE_WORD_DATA 1
#endif

#include <sdkconfig.h>
#undef CONFIG_LOG_DEFAULT_LEVEL
#define CONFIG_LOG_DEFAULT_LEVEL XIAOZHI_LOG_LEVEL

#endif // XIAOZHI_COMPAT_H
