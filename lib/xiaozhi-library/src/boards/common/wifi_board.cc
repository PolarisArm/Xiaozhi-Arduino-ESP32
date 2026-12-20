#include "wifi_board.h"

#include "../../display/display.h"
#include "../../system_info.h"
#include "../../audio/audio_codec.h"
#include "../../assets/lang_config.h"

#include <Arduino.h>
#include <WiFi.h>
#include <esp_network.h>
#include <esp_log.h>
#include <cJSON.h>
#include <string.h>
#include <utility>

#include <font_awesome.h>

static const char *TAG = "WifiBoard";

static constexpr int CONNECT_TIMEOUT_SEC = 60;

static bool s_external = false;
static char s_ssid[33] = {0};
static char s_pass[65] = {0};

void WifiBoard::SetExternalManager(bool on) {
    s_external = on;
}

void WifiBoard::SetCredentials(const char* ssid, const char* password) {
    s_ssid[0] = 0;
    s_pass[0] = 0;
    if (ssid) strlcpy(s_ssid, ssid, sizeof(s_ssid));
    if (password) strlcpy(s_pass, password, sizeof(s_pass));
}

WifiBoard::WifiBoard() {
    esp_timer_create_args_t timer_args = {};
    timer_args.callback = OnWifiConnectTimeout;
    timer_args.arg = this;
    timer_args.dispatch_method = ESP_TIMER_TASK;
    timer_args.name = "wifi_connect_timer";
    timer_args.skip_unhandled_events = true;
    esp_timer_create(&timer_args, &connect_timer_);
}

WifiBoard::~WifiBoard() {
    if (connect_timer_) {
        esp_timer_stop(connect_timer_);
        esp_timer_delete(connect_timer_);
    }
}

std::string WifiBoard::GetBoardType() {
    return "wifi";
}

void WifiBoard::StartNetwork() {
    if (!event_hook_installed_) {
        event_hook_installed_ = true;
        // Arduino WiFi events arrive on the system event task: only forward them, never block here.
        WiFi.onEvent([this](arduino_event_id_t event, arduino_event_info_t info) {
            switch (event) {
                case ARDUINO_EVENT_WIFI_STA_START:
                    if (!s_external) OnNetworkEvent(NetworkEvent::Scanning);
                    break;
                case ARDUINO_EVENT_WIFI_STA_GOT_IP:
                    OnNetworkEvent(NetworkEvent::Connected, std::string(WiFi.SSID().c_str()));
                    break;
                case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
                    OnNetworkEvent(NetworkEvent::Disconnected);
                    break;
                default:
                    break;
            }
        });
    }
    if (s_external) {               // the WifiManager connects; just report what already happened
        if (WiFi.status() == WL_CONNECTED) OnNetworkEvent(NetworkEvent::Connected, std::string(WiFi.SSID().c_str()));
        return;
    }
    WiFi.persistent(true);          // Arduino keeps the last good credentials in flash
    WiFi.setAutoReconnect(true);    // and reconnects by itself after a drop
    WiFi.mode(WIFI_STA);
    TryWifiConnect();
}

void WifiBoard::TryWifiConnect() {
    esp_timer_stop(connect_timer_);
    esp_timer_start_once(connect_timer_, CONNECT_TIMEOUT_SEC * 1000000ULL);
    if (s_ssid[0] != 0) {
        ESP_LOGI(TAG, "Connecting to \"%s\"", s_ssid);
        OnNetworkEvent(NetworkEvent::Connecting, s_ssid);
        WiFi.begin(s_ssid, s_pass);
    } else {
        ESP_LOGI(TAG, "Connecting with the credentials saved in flash");
        OnNetworkEvent(NetworkEvent::Connecting, "saved Wi-Fi");
        WiFi.begin();
    }
}

void WifiBoard::Reconnect() {
    if (s_external) return;         // the WifiManager reconnects
    ESP_LOGI(TAG, "Reconnect requested");
    GetDisplay()->ShowNotification("Reconnecting Wi-Fi...");
    WiFi.disconnect(false, false);
    TryWifiConnect();
}

void WifiBoard::OnNetworkEvent(NetworkEvent event, const std::string& data) {
    switch (event) {
        case NetworkEvent::Connected:
            esp_timer_stop(connect_timer_);
            ESP_LOGI(TAG, "Connected to WiFi: %s", data.c_str());
            break;
        case NetworkEvent::Disconnected:
            ESP_LOGW(TAG, "WiFi disconnected");
            break;
        default:
            break;
    }
    if (network_event_callback_) {
        network_event_callback_(event, data);
    }
}

