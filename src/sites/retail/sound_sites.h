// sf3 - the engine's sound range (82206000..82209C00) as native C++ in the retail build.
// Bodies are in src/hooks/sf3_sound.cpp, which includes this with its own SF3_SOUND definition.
// Entries marked SF3_SOUND_ORIGINAL (vector growth, exception throwing and unwinding, CRT error
// reporting, a static initializer) stay recompiled: they only run on errors or once at start-up.
// Despite the name, the range starts with the animation key tracks loaded from XML, and ends with
// standard library helpers (vector<DWORD>, exceptions) that the sound code pulls in.

// Animation tracks and keys read from XML ("Position", "Quaternion", "File", "Transition", ...).
SF3_SOUND(AnimTrackSegments_Destructor, sub_82206088)
SF3_SOUND(AnimTrackSegments_Evaluate, sub_822060F0)
SF3_SOUND(AnimTrackSegments_Load, sub_82206208)
SF3_SOUND(AnimTrackEvent_Apply, sub_822062B8)
SF3_SOUND(AnimTrack_LoadEventKeys, sub_822062D8)
SF3_SOUND(AnimTrack_LoadTimeKeys, sub_82206358)
SF3_SOUND(AnimTrackEvent_DeletingDestructor, sub_822063D8)
SF3_SOUND(AnimTrackType4_DeletingDestructor, sub_82206430)
SF3_SOUND(AnimTrackType5_DeletingDestructor, sub_82206488)
SF3_SOUND(AnimTrack_DeletingDestructor, sub_822064E0)
SF3_SOUND(AnimTrackTransform_Constructor, sub_82206530)
SF3_SOUND(AnimTrackTransform_DeletingDestructor, sub_822065C0)
SF3_SOUND(AnimKey_DeletingDestructor, sub_82206610)
SF3_SOUND(AnimTrackSegments_DeletingDestructor, sub_82206658)
SF3_SOUND(AnimTrack_CreateFromXml, sub_822066A8)
SF3_SOUND(AnimTrackTransform_Interpolate, sub_82206810)
SF3_SOUND(AnimSegmentKey_CreateFromXml, sub_822068D8)
SF3_SOUND(AnimTransformKey_CreateFromXml, sub_82206A40)
SF3_SOUND(AnimEventKey_CreateFromXml, sub_82206B70)
SF3_SOUND(AnimTimeKey_CreateFromXml, sub_82206C08)

// Movie player (XMV) wrappers; the player object is at +0.
SF3_SOUND(Sf3Movie_StopPlayer, sub_82206C88)
SF3_SOUND(Sf3Movie_GetPositionMs, sub_82206CD0)
SF3_SOUND(Sf3Movie_SetVolume, sub_82206D70)
SF3_SOUND(Sf3Movie_IsOpen, sub_82206DC8)

// Audio start-up: XAudio and X3DAudio.
SF3_SOUND(Sf3Audio_Initialize, sub_82206DE0)

// Background music through the Xbox music player (XMP); the playlist handle is at +0.
SF3_SOUND(Sf3Bgm_Constructor, sub_82206E60)
SF3_SOUND(Sf3Bgm_CreatePlaylist, sub_82206E70)
SF3_SOUND(Sf3Bgm_SetPlaybackBehavior, sub_82206FA0)
SF3_SOUND(Sf3Bgm_SetVolume, sub_82207020)
SF3_SOUND(Sf3Bgm_GetStatus, sub_82207060)

// RIFF chunks and WAV sounds (vtable 8201C034).
SF3_SOUND(RiffChunk_Find, sub_822070D8)
SF3_SOUND(Sf3Wave_Read, sub_82207180)
SF3_SOUND(Sf3Wave_CreateVoice, sub_82207248)
SF3_SOUND(Sf3Wave_Reset, sub_82207370)
SF3_SOUND(Sf3Wave_ReadFormat, sub_822073C0)

// A sound voice: state at +0, name at +4, XAudio source voice at +0x104.
SF3_SOUND(Sf3Voice_Constructor, sub_822074C0)
SF3_SOUND(Sf3Voice_SetName, sub_822074E0)
SF3_SOUND(Sf3Voice_Release, sub_82207520)
SF3_SOUND(Sf3Voice_SetVolume, sub_82207580)
SF3_SOUND(Sf3Voice_Play, sub_822075C8)
SF3_SOUND(Sf3Voice_Stop, sub_82207638)
SF3_SOUND(Sf3Voice_Update, sub_822076A8)
SF3_SOUND(Sf3SourceVoice_Release, sub_82207718)
SF3_SOUND(Sf3SourceVoice_SetVolume, sub_82207758)

