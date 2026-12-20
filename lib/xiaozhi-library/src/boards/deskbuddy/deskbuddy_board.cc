#include "../../xiaozhi_config.h"

// Compiled only when this board is selected (-DDESKBOT_BOARD_DESKBUDDY in platformio.ini)
#if defined(DESKBOT_BOARD_DESKBUDDY)

#include "../common/wifi_board.h"
#include "../../audio/codecs/no_audio_codec.h"
#include "../../display/desk_display.h"
#include "config.h"

#include <esp_log.h>

#define TAG "DeskBuddyBoard"

// Board for the Desk buddy:
//   * WiFi on the Arduino WiFi class, no cellular modem
//   * audio straight from the ESP32-S3 I2S pins (INMP441 mic + I2S speaker amp)
//   * screen = DeskDisplay, which only stores state; the sketch draws it with U8g2
//   * NO button handling here: the sketch owns the push button (src/Button.h) and calls
//     Xiaozhi.toggleChat() / Xiaozhi.enterWifiConfig() (= reconnect)
class DeskBuddyBoard : public WifiBoard {
private:
    DeskDisplay* display_ = nullptr;

public:
    DeskBuddyBoard() {
        display_ = new DeskDisplay(DISPLAY_WIDTH, DISPLAY_HEIGHT);
        ESP_LOGI(TAG, "Desk buddy board created");
    }

    virtual AudioCodec* GetAudioCodec() override {
        static NoAudioCodecSimplex audio_codec(AUDIO_INPUT_SAMPLE_RATE, AUDIO_OUTPUT_SAMPLE_RATE,
            AUDIO_I2S_SPK_GPIO_BCLK, AUDIO_I2S_SPK_GPIO_LRCK, AUDIO_I2S_SPK_GPIO_DOUT,
            AUDIO_I2S_MIC_GPIO_SCK, AUDIO_I2S_MIC_GPIO_WS, AUDIO_I2S_MIC_GPIO_DIN);
        return &audio_codec;
    }

    virtual Display* GetDisplay() override {
        return display_;
    }
};

DECLARE_BOARD(DeskBuddyBoard);

#endif // DESKBOT_BOARD_DESKBUDDY
