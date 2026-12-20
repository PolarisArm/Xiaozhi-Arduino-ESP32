#ifndef XIAOZHI_H
#define XIAOZHI_H

/**
 * Xiaozhi AI Voice Assistant - Arduino Library
 * 
 * Arduino library ported from the xiaozhi-esp32 IDF project.
 * AI voice assistant framework for ESP32 boards.
 * 
 * Usage:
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

// Core modules
#include "application.h"
#include "device_state.h"
#include "device_state_machine.h"
#include "settings.h"
#include "system_info.h"
#include "ota.h"
#include "mcp_server.h"

// Audio modules
#include "audio/audio_codec.h"
#include "audio/audio_service.h"

// Protocol modules
#include "protocols/protocol.h"

// Display module
#include "display/display.h"
#include "display/desk_display.h"

// Board abstraction layer
#include "boards/common/board.h"

/**
 * XiaozhiClass - Arduino-style wrapper class
 * 
 * Simple Arduino API for the Xiaozhi voice assistant.
 * Uses the Application singleton internally to manage everything.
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
     * Let the sketch's own Wi-Fi manager own the connection. Call BEFORE begin().
     * Xiaozhi then waits for the network instead of connecting by itself.
     */
    void useExternalWifi();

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
     * Get the current device state (only valid when isReady())
     */
    DeviceState getState() const;

    /**
     * Get the state name as a string
     */
    const char* getStateName() const;

    /**
     * Toggle the chat state (start / stop the conversation)
     */
    void toggleChat();

    /**
     * Start listening
     */
    void startListening();

    /**
     * Stop listening
     */
    void stopListening();

    /**
     * Drop the WiFi connection and connect again (there is no setup hotspot any more).
     * Kept under the old name so existing sketches still compile.
     */
    void enterWifiConfig();

    /**
     * Set the volume (0-100)
     */
    void setVolume(int volume);

    /**
     * Get the current volume
     */
    int getVolume() const;

    /**
     * Restart the device
     */
    void reboot();

    /**
     * Whether voice is detected
     */
    bool isVoiceDetected() const;

    /**
     * Get the Application instance (advanced)
     */
    Application& getApplication();

    /**
     * Get the Board instance (advanced)
     */
    Board& getBoard();

    /**
     * Get the McpServer instance (advanced)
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

// Global instance
extern XiaozhiClass Xiaozhi;

#endif // XIAOZHI_H