void WifiBoard::SetNetworkEventCallback(NetworkEventCallback callback) {
    network_event_callback_ = std::move(callback);
}

void WifiBoard::OnWifiConnectTimeout(void* arg) {
    auto* board = static_cast<WifiBoard*>(arg);
    if (WiFi.status() == WL_CONNECTED) return;
    ESP_LOGW(TAG, "WiFi connection timeout (no valid saved Wi-Fi credentials?)");
    board->GetDisplay()->ShowNotification("Wi-Fi not connected", 8000);
    // Arduino auto-reconnect keeps trying; try again with a fresh timeout
    board->TryWifiConnect();
}

bool WifiBoard::IsConnected() const {
    return WiFi.status() == WL_CONNECTED;
}

XiaozhiNetworkInterface* WifiBoard::GetNetwork() {
    static EspNetwork network;
    return &network;
}

const char* WifiBoard::GetNetworkStateIcon() {
    if (WiFi.status() != WL_CONNECTED) {
        return FONT_AWESOME_WIFI_SLASH;
    }
    int rssi = WiFi.RSSI();
    if (rssi >= -65) return FONT_AWESOME_WIFI;
    if (rssi >= -75) return FONT_AWESOME_WIFI_FAIR;
    return FONT_AWESOME_WIFI_WEAK;
}

std::string WifiBoard::GetBoardJson() {
    std::string json = R"({"type":")" + std::string(BOARD_TYPE) + R"(",)";
    json += R"("name":")" + std::string(BOARD_NAME) + R"(",)";
    if (WiFi.status() == WL_CONNECTED) {
        json += R"("ssid":")" + std::string(WiFi.SSID().c_str()) + R"(",)";
        json += R"("rssi":)" + std::to_string(WiFi.RSSI()) + R"(,)";
        json += R"("channel":)" + std::to_string(WiFi.channel()) + R"(,)";
        json += R"("ip":")" + std::string(WiFi.localIP().toString().c_str()) + R"(",)";
    }
    json += R"("mac":")" + SystemInfo::GetMacAddress() + R"("})";
    return json;
}

void WifiBoard::SetPowerSaveLevel(PowerSaveLevel level) {
    switch (level) {
        case PowerSaveLevel::LOW_POWER:   WiFi.setSleep(WIFI_PS_MAX_MODEM);  break;
        case PowerSaveLevel::BALANCED:    WiFi.setSleep(WIFI_PS_MIN_MODEM);  break;
        case PowerSaveLevel::PERFORMANCE:
        default:                          WiFi.setSleep(WIFI_PS_NONE);       break;
    }
}

std::string WifiBoard::GetDeviceStatusJson() {
    auto& board = Board::GetInstance();
    auto root = cJSON_CreateObject();

    auto audio_speaker = cJSON_CreateObject();
    if (auto codec = board.GetAudioCodec()) {
        cJSON_AddNumberToObject(audio_speaker, "volume", codec->output_volume());
    }
    cJSON_AddItemToObject(root, "audio_speaker", audio_speaker);

    auto screen = cJSON_CreateObject();
    cJSON_AddItemToObject(root, "screen", screen);

    int level = 0;
    bool charging = false, discharging = false;
    if (board.GetBatteryLevel(level, charging, discharging)) {
        auto battery = cJSON_CreateObject();
        cJSON_AddNumberToObject(battery, "level", level);
        cJSON_AddBoolToObject(battery, "charging", charging);
        cJSON_AddItemToObject(root, "battery", battery);
    }

    auto network = cJSON_CreateObject();
    cJSON_AddStringToObject(network, "type", "wifi");
    cJSON_AddStringToObject(network, "ssid", WiFi.SSID().c_str());
    int rssi = WiFi.RSSI();
    const char* signal = rssi >= -60 ? "strong" : (rssi >= -70 ? "medium" : "weak");
    cJSON_AddStringToObject(network, "signal", signal);
    cJSON_AddItemToObject(root, "network", network);

    float temp = 0.0f;
    if (board.GetTemperature(temp)) {
        auto chip = cJSON_CreateObject();
        cJSON_AddNumberToObject(chip, "temperature", temp);
        cJSON_AddItemToObject(root, "chip", chip);
    }

    auto str = cJSON_PrintUnformatted(root);
    std::string result(str);
    cJSON_free(str);
    cJSON_Delete(root);
    return result;
}
