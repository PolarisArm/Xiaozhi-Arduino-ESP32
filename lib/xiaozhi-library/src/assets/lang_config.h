// Auto-generated language config for Arduino Xiaozhi Library
// Language: en-US with en-US fallback
#pragma once

#include <string_view>
#include "sound_data.h"

#ifndef en_us
    #define en_us  // default language
#endif

namespace Lang {
    // Language metadata
    constexpr const char* CODE = "en-US";

    // String resources (en-US as fallback for missing keys)
    namespace Strings {
        constexpr const char* ACCESS_VIA_BROWSER = " Config URL: ";
        constexpr const char* ACTIVATION = "Activation";
        constexpr const char* BATTERY_CHARGING = "Charging";
        constexpr const char* BATTERY_FULL = "Battery full";
        constexpr const char* BATTERY_LOW = "Low battery";
        constexpr const char* BATTERY_NEED_CHARGE = "Low battery, please charge";
        constexpr const char* CHECKING_NEW_VERSION = "Checking for new version...";
        constexpr const char* CHECK_NEW_VERSION_FAILED = "Check for new version failed, will retry in %d seconds: %s";
        constexpr const char* CONNECTED_TO = "Connected to ";
        constexpr const char* CONNECTING = "Connecting...";
        constexpr const char* CONNECTION_SUCCESSFUL = "Connection Successful";
        constexpr const char* CONNECT_TO = "Connect to ";
        constexpr const char* CONNECT_TO_HOTSPOT = "Hotspot: ";
        constexpr const char* DETECTING_MODULE = "Detecting module...";
        constexpr const char* DOWNLOAD_ASSETS_FAILED = "Failed to download assets";
        constexpr const char* ENTERING_WIFI_CONFIG_MODE = "Entering Wi-Fi configuration mode...";
        constexpr const char* ERROR = "Error";
        constexpr const char* FLIGHT_MODE_OFF = "Flight mode is off";
        constexpr const char* FLIGHT_MODE_ON = "Flight mode is on";
        constexpr const char* FOUND_NEW_ASSETS = "Found new assets: %s";
        constexpr const char* HELLO_MY_FRIEND = "Hello, my friend!";
        constexpr const char* INFO = "Information";
        constexpr const char* INITIALIZING = "Initializing...";
        constexpr const char* LISTENING = "Listening...";
        constexpr const char* LOADING_ASSETS = "Loading assets...";
        constexpr const char* LOADING_PROTOCOL = "Logging in...";
        constexpr const char* MAX_VOLUME = "Max volume";
        constexpr const char* MODEM_INIT_ERROR = "Modem initialization failed";
        constexpr const char* MUTED = "Muted";
        constexpr const char* NEW_VERSION = "New version ";
        constexpr const char* OTA_UPGRADE = "OTA Upgrade";
        constexpr const char* PIN_ERROR = "Please insert SIM card";
        constexpr const char* PLEASE_WAIT = "Please wait...";
        constexpr const char* REGISTERING_NETWORK = "Waiting for network...";
        constexpr const char* REG_ERROR = "Unable to access network, please check SIM card status";
        constexpr const char* RTC_MODE_OFF = "AEC Off";
        constexpr const char* RTC_MODE_ON = "AEC On";
        constexpr const char* SCANNING_WIFI = "Scanning Wi-Fi...";
        constexpr const char* SERVER_ERROR = "Sending failed, please check the network";
        constexpr const char* SERVER_NOT_CONNECTED = "Unable to connect to service, please try again later";
        constexpr const char* SERVER_NOT_FOUND = "Looking for available service";
        constexpr const char* SERVER_TIMEOUT = "Waiting for response timeout";
        constexpr const char* SPEAKING = "Speaking...";
        constexpr const char* STANDBY = "Standby";
        constexpr const char* SWITCH_TO_4G_NETWORK = "Switching to 4G...";
        constexpr const char* SWITCH_TO_WIFI_NETWORK = "Switching to Wi-Fi...";
        constexpr const char* UPGRADE_FAILED = "Upgrade failed";
        constexpr const char* UPGRADING = "System is upgrading...";
        constexpr const char* VERSION = "Ver ";
        constexpr const char* VOLUME = "Volume ";
        constexpr const char* WARNING = "Warning";
        constexpr const char* WIFI_CONFIG_MODE = "Wi-Fi Configuration Mode";
    }

    // Sound resources (PROGMEM arrays from sound_data.h)
    namespace Sounds {
        static const auto& OGG_0 = SoundData::OGG_0;
        static const auto& OGG_1 = SoundData::OGG_1;
        static const auto& OGG_2 = SoundData::OGG_2;
        static const auto& OGG_3 = SoundData::OGG_3;
        static const auto& OGG_4 = SoundData::OGG_4;
        static const auto& OGG_5 = SoundData::OGG_5;
        static const auto& OGG_6 = SoundData::OGG_6;
        static const auto& OGG_7 = SoundData::OGG_7;
        static const auto& OGG_8 = SoundData::OGG_8;
        static const auto& OGG_9 = SoundData::OGG_9;
        static const auto& OGG_ACTIVATION = SoundData::OGG_ACTIVATION;
        static const auto& OGG_ERR_PIN = SoundData::OGG_ERR_PIN;
        static const auto& OGG_ERR_REG = SoundData::OGG_ERR_REG;
        static const auto& OGG_EXCLAMATION = SoundData::OGG_EXCLAMATION;
        static const auto& OGG_LOW_BATTERY = SoundData::OGG_LOW_BATTERY;
        static const auto& OGG_POPUP = SoundData::OGG_POPUP;
        static const auto& OGG_SUCCESS = SoundData::OGG_SUCCESS;
        static const auto& OGG_UPGRADE = SoundData::OGG_UPGRADE;
        static const auto& OGG_VIBRATION = SoundData::OGG_VIBRATION;
        static const auto& OGG_WELCOME = SoundData::OGG_WELCOME;
        static const auto& OGG_WIFICONFIG = SoundData::OGG_WIFICONFIG;
    }
}
