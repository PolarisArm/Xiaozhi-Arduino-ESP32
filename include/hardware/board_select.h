#pragma once
// Picks the active board. The board is chosen by ONE flag in platformio.ini:
//     -DDESKBOT_BOARD_DESKBUDDY
// To add a board: see docs/ADDING_A_BOARD.md. Only the selected board's pins.h is ever compiled.
#if defined(DESKBOT_BOARD_DESKBUDDY)
  #include "hardware/deskbuddy/pins.h"
#else
  #error "No board selected: add -DDESKBOT_BOARD_<NAME> to build_flags in platformio.ini (see docs/ADDING_A_BOARD.md)"
#endif
