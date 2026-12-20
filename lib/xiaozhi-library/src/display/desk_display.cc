#include "desk_display.h"

#include <esp_timer.h>
#include <esp_log.h>

#define TAG "DeskDisplay"

DeskDisplay* DeskDisplay::instance_ = nullptr;

DeskDisplay::DeskDisplay(int width, int height) {
    width_ = width;
    height_ = height;
    mutex_ = xSemaphoreCreateRecursiveMutex();
    state_.status = "Starting";
    state_.emotion = "neutral";
    instance_ = this;
}

DeskDisplay::~DeskDisplay() {
    if (instance_ == this) instance_ = nullptr;
    if (mutex_) vSemaphoreDelete(mutex_);
}

bool DeskDisplay::Lock(int timeout_ms) {
    TickType_t ticks = (timeout_ms <= 0) ? portMAX_DELAY : pdMS_TO_TICKS(timeout_ms);
    return xSemaphoreTakeRecursive(mutex_, ticks) == pdTRUE;
}

void DeskDisplay::Unlock() {
    xSemaphoreGiveRecursive(mutex_);
}

void DeskDisplay::GetState(State& out) {
    DisplayLockGuard lock(this);
    if (!state_.notification.empty() && esp_timer_get_time() >= notification_until_us_) {
        state_.notification.clear();                 // popup expired
    }
    out = state_;
}

void DeskDisplay::SetStatus(const char* status) {
    DisplayLockGuard lock(this);
    state_.status = status ? status : "";
}

void DeskDisplay::ShowNotification(const char* notification, int duration_ms) {
    DisplayLockGuard lock(this);
    state_.notification = notification ? notification : "";
    notification_until_us_ = esp_timer_get_time() + (int64_t)duration_ms * 1000;
}

void DeskDisplay::SetEmotion(const char* emotion) {
    DisplayLockGuard lock(this);
    state_.emotion = emotion ? emotion : "neutral";
    state_.emotion_version++;
}

void DeskDisplay::SetChatMessage(const char* role, const char* content) {
    DisplayLockGuard lock(this);
    state_.chat_role = role ? role : "";
    state_.chat_text = content ? content : "";
    state_.chat_version++;
}

void DeskDisplay::ClearChatMessages() {
    DisplayLockGuard lock(this);
    state_.chat_role.clear();
    state_.chat_text.clear();
    state_.chat_version++;
}

void DeskDisplay::SetActivationInfo(bool activated, const char* code, const char* message) {
    DisplayLockGuard lock(this);
    state_.activated = activated;
    state_.activation_code = code ? code : "";
    state_.activation_message = message ? message : "";
}

void DeskDisplay::SetPowerSaveMode(bool on) {
    ESP_LOGI(TAG, "SetPowerSaveMode: %d (ignored)", on);
}

void DeskDisplay::UpdateStatusBar(bool update_all) {
    // Nothing to do: the sketch redraws everything ~30 times a second.
}
