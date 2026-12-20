// sf3 - BGM hook sites for the devkit build (default.xex 2008-04-08).
// Bodies are in src/hooks/sf3_bgm.cpp. Found with tools/portaddr.py and by disassembly; see NOTES.md.
#pragma once

// XDK XMP wrappers; each sends one XMsg to the XMP app (0xFA): create 0x7000D, delete 0x70013,
// play 0x70002, stop 0x70004, pause 0x70005, set volume 0x7000C.
REX_MIDASM_AT(Sf3XmpCreate, 0x82467A50, before, r4, r5, r8, r9);
REX_MIDASM_AT(Sf3XmpPlay, 0x82467CA8, before, r4, r5);
REX_MIDASM_AT(Sf3XmpDelete, 0x82467BB8, before, r4);
REX_MIDASM_AT(Sf3XmpStop, 0x82467D08, before);
REX_MIDASM_AT(Sf3XmpPause, 0x82468068, before);
REX_MIDASM_AT(Sf3XmpSetVolume, 0x82467E68, before, f1);
// XMPSetPlaybackController (0x1A) keeps playback with the title; 0x08, 0x09, 0x1B are logged only.
REX_MIDASM_AT(Sf3XmpMsg08, 0x82467D58, before);
REX_MIDASM_AT(Sf3XmpMsg09, 0x82467DE8, before);
REX_MIDASM_AT(Sf3XmpSetController, 0x82467EE8, before, r3, r4, r5);
REX_MIDASM_AT(Sf3XmpMsg1B, 0x82467F90, before);
