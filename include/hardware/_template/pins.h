#pragma once
// ============================================================================
// TEMPLATE for a new board. Copy this folder to include/hardware/<yourboard>/ and fill in every line.
// This file is never compiled by itself; see docs/ADDING_A_BOARD.md.
// Delete a block only if the firmware part that uses it is also not used on your board.
// ============================================================================
#include <driver/gpio.h>

#define DESKBOT_BOARD_NAME "yourboard"

// ---- display (SSD1306 over I2C is what the sketch draws on; change the U8g2 constructor in main.cpp for other panels) ----
#define DISPLAY_WIDTH   128
#define DISPLAY_HEIGHT  64
#define SDA_PIN         -1       // I2C data
#define SCL_PIN         -1       // I2C clock

// ---- input ----
#define BUTTON_PIN      -1       // push button to GND (internal pull-up)

// ---- motion sensor (MPU6500 over I2C) ----
#define MPU_ADDR        0x68

// ---- audio ----
#define AUDIO_INPUT_SAMPLE_RATE   16000
#define AUDIO_OUTPUT_SAMPLE_RATE  24000
#define AUDIO_I2S_MIC_GPIO_WS     GPIO_NUM_NC
#define AUDIO_I2S_MIC_GPIO_SCK    GPIO_NUM_NC
#define AUDIO_I2S_MIC_GPIO_DIN    GPIO_NUM_NC
#define AUDIO_MIC_SHIFT           16
#define AUDIO_I2S_SPK_GPIO_DOUT   GPIO_NUM_NC
#define AUDIO_I2S_SPK_GPIO_BCLK   GPIO_NUM_NC
#define AUDIO_I2S_SPK_GPIO_LRCK   GPIO_NUM_NC

// ---- LEDs / other peripherals: this firmware has no LED driver. If your board has one, define its pin here
//      (e.g. #define STATUS_LED_PIN 48) and write the driver in your own code.
