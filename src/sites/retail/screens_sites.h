// sf3 - dialogue scenes, message boxes, shared UI pieces and the shared screens as native C++ in the
// retail build. Bodies are in src/hooks/sf3_screens.cpp, which includes this with its own
// definition of
//   SF3_SCREEN(name, symbol, address, result, watch)
//     result: what the function returns (Int in r3, Float in f1, or Void)
//     watch:  the memory the check compares (a function in sf3_screens.cpp)

// Dialogue boxes (820D4E10..)
SF3_SCREEN(DialogScenarioManager_UpdateActorAnims, sub_820D5130, 0x820D5130, Int, W_DialogBox)

// Message boxes
SF3_SCREEN(MsgBox_MoveSelection, sub_820D7698, 0x820D7698, Void, Self<0x500>)
SF3_SCREEN(MsgBox_Update, sub_820D7F20, 0x820D7F20, Void, Self<0x500>)
SF3_SCREEN(DialogScenarioManager_BindUI, sub_820D4F50, 0x820D4F50, Void, W_DialogBox)
SF3_SCREEN(DialogScenarioManager_ReleaseTextures, sub_820D54B8, 0x820D54B8, Void, W_DialogBox)
SF3_SCREEN(DialogScenarioManager_Finish, sub_820D5358, 0x820D5358, Void, Self<0x18>)

#include "screens_dialogue_sites.h"
#include "screens_sharedui_sites.h"
#include "screens_shared_sites.h"
#include "screens_chardetail_sites.h"
#include "screens_big_filelists_sites.h"
#include "screens_big_option_sites.h"
#include "screens_big_save_sites.h"
#include "screens_big_cdspec_sites.h"
#include "screens_big_cdinput_sites.h"
#include "screens_big_cdstatus_sites.h"
#include "screens_big_cdequip_sites.h"
