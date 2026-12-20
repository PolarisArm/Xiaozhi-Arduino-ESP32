#pragma once
// ============================================================================
// Board: DESK BUDDY  (ESP32-S3 N16R8 + 0.96" SSD1306 I2C OLED + INMP441 mic + I2S amp + 1 button)
// This is the ONLY place that knows this board's pins. The sketch (Button.h, Mpu.h, main.cpp) and the
// Xiaozhi board class (lib/xiaozhi-library/src/boards/deskbuddy) both read it.
//
// GPIOs to avoid on an ESP32-S3 N16R8: 26-37 (flash + octal PSRAM), 19/20 (USB),
// 0, 3, 45, 46 (strapping pins). Every pin below must be used once only.
// ============================================================================
#include <driver/gpio.h>

#define DESKBOT_BOARD_NAME "deskbuddy"

// ---- display: SSD1306 128x64 over I2C (drawn by U8g2 in the sketch) ----
#define DISPLAY_WIDTH   128
#define DISPLAY_HEIGHT  64
#define SDA_PIN         8        // I2C data  (shared with the motion sensor)
#define SCL_PIN         9        // I2C clock (shared with the motion sensor)

// ---- input: one push button between this pin and GND (internal pull-up) ----
#define BUTTON_PIN      10

// ---- motion sensor MPU6500 on the same I2C bus ----
#define MPU_ADDR        0x68     // 0x69 if the AD0 pin is tied to 3V3

// ---- audio: plain ESP32-S3 I2S, no codec chip ----
// Microphone and speaker use two separate I2S ports ("simplex"), so each has its own clock pins.
#define AUDIO_INPUT_SAMPLE_RATE   16000
#define AUDIO_OUTPUT_SAMPLE_RATE  24000

// INMP441 microphone (I2S master, 32-bit slot, LEFT channel: tie its L/R pin to GND)
#define AUDIO_I2S_MIC_GPIO_WS     GPIO_NUM_40    // INMP441 WS
#define AUDIO_I2S_MIC_GPIO_SCK    GPIO_NUM_42    // INMP441 SCK
#define AUDIO_I2S_MIC_GPIO_DIN    GPIO_NUM_41    // INMP441 SD
#define AUDIO_MIC_SHIFT           16             // INMP441 sample >> this; 16 = unity gain, 14 = +12 dB

// I2S speaker amplifier (MAX98357A)
#define AUDIO_I2S_SPK_GPIO_DOUT   GPIO_NUM_7     // amp DIN
#define AUDIO_I2S_SPK_GPIO_BCLK   GPIO_NUM_5     // amp BCLK
#define AUDIO_I2S_SPK_GPIO_LRCK   GPIO_NUM_6     // amp LRC

// ---- not present on this board (kept here so the template stays complete) ----
// LEDs: none. Camera: none. Cellular modem: none.
