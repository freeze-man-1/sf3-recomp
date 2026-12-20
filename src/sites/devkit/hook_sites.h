// sf3 - Audio hook sites for the devkit build (default.xex 2008-04-08).
// Bodies are in src/hooks/sf3_hooks.cpp. Found with tools/portaddr.py and by disassembly; see NOTES.md.
#pragma once

// bl XAudioSubmitRenderDriverFrame
REX_MIDASM_AT(Sf3AudioProbe, 0x8235A680, before, r4);
// XAudio per-CPU byte barrier sub_82352CB8: store of the CPU's byte, the spin load, the clear.
REX_MIDASM_AT(Sf3BarrierEnter, 0x82352CC4, before, r4);
REX_MIDASM_AT(Sf3BarrierWait, 0x82352DA0, before, r4);
REX_MIDASM_AT(Sf3BarrierDone, 0x82352DB4, after, r4);