// Wave bank streaming: two voice slots fed from 0x2B800-byte ring buffers by a reader thread.
SF3_SOUND(Sf3WaveBankVoice_OnPacketDone, sub_822077A0)
SF3_SOUND(Sf3WaveBankVoice_OnNothing, sub_822077F0)
SF3_SOUND(Sf3WaveBankVoice_GetStatus, sub_822077F8)
SF3_SOUND(ReturnZero, sub_822078F0)
SF3_SOUND(Sf3WaveBank_Close, sub_822078F8)
SF3_SOUND(Sf3WaveBank_GetEntryCount, sub_82207A40)
SF3_SOUND(Sf3WaveBank_GetEntryFormat, sub_82207A58)
SF3_SOUND(Sf3WaveBank_GetEntryLength, sub_82207B48)
SF3_SOUND(Sf3WaveBank_GetEntryName, sub_82207BA0)
SF3_SOUND(Sf3WaveBank_GetDataOffset, sub_82207BE8)
SF3_SOUND(VectorDword_Allocate, sub_82207C60)

// More movie player and background music.
SF3_SOUND(Sf3Movie_Close, sub_82207CD8)
SF3_SOUND(Sf3Movie_CloseIfFinished, sub_82207D98)
SF3_SOUND(Sf3Movie_RenderFrame, sub_82207DC8)
SF3_SOUND(Sf3Bgm_Play, sub_82207E50)
SF3_SOUND(Sf3Bgm_Pause, sub_82207EC0)
SF3_SOUND(Sf3Bgm_Stop, sub_82207F20)
SF3_SOUND(Sf3Bgm_TakeOverAndPlay, sub_82207F98)
SF3_SOUND(Sf3Wave_Constructor, sub_82207FF8)
SF3_SOUND(Sf3Wave_Load, sub_822080E8)
SF3_SOUND(Sf3Voice_Destroy, sub_82208228)
SF3_SOUND(Sf3WaveBankVoice_Setup, sub_82208230)
SF3_SOUND(Sf3Movie_Destroy, sub_822082F0)
SF3_SOUND(Sf3Movie_OpenFile, sub_822082F8)
SF3_SOUND(Sf3Movie_OpenMemory, sub_82208360)
SF3_SOUND(VectorDword_Erase, sub_822083B8)
SF3_SOUND(Sf3WaveBank_Destructor, sub_82208418)
SF3_SOUND(Sf3WaveBank_StartSlot, sub_822084B8)
SF3_SOUND(Sf3WaveBank_ReaderThread, sub_82208680)
SF3_SOUND(Sf3WaveBankVoice_Finish, sub_82208938)
SF3_SOUND(Sf3WaveBank_Play, sub_822089D8)
SF3_SOUND(Sf3WaveBank_Restart, sub_82208AA8)
SF3_SOUND_ORIGINAL(VectorDword_ThrowTooLong, sub_82208B50)
SF3_SOUND_ORIGINAL(VectorDword_InsertN, sub_82208BB0)
SF3_SOUND_ORIGINAL(VectorDword_Insert, sub_82208E98)
SF3_SOUND(Sf3WaveBank_Constructor, sub_82208F78)
SF3_SOUND(VectorDword_PushBack, sub_82208FF0)
SF3_SOUND(Sf3WaveBank_NextPacket, sub_82209090)
SF3_SOUND(Sf3WaveBank_NextPacketOrSilence, sub_822091B8)
SF3_SOUND(Sf3WaveBank_PacketDone, sub_822092E0)
SF3_SOUND(Sf3WaveBank_VoiceThread, sub_82209450)
SF3_SOUND(Sf3WaveBankVoice_Start, sub_822095C8)
SF3_SOUND(Sf3WaveBank_Open, sub_822096B8)

// Standard library pieces.
SF3_SOUND_ORIGINAL(Crt_ReportAndAbort, sub_82209940)
SF3_SOUND_ORIGINAL(Crt_ReportException, sub_822099C8)
SF3_SOUND_ORIGINAL(String_ThrowTooLong, sub_82209A10)
SF3_SOUND_ORIGINAL(String_ThrowTooLong_Unwind, sub_82209A5C)
SF3_SOUND_ORIGINAL(LogicError_CopyConstructor, sub_82209A90)
SF3_SOUND_ORIGINAL(LogicError_CopyConstructor_Unwind, sub_82209AD4)
SF3_SOUND_ORIGINAL(LengthError_CopyConstructor, sub_82209B00)
SF3_SOUND_ORIGINAL(String_ThrowOutOfRange, sub_82209B48)
SF3_SOUND_ORIGINAL(String_ThrowOutOfRange_Unwind, sub_82209B94)
SF3_SOUND_ORIGINAL(StaticInit_FunctionTable825C9660, sub_82209BC0)
