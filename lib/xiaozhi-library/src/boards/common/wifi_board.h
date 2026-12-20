#ifndef WIFI_BOARD_H
#define WIFI_BOARD_H

#include "board.h"
#include <freertos/FreeRTOS.h>
#include <esp_timer.h>

// WiFi board on the standard Arduino WiFi class (WiFi.h). No esp-wifi-connect, no config hotspot:
//   * credentials come from Xiaozhi.setWifi(ssid, pass) when the sketch gives them,
//   * otherwise from the credentials Arduino WiFi already keeps in flash
//     (WiFi.persistent(true), saved by an earlier successful connection).
class WifiBoard : public Board {
protected:
    esp_timer_handle_t connect_timer_ = nullptr;
    NetworkEventCallback network_event_callback_ = nullptr;
    bool event_hook_installed_ = false;

    virtual std::string GetBoardJson() override;

    void OnNetworkEvent(NetworkEvent event, const std::string& data = "");
    void TryWifiConnect();
    static void OnWifiConnectTimeout(void* arg);

public:
    WifiBoard();
    virtual ~WifiBoard();

    // Call before Board::GetInstance() is created (Xiaozhi.setWifi does). Empty ssid = use saved credentials.
    static void SetCredentials(const char* ssid, const char* password);

    // true = the sketch's WifiManager owns the connection (credentials, retries, setup page). This board then
    // only reports Connected / Disconnected to Xiaozhi and never calls WiFi.begin() itself.
    static void SetExternalManager(bool on);

    virtual std::string GetBoardType() override;
    virtual void StartNetwork() override;                 // returns immediately; events arrive through the callback
    virtual XiaozhiNetworkInterface* GetNetwork() override;
    virtual void SetNetworkEventCallback(NetworkEventCallback callback) override;
    virtual const char* GetNetworkStateIcon() override;
    virtual void SetPowerSaveLevel(PowerSaveLevel level) override;
    virtual AudioCodec* GetAudioCodec() override { return nullptr; }
    virtual std::string GetDeviceStatusJson() override;

    // Drop the current connection and connect again (what a "triple click" does now).
    void Reconnect();
    bool IsConnected() const;
};

#endif // WIFI_BOARD_H
