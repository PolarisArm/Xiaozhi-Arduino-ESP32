#include "Xiaozhi.h"
#include "boards/common/wifi_board.h"
#include <esp_log.h>
#include <nvs_flash.h>
#include <string.h>

#define TAG "Xiaozhi"

// Global instance
XiaozhiClass Xiaozhi;

void XiaozhiClass::setWifi(const char* ssid, const char* password) {
    wifi_ssid_[0] = 0;
    wifi_pass_[0] = 0;
    if (ssid) strlcpy(wifi_ssid_, ssid, sizeof(wifi_ssid_));
    if (password) strlcpy(wifi_pass_, password, sizeof(wifi_pass_));
}

void XiaozhiClass::useExternalWifi() {
    WifiBoard::SetExternalManager(true);
}

void XiaozhiClass::begin() {
    if (initialized_) {
        ESP_LOGW(TAG, "Already initialized");
        return;
    }
    initialized_ = true;

    // Everything that can block (NVS, board + audio init, network start) runs in its own task.
    // The Arduino loop task (8 KB stack, drives the OLED and the button) must not be used for it.
    BaseType_t ok = xTaskCreatePinnedToCore(
        mainTaskFunc,
        "xiaozhi_main",
        16 * 1024,        // Initialize() builds the audio service, MCP tools, JSON: needs a big stack
        this,
        5,                // below the 10 that Application::Run() raises itself to once initialized
        &main_task_handle_,
        tskNO_AFFINITY
    );
    if (ok != pdPASS) {
        ESP_LOGE(TAG, "Could not create the xiaozhi_main task (out of memory?)");
        initialized_ = false;
    }
}

void XiaozhiClass::mainTaskFunc(void* param) {
    auto* self = static_cast<XiaozhiClass*>(param);

    // NVS holds the WiFi list, device settings and the activation data
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_LOGW(TAG, "Erasing NVS flash to fix corruption");
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    // WiFi credentials from the sketch go to the Arduino-WiFi board (no Xiaozhi-side SSID list)
    WifiBoard::SetCredentials(self->wifi_ssid_, self->wifi_pass_);

    auto& app = Application::GetInstance();
    app.Initialize();
    self->ready_ = true;
    ESP_LOGI(TAG, "Xiaozhi initialized successfully");

    app.Run();   // never returns: the main event loop
    vTaskDelete(nullptr);
}

void XiaozhiClass::loop() {
    // Intentionally empty (the original version slept 100 ms here, which slowed the whole sketch).
}

DeviceState XiaozhiClass::getState() const {
    return Application::GetInstance().GetDeviceState();
}

const char* XiaozhiClass::getStateName() const {
    return DeviceStateMachine::GetStateName(getState());
}

void XiaozhiClass::toggleChat() {
    if (ready_) Application::GetInstance().ToggleChatState();
}

void XiaozhiClass::startListening() {
    if (ready_) Application::GetInstance().StartListening();
}

void XiaozhiClass::stopListening() {
    if (ready_) Application::GetInstance().StopListening();
}

void XiaozhiClass::enterWifiConfig() {
    if (!ready_) return;
    static_cast<WifiBoard&>(Board::GetInstance()).Reconnect();
}

void XiaozhiClass::setVolume(int volume) {
    auto* codec = Board::GetInstance().GetAudioCodec();
    if (codec) {
        codec->SetOutputVolume(volume);
    }
}

int XiaozhiClass::getVolume() const {
    auto* codec = Board::GetInstance().GetAudioCodec();
    if (codec) {
        return codec->output_volume();
    }
    return 0;
}

void XiaozhiClass::reboot() {
    Application::GetInstance().Reboot();
}

bool XiaozhiClass::isVoiceDetected() const {
    return Application::GetInstance().IsVoiceDetected();
}

Application& XiaozhiClass::getApplication() {
    return Application::GetInstance();
}

Board& XiaozhiClass::getBoard() {
    return Board::GetInstance();
}

McpServer& XiaozhiClass::getMcpServer() {
    return McpServer::GetInstance();
}
