// sf3 - the battle stage and the battle UI (820E0010..820F2F88) as native C++ in the retail build:
// the functions the leaf generator could not take (loops, longer functions). Included with a
// definition of
//   SF3_BATTLEUI(name, symbol, result)
//     result: what it returns, for the check: None, R3 (an int or a pointer), R3Byte (a bool or a
//     byte, whose upper bits the callers ignore) or F1 (a float)
// Every function is checked the same way (src/hooks/sf3_battleui_check.h). One list per source file:
#include "battleui_stage_sites.h"
#include "battleui_boards_sites.h"
#include "battleui_menus_sites.h"
#include "battleui_numbers_sites.h"
