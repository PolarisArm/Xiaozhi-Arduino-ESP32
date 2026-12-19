#ifndef XIAOZHI_COMPAT_H
#define XIAOZHI_COMPAT_H

/**
 * Xiaozhi Arduino Library - ESP-IDF Kconfig 兼容层
 * 
 * 此文件将 Arduino 配置映射为原始代码中使用的 CONFIG_* 宏。
 * ESP-IDF 内置的 CONFIG_IDF_TARGET_* 等宏由 Arduino-ESP32 核心提供，无需额外定义。
 */

#include "xiaozhi_config.h"

// ============================================================
// Language: English by default (regenerate assets/lang_config.h to change it)
// ============================================================
#ifndef CONFIG_LANGUAGE_EN_US
#if !defined(CONFIG_LANGUAGE_ZH_CN) && !defined(CONFIG_LANGUAGE_JA_JP) && \
    !defined(CONFIG_LANGUAGE_ZH_TW) && !defined(CONFIG_LANGUAGE_KO_KR) && \
    !defined(CONFIG_LANGUAGE_DE_DE) && !defined(CONFIG_LANGUAGE_FR_FR) && \
    !defined(CONFIG_LANGUAGE_ES_ES) && !defined(CONFIG_LANGUAGE_IT_IT) && \
    !defined(CONFIG_LANGUAGE_PT_PT) && !defined(CONFIG_LANGUAGE_RU_RU)
#define CONFIG_LANGUAGE_EN_US 1
#endif
#endif

// ============================================================
// esp-sr stand-in: the type only has to exist; no model list is ever created without esp-sr
// ============================================================
#if !XIAOZHI_USE_WAKE_WORD
struct srmodel_list_t;
#endif

// ============================================================
// OTA URL
// ============================================================
#ifndef CONFIG_OTA_URL
#define CONFIG_OTA_URL XIAOZHI_OTA_VERSION_URL
#endif

// ============================================================
// 音频调试
// ============================================================
#if XIAOZHI_AUDIO_DEBUG
#ifndef CONFIG_USE_AUDIO_DEBUGGER
#define CONFIG_USE_AUDIO_DEBUGGER 1
#endif
#endif

// ============================================================
// 唤醒词相关
// ============================================================
#ifndef CONFIG_SEND_WAKE_WORD_DATA
#define CONFIG_SEND_WAKE_WORD_DATA 1
#endif

// ============================================================
// 日志级别
// ============================================================
#include <sdkconfig.h>
#undef CONFIG_LOG_DEFAULT_LEVEL
#define CONFIG_LOG_DEFAULT_LEVEL XIAOZHI_LOG_LEVEL

// ============================================================
// SoC 特性检测 (由 ESP-IDF/Arduino-ESP32 提供，这里提供默认值)
// ============================================================
// CONFIG_IDF_TARGET_ESP32S3 - 由 Arduino-ESP32 core 自动定义
// CONFIG_IDF_TARGET_ESP32P4 - 由 Arduino-ESP32 core 自动定义
// CONFIG_IDF_TARGET_ESP32C5 - 由 Arduino-ESP32 core 自动定义
// CONFIG_IDF_TARGET        - 由 Arduino-ESP32 core 自动定义

// ============================================================
// FreeRTOS 配置 (由 Arduino-ESP32 core 提供)
// ============================================================
// CONFIG_FREERTOS_NUMBER_OF_CORES - 由底层 sdkconfig 定义

// ============================================================
// 蓝牙配置 (由 Arduino-ESP32 core 提供)
// ============================================================
// CONFIG_BT_BLUEDROID_ENABLED - 由 sdkconfig 定义
// CONFIG_BT_NIMBLE_ENABLED - 由 sdkconfig 定义
// CONFIG_BT_CONTROLLER_ENABLED - 由 sdkconfig 定义

// ============================================================
// PSRAM 配置 (由 Arduino-ESP32 core 提供)
// ============================================================
// CONFIG_SPIRAM_SUPPORT - 由 sdkconfig 定义
// CONFIG_SPIRAM_USE_MALLOC - 由 sdkconfig 定义
// CONFIG_SPIRAM_USE_CAPS_ALLOC - 由 sdkconfig 定义

#endif // XIAOZHI_COMPAT_H
