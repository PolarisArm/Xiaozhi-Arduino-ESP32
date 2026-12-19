#pragma once
// One include for every setting of the project. The settings live in:
//   boards/<board>/pins.h   hardware of the selected board (pins, display size, audio rates)   <- per board
//   config/features.h       feature switches
//   config/tuning.h         timing and feel (button, motion, tilt, menu, frame rate)
//   config/app_config.h     time zone / NTP (Wi-Fi credentials are NOT here, they are saved on the device)
#include "boards/board_select.h"
#include "config/features.h"
#include "config/tuning.h"
#include "config/app_config.h"
