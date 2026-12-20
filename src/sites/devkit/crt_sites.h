// sf3 - C runtime functions that run as native C++ in the devkit build.
// Bodies are in src/hooks/sf3_crt.cpp. Each line names the function and the recompiled symbol it
// replaces (retail address in the comment; matched by tools/funclist.py. The code is identical to
// retail except memcpy and memmove, which are differently scheduled versions of the same routine).
// No #pragma once: sf3_crt.cpp includes this with its own SF3_CRT definition.

SF3_CRT(memset, sub_824A9E90)  // retail 82209D60
SF3_CRT(memcpy, sub_824AAA50)  // retail 8220A910
SF3_CRT(memmove, sub_824AD100)  // retail 8220CD90
SF3_CRT(wcscmp, sub_824AA868)  // retail 8220A690
SF3_CRT(wcslen, sub_824AAA20)  // retail 8220A840
SF3_CRT(wcsncmp, sub_824ABE90)  // retail 8220BAA0
SF3_CRT(wcscpy, sub_824AB3D8)  // retail 8220B288
SF3_CRT(wcscat, sub_824AB3A0)  // retail 8220B250
SF3_CRT(wcsncpy, sub_824AA9C0)  // retail 8220A7E0
SF3_CRT(wcschr, sub_824AB360)  // retail 8220B210
SF3_CRT(wcsrchr, sub_824AFB80)  // retail 8220F9E8
SF3_CRT(strncmp, sub_824B0230)  // retail 8220CE50
SF3_CRT(stricmp, sub_824B0280)  // retail 822110F0
SF3_CRT(strncpy, sub_824ADD18)  // retail 8220D5B8
SF3_CRT(strchr, sub_824AA560)  // retail 8220A420
SF3_CRT(strrchr, sub_824AF760)  // retail 8220F5C0
SF3_CRT(strstr, sub_824AFB00)  // retail 8220F968
