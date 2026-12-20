// sf3 - BGM hook sites for the retail build (default.xex 2008-06-22, XP007EN_XBOX.exe).
// Bodies are in src/hooks/sf3_bgm.cpp. Found with tools/portaddr.py and by disassembly; see NOTES.md.
#pragma once

// XDK XMP wrappers, matched to the devkit ones by the XMsg id each sends to the XMP app (0xFA).
// Most sites are the internal functions that take the client first (XMPInternal_* in
// labels/retail_labels.tsv), which the public API at 824F6420..824F6490 calls with client 2.
// In the retail build these functions run as native C++ (src/hooks/sf3_xmp.cpp), which calls the
// hook bodies itself; the sites here apply only with SF3_NATIVE_XMP=off.
// Pause is a stub that tail-calls the shared send helper 0x824F5CC0 with id 0x70005.
REX_MIDASM_AT(Sf3XmpCreate, 0x824F5E00, before, r4, r5, r8, r9);
// The retail XDK's XMPPlayTitlePlaylist has no client argument: (playlist r3, song r4,
// overlapped r5); the devkit one is (client r3, playlist r4, song r5).
REX_MIDASM_AT(Sf3XmpPlay, 0x824F5D40, before, r3, r4);
REX_MIDASM_AT(Sf3XmpDelete, 0x824F5FB0, before, r4);
REX_MIDASM_AT(Sf3XmpStop, 0x824F6338, before);
REX_MIDASM_AT(Sf3XmpPause, 0x824F5DE8, before);
REX_MIDASM_AT(Sf3XmpSetVolume, 0x824F61A0, before, f1);
// XMPSetPlaybackController (0x1A) keeps playback with the title; 0x08, 0x09, 0x1B are logged only.
REX_MIDASM_AT(Sf3XmpMsg08, 0x824F60A0, before);
REX_MIDASM_AT(Sf3XmpMsg09, 0x824F6138, before);
REX_MIDASM_AT(Sf3XmpSetController, 0x824F6228, before, r3, r4, r5);
REX_MIDASM_AT(Sf3XmpMsg1B, 0x824F62D0, before);
