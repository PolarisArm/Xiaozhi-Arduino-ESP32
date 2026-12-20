#pragma once
// Board type string this board reports to the Xiaozhi server (shown in its console and in the user agent).
// One line per board, picked by the same flag as the pins (-DDESKBOT_BOARD_<NAME> in platformio.ini).
#if defined(DESKBOT_BOARD_DESKBUDDY)
  #define XIAOZHI_BOARD_TYPE "bread-compact-wifi"
#endif
