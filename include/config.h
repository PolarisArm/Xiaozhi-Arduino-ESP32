#pragma once
// THE configuration file of the project. Everything is in two folders:
//
//   include/hardware/   what the BOARD is:  <board>/pins.h (pins, display size, audio rates), board_select.h,
//                       xiaozhi_board.h (board id for Xiaozhi), _template/ for a new board
//   include/app/        what the FIRMWARE does on any board: app_config.h (features, timing, time zone, Wi-Fi setup)
//
// Code includes only this file: #include "config.h"
#include "hardware/board_select.h"
#include "app/app_config.h"
