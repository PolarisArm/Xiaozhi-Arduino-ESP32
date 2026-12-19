#pragma once

#include "boards/board_ids.h"   // lib/xiaozhi-library/src/boards/board_ids.h

// Maps the project's board flag (platformio.ini: -DDESKBOT_BOARD_<NAME>) to Xiaozhi's board id.
#if defined(DESKBOT_BOARD_DESKBUDDY)
  #define XIAOZHI_BOARD_ID   BOARD_ID_DESKBUDDY
  #define XIAOZHI_BOARD_TYPE "bread-compact-wifi"
#endif
