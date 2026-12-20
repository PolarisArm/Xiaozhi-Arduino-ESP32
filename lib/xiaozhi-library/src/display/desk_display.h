#ifndef DESK_DISPLAY_H
#define DESK_DISPLAY_H

// DeskDisplay: the Display that Xiaozhi talks to on this project.
//
// It does NOT draw anything. Xiaozhi runs in its own FreeRTOS tasks and only calls the
// setters below (SetStatus, SetEmotion, SetChatMessage, ShowNotification). They store the
// text in a small thread-safe state. The Arduino sketch (AssistantApp) reads that state with
// GetState() and draws it with U8g2 from loop(), so only ONE task ever touches the OLED / I2C.

#include "display.h"

#include <string>
#include <stdint.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

class DeskDisplay : public Display {
public:
    struct State {
        std::string status;          // "Listening...", "Speaking...", "Standby"...
        std::string emotion;         // "neutral", "happy", "thinking"... (Xiaozhi emotion names)
        std::string chat_role;       // "user", "assistant" or "system"
        std::string chat_text;       // last chat line
        std::string notification;    // short popup text (empty when expired)
        uint32_t    chat_version = 0;    // +1 every time the chat text changes (restart scrolling)
        uint32_t    emotion_version = 0; // +1 every time SetEmotion is called
        bool        activated = false;   // Xiaozhi activation finished (no code to show any more)
        std::string activation_code;     // verification code while activation is pending, else empty
        std::string activation_message;  // server text that goes with the code
    };

    DeskDisplay(int width, int height);
    ~DeskDisplay();

    // The one DeskDisplay (nullptr until the board has been created by Xiaozhi.begin()).
    static DeskDisplay* Instance() { return instance_; }

    // Copy of the current state. Safe to call from any task.
    void GetState(State& out);

    // ---- Display interface (called by Xiaozhi from its own tasks) ----
    using Display::ShowNotification;
    void SetStatus(const char* status) override;
    void ShowNotification(const char* notification, int duration_ms = 3000) override;
    void SetEmotion(const char* emotion) override;
    void SetChatMessage(const char* role, const char* content) override;
    void ClearChatMessages() override;
    void SetActivationInfo(bool activated, const char* code, const char* message) override;
    void SetPowerSaveMode(bool on) override;
    void UpdateStatusBar(bool update_all = false) override;

private:
    static DeskDisplay* instance_;
    SemaphoreHandle_t mutex_ = nullptr;
    State state_;
    int64_t notification_until_us_ = 0;

    bool Lock(int timeout_ms = 0) override;
    void Unlock() override;
};

#endif // DESK_DISPLAY_H
