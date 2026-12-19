#ifndef ASSETS_H
#define ASSETS_H

#include <string>
#include <functional>

// The original Xiaozhi "assets" partition held LVGL fonts, emoji pictures, wallpapers and
// wake-word models for color screens. This project draws everything with U8g2 and starts the
// chat with a push button, so there is nothing to download or mount.
// The class is kept (as an empty shell) because application.cc, mcp_server.cc and the wake-word
// code still ask it for assets. partition_valid() is always false, so none of that runs.
class Assets {
public:
    static Assets& GetInstance() {
        static Assets instance;
        return instance;
    }

    bool Download(std::string url, std::function<void(int progress, size_t speed)> progress_callback) { return false; }
    bool Apply() { return false; }
    bool GetAssetData(const std::string& name, void*& ptr, size_t& size) { return false; }

    inline bool partition_valid() const { return false; }
    inline std::string default_assets_url() const { return std::string(); }

private:
    Assets() = default;
    Assets(const Assets&) = delete;
    Assets& operator=(const Assets&) = delete;
};

#endif
