#ifndef XIAOZHI_H
#define XIAOZHI_H

/**
 * Xiaozhi AI Voice Assistant - Arduino Library
 * 
 * 从 xiaozhi-esp32 IDF 项目移植而来的 Arduino 库。
 * 支持多种 ESP32 开发板的 AI 语音助手框架。
 * 
 * 使用方法:
 *   #include <Xiaozhi.h>
 * 
 *   void setup() {
 *       Xiaozhi.begin();
 *   }
 *   void loop() {
 *       // nothing to do for Xiaozhi, it runs in its own tasks
 *   }
 */

#include <Arduino.h>
#include "xiaozhi_config.h"

// 核心模块
#include "application.h"
#include "device_state.h"
#include "device_state_machine.h"
#include "settings.h"
#include "system_info.h"
#include "ota.h"
#include "mcp_server.h"

// 音频模块
#include "audio/audio_codec.h"
#include "audio/audio_service.h"

// 协议模块
#include "protocols/protocol.h"

// 显示模块
#include "display/display.h"
#include "display/desk_display.h"

// Board 抽象层
#include "boards/common/board.h"

/**
 * XiaozhiClass - Arduino 风格的包装类
 * 
 * 提供简洁的 Arduino API 来使用小智语音助手功能。
 * 在内部使用 Application 单例管理所有功能。
 */
class XiaozhiClass {
public:
    XiaozhiClass() = default;
    ~XiaozhiClass() = default;

    /**
     * WiFi credentials for the standard Arduino WiFi connection. Call BEFORE begin().
     * Empty ssid = use the credentials Arduino WiFi saved in flash from an earlier connection.
     */
    void setWifi(const char* ssid, const char* password);

    /**
     * Start Xiaozhi. Call once in setup().
     * Returns immediately: all the heavy work (NVS, audio, network, protocol) runs in its own
     * FreeRTOS task with a big stack, so the Arduino loop() (OLED animation, button) keeps running.
     * Use isReady() to know when the assistant is up.
     */
    void begin();

    /**
     * Kept for compatibility. Does nothing: Xiaozhi runs in its own tasks,
     * so there is nothing to pump from loop().
     */
    void loop();

    /** true once Application::Initialize() has finished (display, audio and network are started) */
    bool isReady() const { return ready_; }

    /**
     * 获取当前设备状态 (only valid when isReady())
     */
    DeviceState getState() const;

    /**
     * 获取状态名称字符串
     */
    const char* getStateName() const;

    /**
     * 触发聊天状态切换 (开始/停止对话)
     */
    void toggleChat();

    /**
     * 开始监听
     */
    void startListening();

    /**
     * 停止监听
     */
    void stopListening();

    /**
     * Drop the WiFi connection and connect again (there is no setup hotspot any more).
     * Kept under the old name so existing sketches still compile.
     */
    void enterWifiConfig();

    /**
     * 设置音量 (0-100)
     */
    void setVolume(int volume);

    /**
     * 获取当前音量
     */
    int getVolume() const;

    /**
     * 重启设备
     */
    void reboot();

    /**
     * 是否检测到语音
     */
    bool isVoiceDetected() const;

    /**
     * 获取 Application 实例 (高级用法)
     */
    Application& getApplication();

    /**
     * 获取 Board 实例 (高级用法)
     */
    Board& getBoard();

    /**
     * 获取 McpServer 实例 (高级用法)
     */
    McpServer& getMcpServer();

private:
    volatile bool initialized_ = false;   // begin() was called
    volatile bool ready_ = false;         // Initialize() finished
    TaskHandle_t main_task_handle_ = nullptr;
    char wifi_ssid_[33] = {0};
    char wifi_pass_[65] = {0};

    static void mainTaskFunc(void* param);
};

// 全局实例
extern XiaozhiClass Xiaozhi;

#endif // XIAOZHI_H
