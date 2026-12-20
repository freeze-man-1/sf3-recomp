// sf3 - XMP (music player) functions that run as native C++ in the retail build.
// Bodies are in src/hooks/sf3_xmp.cpp, which includes this with its own SF3_XMP and SF3_XMP_CALLS
// definitions. The devkit build has an older XMP library (February 2006 XDK) and stays recompiled.

// Internal XMP functions, 824F5CC0..824F63D4: they take the XMP client as their first argument.
SF3_XMP(Internal_SendSimpleCommand, sub_824F5CC0)
SF3_XMP(PlayTitlePlaylist, sub_824F5D40)
SF3_XMP(Pause, sub_824F5DE8)
SF3_XMP(Internal_CreateTitlePlaylist, sub_824F5E00)
SF3_XMP(Internal_DeleteTitlePlaylist, sub_824F5FB0)
SF3_XMP(Internal_SetPlaybackBehavior, sub_824F60A0)
SF3_XMP(Internal_GetStatus, sub_824F6138)
SF3_XMP(Internal_SetVolume, sub_824F61A0)
SF3_XMP(Internal_SetPlaybackController, sub_824F6228)
SF3_XMP(Internal_GetPlaybackController, sub_824F62D0)
SF3_XMP(Internal_Stop, sub_824F6338)

// The rest of the XMP object, 824F5CB0..824F6688: the public XMP API (wrappers passing client 2),
// taking over the music, and small helpers.
SF3_XMP(StoreOne, sub_824F5CB0)
SF3_XMP(Internal_LockObject_Destructor, sub_824F63D8)
SF3_XMP(CreateTitlePlaylist, sub_824F6420)
SF3_XMP(DeleteTitlePlaylist, sub_824F6440)
SF3_XMP(Stop, sub_824F6450)
SF3_XMP(SetPlaybackBehavior, sub_824F6460)
SF3_XMP(GetStatus, sub_824F6478)
SF3_XMP(SetVolume, sub_824F6488)
SF3_XMP(OverrideBackgroundMusic, sub_824F6498)
SF3_XMP(RestoreBackgroundMusic, sub_824F6570)
SF3_XMP(XuiInternal_FreeNodeList, sub_824F6620)
SF3_XMP(XuiInternal_UnusedForward, sub_824F6678)

// Guest functions they call.
SF3_XMP_CALLS(XGetOverlappedExtendedError, sub_82182390)
SF3_XMP_CALLS(XMemAlloc, sub_822233C8)
SF3_XMP_CALLS(XMemFree, sub_82223460)
SF3_XMP_CALLS(operator_delete, sub_821E88B8)
SF3_XMP_CALLS(XuiFree, sub_82506EF0)
SF3_XMP_CALLS(Forward_target, sub_82507FC0)
