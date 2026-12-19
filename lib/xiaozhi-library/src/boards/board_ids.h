#ifndef BOARD_IDS_H
#define BOARD_IDS_H

/**
 * Board IDs. This trimmed copy only has the one board this project uses:
 * the Desk buddy (ESP32-S3 N16R8, SSD1306 OLED drawn by the sketch with U8g2,
 * INMP441 I2S microphone, I2S speaker amplifier, one push button on the sketch side).
 */
#define BOARD_ID_DESKBUDDY 1  // "deskbuddy"

#ifndef XIAOZHI_BOARD_ID
#define XIAOZHI_BOARD_ID BOARD_ID_DESKBUDDY
#endif

#endif // BOARD_IDS_H
