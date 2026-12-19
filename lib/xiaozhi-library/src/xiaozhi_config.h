#ifndef XIAOZHI_CONFIG_H
#define XIAOZHI_CONFIG_H

/**
 * Xiaozhi Arduino Library Configuration
 * 
 * 用户可以在自己的项目中创建 xiaozhi_user_config.h 来覆盖这些默认值。
 * 也可以直接修改此文件。
 */

// 尝试包含用户自定义配置
#if __has_include("xiaozhi_user_config.h")
#include "xiaozhi_user_config.h"
#endif

// ============================================================
// 板型配置 - 通过 XIAOZHI_BOARD_ID 选择
// ============================================================
// 在 xiaozhi_user_config.h 中设置，例如:
//   #include "boards/board_ids.h"
//   #define XIAOZHI_BOARD_ID BOARD_ID_ESP_BOX_3
//
// 或在 PlatformIO build_flags 中设置:
//   -DXIAOZHI_BOARD_ID=BOARD_ID_ESP_BOX_3
//
#include "boards/board_ids.h"

// Board type string (用于运行时显示/上报)
#ifndef XIAOZHI_BOARD_TYPE
#define XIAOZHI_BOARD_TYPE "bread-compact-wifi"
#endif

// ============================================================
// 语言配置
// ============================================================
#ifndef XIAOZHI_LANGUAGE
#define XIAOZHI_LANGUAGE "en-US"
#endif

// ============================================================
// OTA 配置
// ============================================================
#ifndef XIAOZHI_OTA_VERSION_URL
#define XIAOZHI_OTA_VERSION_URL "https://api.tenclass.net/xiaozhi/ota/"
#endif

// ============================================================
// 音频处理配置
// ============================================================

// Wake word / AFE need the esp-sr component (esp_afe_sr_models.h, model_path.h...), which the Arduino core
// does not ship. This project talks by button, so they are compiled out.
#ifndef XIAOZHI_USE_WAKE_WORD
#define XIAOZHI_USE_WAKE_WORD 0
#endif

// 启用音频前端处理 (AFE - AEC/NS/VAD)
// 需要 ESP32-S3 或 ESP32-P4
#ifndef XIAOZHI_USE_AUDIO_PROCESSOR
#if XIAOZHI_USE_WAKE_WORD && (defined(CONFIG_IDF_TARGET_ESP32S3) || defined(CONFIG_IDF_TARGET_ESP32P4))
#define XIAOZHI_USE_AUDIO_PROCESSOR 1
#else
#define XIAOZHI_USE_AUDIO_PROCESSOR 0
#endif
#endif

// AEC 模式: 0=关闭, 1=设备端, 2=服务器端
#ifndef XIAOZHI_AEC_MODE
#define XIAOZHI_AEC_MODE 0
#endif

// ============================================================
// Display: this project has no LVGL. The OLED is drawn by the sketch with U8g2
// (see display/desk_display.h and src/apps/AssistantApp.h).
// ============================================================

// ============================================================
// Firmware OTA
// ============================================================
// 0 (default): the Xiaozhi server is NEVER allowed to replace this firmware with its own build.
// 1: original behavior (downloads and installs whatever firmware the server offers).
#ifndef XIAOZHI_ALLOW_FIRMWARE_OTA
#define XIAOZHI_ALLOW_FIRMWARE_OTA 0
#endif

// ============================================================
// 网络配置
// ============================================================

// 使用 WiFi (默认)
#ifndef XIAOZHI_USE_WIFI
#define XIAOZHI_USE_WIFI 1
#endif

// 使用 4G 模块 (ML307)
#ifndef XIAOZHI_USE_ML307
#define XIAOZHI_USE_ML307 0
#endif

// 使用 BluFi 配网
#ifndef XIAOZHI_USE_BLUFI
#define XIAOZHI_USE_BLUFI 0
#endif

// ============================================================
// 调试配置
// ============================================================

// 启用音频调试
#ifndef XIAOZHI_AUDIO_DEBUG
#define XIAOZHI_AUDIO_DEBUG 0
#endif

// 日志级别: 0=None, 1=Error, 2=Warn, 3=Info, 4=Debug, 5=Verbose
#ifndef XIAOZHI_LOG_LEVEL
#define XIAOZHI_LOG_LEVEL 3
#endif

// ============================================================
// 将配置映射为原始 CONFIG_* 宏 (兼容原始代码)
// ============================================================

// 音频处理器
#if XIAOZHI_USE_AUDIO_PROCESSOR
#ifndef CONFIG_USE_AUDIO_PROCESSOR
#define CONFIG_USE_AUDIO_PROCESSOR 1
#endif
#endif

// AEC 模式映射
#if XIAOZHI_AEC_MODE == 1
#ifndef CONFIG_USE_DEVICE_AEC
#define CONFIG_USE_DEVICE_AEC 1
#endif
#elif XIAOZHI_AEC_MODE == 2
#ifndef CONFIG_USE_SERVER_AEC
#define CONFIG_USE_SERVER_AEC 1
#endif
#endif

// BluFi
#if XIAOZHI_USE_BLUFI
#ifndef CONFIG_USE_ESP_BLUFI_WIFI_PROVISIONING
#define CONFIG_USE_ESP_BLUFI_WIFI_PROVISIONING 1
#endif
#endif

// Board type/name for compatibility
#ifndef BOARD_TYPE
#define BOARD_TYPE XIAOZHI_BOARD_TYPE
#endif
#ifndef BOARD_NAME
#define BOARD_NAME XIAOZHI_BOARD_TYPE
#endif

#endif // XIAOZHI_CONFIG_H
