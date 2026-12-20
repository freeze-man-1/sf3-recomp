// sf3 - Audio hook sites for the retail build (default.xex 2008-06-22, XP007EN_XBOX.exe).
// Bodies are in src/hooks/sf3_hooks.cpp. Found with tools/portaddr.py and by disassembly; see NOTES.md.
#pragma once

// bl XAudioSubmitRenderDriverFrame
REX_MIDASM_AT(Sf3AudioProbe, 0x823F91D0, before, r4);
// XAudio per-CPU byte barrier sub_823F1560 (same code as devkit sub_82352CB8, r11 for r5 in the clear).
REX_MIDASM_AT(Sf3BarrierEnter, 0x823F156C, before, r4);
REX_MIDASM_AT(Sf3BarrierWait, 0x823F1648, before, r4);
REX_MIDASM_AT(Sf3BarrierDone, 0x823F165C, after, r4);
