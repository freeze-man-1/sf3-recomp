// sf3 - C runtime functions that run as native C++ in the retail build.
// Bodies are in src/hooks/sf3_crt.cpp. Each line names the function and the recompiled symbol it
// replaces.
// No #pragma once: sf3_crt.cpp includes this with its own SF3_CRT definition.

SF3_CRT(memset, sub_82209D60)
SF3_CRT(memcpy, sub_8220A910)
SF3_CRT(memmove, sub_8220CD90)
SF3_CRT(wcscmp, sub_8220A690)
SF3_CRT(wcslen, sub_8220A840)
SF3_CRT(wcsncmp, sub_8220BAA0)
SF3_CRT(wcscpy, sub_8220B288)
SF3_CRT(wcscat, sub_8220B250)
SF3_CRT(wcsncpy, sub_8220A7E0)
SF3_CRT(wcschr, sub_8220B210)
SF3_CRT(wcsrchr, sub_8220F9E8)
SF3_CRT(strncmp, sub_8220CE50)
SF3_CRT(stricmp, sub_822110F0)
SF3_CRT(strncpy, sub_8220D5B8)
SF3_CRT(strchr, sub_8220A420)
SF3_CRT(strrchr, sub_8220F5C0)
SF3_CRT(strstr, sub_8220F968)
