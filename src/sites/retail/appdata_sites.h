// sf3 - functions of the game's application, resource, sound call, save and settings code as
// native C++ in the retail build (areas 820C0000..820C7C50, 820C7C50..820CB220 and
// 82173858..82181000 of labels/retail_systems.tsv). Bodies are in src/hooks/sf3_appdata.cpp, which
// includes this with its own definition of
//   SF3_APPDATA(name, symbol, result, check)
//     result: what the function returns (Int in r3, Float in f1, or Void)
//     check:  Compare - SF3_NATIVE_APPDATA=check runs the native version and the original on the
//                       same memory for every call and compares the result and what they wrote
//                       (the ranges are Out_<name> in sf3_appdata.cpp);
//             Journal - for effects that must not happen twice: the original runs once with its
//                       calls recorded, and the native version is replayed against the record
//                       (src/hooks/sf3_journal.h; Out_<name> is the memory watched);
//             Forward - a wrapper whose only effect is the call it passes on (an allocation, a
//                       free): check mode runs the original alone, as running both would make
//                       the call twice.
//   SF3_APPDATA_INNER(name, symbol, result, check)
//     the same for a function another file hooks (sf3_battleqol.cpp): that hook calls
//     sf3_appdata_<name> where it would call the original.
// The functions left recompiled, and why, are in NOTES.md ("Application, resources and saves").

#ifndef SF3_APPDATA_INNER
#define SF3_APPDATA_INNER SF3_APPDATA
#endif

// --- Application and main loop (82173858..82178B10) ---------------------------------------------

// Random numbers: the game's own generator (825E2360: 55 words, +DC and +E0 the two indexes) and
// the C runtime's rand.
SF3_APPDATA(Random_FloatBetween, sub_82173948, Float, Compare)
SF3_APPDATA(Weights_PickRandom, sub_82174778, Int, Compare)
SF3_APPDATA(Random_Below, sub_82176170, Int, Compare)

// Small math and arrays.
SF3_APPDATA(Float_ClampUnit, sub_82173D50, Float, Compare)
SF3_APPDATA(Vec2_DistanceSquared, sub_82174600, Float, Compare)
SF3_APPDATA(Weights_Normalize, sub_82174808, Void, Compare)
SF3_APPDATA(Array_AddUnique, sub_82174870, Int, Compare)
SF3_APPDATA(Object_SetName, sub_82174C10, Int, Compare)
SF3_APPDATA(Color_ToArgb, sub_82174DE0, Int, Compare)
SF3_APPDATA(BytePairs_Contains, sub_82175028, Int, Compare)
SF3_APPDATA(BytePairs_Find, sub_82175108, Int, Compare)
SF3_APPDATA(Float_LerpClamped, sub_821754C8, Float, Compare)

// Scene files (SCENE\\%05d\\%07d%s): the SceneData, ScenePostProcess and World elements.
SF3_APPDATA(SceneData_ReadElement, sub_821739F8, Void, Journal)

// Heap wrappers.
SF3_APPDATA(App_Malloc, sub_82175448, Int, Forward)
SF3_APPDATA(App_AllocZeroed, sub_82175450, Int, Forward)
SF3_APPDATA(App_Free, sub_82175498, Int, Forward)

// 2D widgets (vtable 8200679C) and widget groups (vtable 820067C8, children in an AGList at +38).
SF3_APPDATA(Widget_ComputeAnchoredPos, sub_82175510, Void, Compare)
SF3_APPDATA(WidgetGroup_DetachAll, sub_82175C00, Void, Compare)
SF3_APPDATA(WidgetGroup_UpdatePosition, sub_82175CB8, Int, Compare)
SF3_APPDATA(WidgetGroup_UpdateColor, sub_82175D20, Int, Compare)
SF3_APPDATA(WidgetGroup_RemoveInactive, sub_82175FA0, Void, Compare)

// AGList (Utility\AGSTL.h): a list of 12-byte nodes {next, prev, value} taken from a fixed pool.
SF3_APPDATA(AGList_InsertBefore, sub_82175A80, Void, Compare)
SF3_APPDATA(AGList_Erase, sub_82175B00, Int, Compare)
SF3_APPDATA(AGList_RemoveValue, sub_82175D88, Int, Compare)

// Random numbers: seeding the game's generator.
SF3_APPDATA(RandomState_Seed, sub_821760C8, Void, Compare)

// The battle map's grid mesh.
SF3_APPDATA(GridMesh_BuildCells, sub_82177EE8, Void, Compare)

// --- Drawing and resource files (82178B10..8217C9B8) ---

// Draw2D's texture node pool (an AGSTL pool list of 0x18-byte nodes).
SF3_APPDATA(Draw2D_ResetTextureNodes, sub_82178C20, Void, Compare)
// Model tint: remembers a model's material colours through the model/mesh visitors.
SF3_APPDATA(ModelTint_Capture, sub_8217A430, Void, Compare)
// Screen effect settings ([825E27D8]): the bloom/saturate colour fade and the haze phase.
SF3_APPDATA(PostEffect_UpdateFade, sub_8217B5E0, Void, Compare)
// The battle's tile highlight (battle+20): layers of tile quads.
SF3_APPDATA(TileHighlight_Compact, sub_8217C250, Void, Compare)
SF3_APPDATA(TileHighlight_Remove, sub_8217C2E8, Int, Compare)
SF3_APPDATA_INNER(TileHighlight_Update, sub_8217C350, Void, Compare)

// --- Movies and sound calls (8217C9B8..8217E720) ---

// The sound manager's 100 wave slots: registering sound effect names.
SF3_APPDATA(Sf3Audio_AddSfx, sub_8217CF60, Int, Compare)
SF3_APPDATA(Sf3Audio_AddTempSfx, sub_8217D898, Int, Compare)
// A model's first opaque material colour (material visitor).
SF3_APPDATA(ModelColor_GetMaterialCallback, sub_8217DD08, Int, Compare)
// The platform object (sign-in, storage, profile, achievements) at [825E2838].
SF3_APPDATA(Platform_Get, sub_8217E160, Int, Compare)

// --- Save data and profile (8217E720..82181000) ---

SF3_APPDATA(Storage_FindDlc, sub_8217F3D0, Int, Compare)
SF3_APPDATA(Platform_IsAchievementNew, sub_8217F828, Int, Compare)
// Rich presence: thin wrappers around XUserSetContext.
SF3_APPDATA(XUserSetContext_Callback, sub_8217FDB8, Int, Forward)
SF3_APPDATA(XUserSetContext_8001, sub_8217FDC8, Int, Forward)
// The profile settings copies (+310, 26 of 0x28 bytes) as text.
SF3_APPDATA(Platform_GetProfileSettingText, sub_821802B0, Int, Compare)

// --- Global data and resources (820C0000..820C7C50) ---------------------------------------------

// Table records: the 32-bit id accessor shared by many tables' id objects.
SF3_APPDATA(RecordId32_Get, sub_820C38A8, Int, Compare)

// AppResMgr (the instance pointer is at 825E89E0, vtable 82000D58): path strings.
SF3_APPDATA(AppResMgr_SetRootPath, sub_820C5F68, Int, Compare)
SF3_APPDATA(AppResMgr_AddDefaultExtension, sub_820C6000, Int, Compare)
SF3_APPDATA(AppResMgr_MakePath, sub_820C60D0, Int, Compare)
SF3_APPDATA(AppResMgr_TextureDirOf, sub_820C6178, Int, Compare)
SF3_APPDATA(AppResMgr_SetDefaultExtension, sub_820C62D8, Void, Compare)
SF3_APPDATA(Global_EmptyFunction, sub_820C631C, Void, Compare)

// Small math and the ease curve set at GlobalManager+10.
SF3_APPDATA(Vec3_Normalize, sub_820C76D0, Void, Compare)
SF3_APPDATA(EaseCurveSet_Constructor, sub_820C7A08, Int, Compare)

// --- Scene settings files and game-state accessors (820C7C50..820CB220) ---------------------------

// The lens flare's spot set (flare +10: +24 count, +28 capacity, +2C 16-byte spots).
SF3_APPDATA(LensFlareSpots_Add, sub_820C8198, Int, Compare)

// The text shown after a level-up: special attacks learnt, and for character 233 its other gains.
SF3_APPDATA(LevelUp_FormatGains, sub_820C87A0, Int, Compare)

// The progress block ([GlobalManager+C4]).
SF3_APPDATA(Game_ProgressWord147E, sub_820C8BD8, Int, Compare)

// MISC\PARAM.XML (GlobalManager_LoadParams): music numbers, the battle cursor, the UI and the
// audio volumes.
SF3_APPDATA(Params_ReadAudioVolumes, sub_820C9DD8, Void, Compare)
SF3_APPDATA(Params_ReadGameSettings, sub_820C9EF0, Int, Compare)

// 32 records of 0x3C bytes at +38E0 of the [GlobalManager+C0] object, by their id at +38.
SF3_APPDATA(Party_FindFreeRecord, sub_820CA980, Int, Compare)
SF3_APPDATA(Party_FindRecord, sub_820CA9B8, Int, Compare)

// New-game values of the progress block.
SF3_APPDATA(Progress_InitArmies, sub_820CB090, Void, Compare)

// Application and main loop, round 2: functions with effects, checked against a call journal.
SF3_APPDATA(MainScene_FreeBufferTable, sub_82174038, Void, Journal)
SF3_APPDATA(AppFlow_CreateStage, sub_821742D0, Int, Journal)
SF3_APPDATA(AppFlow_Update, sub_82174498, Void, Journal)
SF3_APPDATA(MainScene_Init, sub_82174988, Void, Journal)
SF3_APPDATA(MainScene_SetWorld, sub_82174C40, Void, Journal)
SF3_APPDATA(MainScene_CopyCameraVectors, sub_82174FB0, Void, Journal)
SF3_APPDATA(StateMachine_Destructor, sub_82175328, Void, Journal)
SF3_APPDATA(WidgetGroup_UpdateChildren, sub_82175C68, Void, Journal)
SF3_APPDATA(WidgetGroup_Destructor, sub_82175DF0, Void, Journal)
SF3_APPDATA(WidgetGroup_DrawChildren, sub_82175F60, Void, Journal)
SF3_APPDATA(File_ReadAll, sub_82177BC0, Int, Journal)
SF3_APPDATA(AppPlatform_GetTimeSeconds, sub_821784C8, Float, Journal)
SF3_APPDATA(GridMesh_InitTransform, sub_821786E0, Void, Compare)
SF3_APPDATA(AGApp_ReadPad, sub_82176B40, Void, Journal)
SF3_APPDATA(AGApp_Update, sub_82176D68, Void, Journal)
SF3_APPDATA(Battle_DrawUnitShadows, sub_821777B0, Void, Journal)
SF3_APPDATA(AGApp_Shutdown, sub_821779F0, Void, Journal)
SF3_APPDATA(GridMesh_BuildNetwork, sub_82177FF0, Int, Journal)
SF3_APPDATA(SaveFiles_CheckForPad, sub_82178340, Int, Journal)
SF3_APPDATA(Text_Draw, sub_821788B8, Void, Journal)
SF3_APPDATA(Text_DrawInRect, sub_821789F8, Void, Journal)
SF3_APPDATA(AGApp_Init, sub_82177230, Void, Journal)
SF3_APPDATA(GridMesh_BuildQuad, sub_82178198, Int, Journal)
SF3_APPDATA(Actor_TurnToDirection, sub_82176788, Int, Journal)
SF3_APPDATA(Model_LookAtPoint, sub_821768B8, Int, Journal)
SF3_APPDATA(Model_LookAtModel, sub_82176970, Int, Journal)
SF3_APPDATA(Actor_SetPosition, sub_821763C8, Void, Journal)

// --- Saves, profile and achievements (8217E720..82181000), round 2: journal checked ---

// Save storage on the platform object ([825E2838]): the "save" content (savegame.txt), its
// thumbnail and the DLC content. Each is started, then finished by Platform_Update's pump.
SF3_APPDATA(Storage_ReadFile, sub_8217E720, Int, Journal)
SF3_APPDATA(Storage_ReadFileOpen, sub_8217E960, Int, Journal)
SF3_APPDATA(Storage_WriteFileOpen, sub_8217EC40, Int, Journal)
SF3_APPDATA(Storage_SetThumbnail, sub_8217EE08, Int, Journal)
SF3_APPDATA(Storage_SetThumbnailRead, sub_8217F0A8, Int, Journal)
SF3_APPDATA(Storage_EnumerateDlc, sub_8217F268, Int, Journal)
SF3_APPDATA(Storage_ReadDlcFileOpen, sub_8217F440, Int, Journal)
// Sign-in states and gamer names; the achievement queue.
SF3_APPDATA(Platform_UpdateSignin, sub_8217F700, Void, Journal)
SF3_APPDATA(Platform_AwardAchievement, sub_8217F878, Int, Journal)
SF3_APPDATA(Platform_UpdateAchievements, sub_8217FB50, Int, Journal)
SF3_APPDATA(Platform_SetAchievementQueueSize, sub_8217FC58, Int, Journal)
// The profile settings (+310: 26 settings of 0x28 bytes, ids at 82006D88).
SF3_APPDATA(Platform_ReadProfileSettings, sub_8217FE98, Int, Journal)
SF3_APPDATA(Platform_PollProfileSettings, sub_821800D8, Int, Journal)
SF3_APPDATA(Platform_WriteProfileSetting, sub_82180468, Int, Journal)
// Start-up: the notification listener, pads, sign-in, storage and profile state, the settings'
// buffers.
SF3_APPDATA(Platform_Init, sub_82180688, Int, Journal)
SF3_APPDATA(Platform_Shutdown, sub_82180888, Int, Journal)
// Storage_WriteFile: writes the player's save (savegame.txt in the "save" content).
SF3_APPDATA(Storage_WriteFile, sub_82180960, Int, Journal)

// --- Movies, sound and pads (8217C9B8..8217E720), round 2: journal checked ---

// Sf3Media ([825E2830]): opening a movie and its subtitles; the movie's screen rectangle.
SF3_APPDATA(Sf3Media_LoadMovie, sub_8217CC08, Int, Journal)
SF3_APPDATA(Sf3Media_LoadMovieNumbered, sub_8217CCE8, Int, Journal)
// The sound manager ([825E2834]): construction (BGM player, voices, wave slots, the 16 MB wave
// buffer, the voice bank) and loading the queued sound effects.
SF3_APPDATA(Sf3Audio_LoadVoiceBank, sub_8217CDD8, Int, Journal)
SF3_APPDATA(Sf3Audio_LoadSfxWav, sub_8217D098, Int, Journal)
SF3_APPDATA(Sf3Audio_PlayCue, sub_8217D238, Int, Journal)
SF3_APPDATA(Sf3Audio_PlayBgmWma, sub_8217D410, Int, Journal)
SF3_APPDATA(Sf3Audio_StopAllSounds, sub_8217D650, Void, Journal)
SF3_APPDATA(Sf3Audio_Update, sub_8217D6B8, Void, Journal)
SF3_APPDATA(Sf3Audio_UnloadAllSfx, sub_8217D7C8, Int, Journal)
SF3_APPDATA(Sf3Audio_LoadTempSfx, sub_8217D9D0, Int, Journal)
SF3_APPDATA(Sf3Audio_UnloadTempSfx, sub_8217DB60, Int, Journal)
SF3_APPDATA(Sf3Audio_Destroy, sub_8217DC28, Void, Journal)
// Pads (XInputGetState) and the user's saves.
SF3_APPDATA(Platform_UpdatePads, sub_8217E170, Int, Journal)
SF3_APPDATA(Pad_FindStartPressed, sub_8217E1D8, Int, Journal)
SF3_APPDATA(Pad_AnyAOrStartPressed, sub_8217E238, Int, Journal)
SF3_APPDATA(Storage_UserHasSaves, sub_8217E3E0, Int, Journal)
SF3_APPDATA(Storage_EnumerateSaves, sub_8217E4F0, Int, Journal)

// --- Global data and resources (820C0000..820C7C50), round 2: functions with outside effects ----

// Table sets: destroying their tables.
SF3_APPDATA(StateTableSet_Destructor, sub_820C3758, Void, Journal)
SF3_APPDATA(LevelUpTableSet_DestructTables, sub_820C37B0, Void, Journal)
SF3_APPDATA(MotionTableSet_Destructor, sub_820C3A90, Void, Journal)
SF3_APPDATA(StateTraitTableSet_DestructTables, sub_820C3AE8, Void, Journal)

// The UI's texture loads, the resource caches (GlobalManager +C8/+CC/+D0) and the input poll.
SF3_APPDATA(GlobalUi_LoadTexture, sub_820C0DD8, Void, Journal)
SF3_APPDATA(ModelCache_DetachAll, sub_820C6C70, Void, Journal)
SF3_APPDATA(ResourceCache_ReleaseAll, sub_820C6DC8, Void, Journal)
SF3_APPDATA(ResourceCache_Acquire, sub_820C6E70, Int, Journal)
SF3_APPDATA(Input_Poll, sub_820C75D0, Int, Journal)

// AppResMgr's loaders: models, textures and whole files, from the current XAF archive or the disc.
SF3_APPDATA(AppResMgr_LoadModelNode, sub_820C63D0, Int, Journal)
SF3_APPDATA(AppResMgr_LoadModel, sub_820C6540, Int, Journal)
SF3_APPDATA(AppResMgr_LoadTexture, sub_820C66A0, Int, Journal)
SF3_APPDATA(AppResMgr_ReadFile, sub_820C6728, Int, Journal)

// GlobalManager's loaders (run by GlobalManager_LoadAll at start-up).
SF3_APPDATA(GlobalManager_LoadParams, sub_820C0358, Void, Journal)
SF3_APPDATA(GlobalManager_LoadTables, sub_820C03D8, Void, Journal)
SF3_APPDATA(GlobalManager_LoadMissionData, sub_820C1020, Void, Journal)
SF3_APPDATA(GlobalManager_LoadActorFiles, sub_820C10C0, Void, Journal)
SF3_APPDATA(GlobalManager_LoadAll, sub_820C1368, Void, Journal)
SF3_APPDATA(GlobalManager_ResetSceneState, sub_820C01A8, Void, Journal)

// The camera controller's vectors ([825E2118] +20 position, +30 target, +60 shake offset) and the
// stick vector (vector loads and stores only: lane copies, no vector arithmetic).
SF3_APPDATA(CameraCtrl_GetPosition, sub_820C5CB0, Void, Journal)
SF3_APPDATA(CameraCtrl_GetTarget, sub_820C5CE8, Void, Journal)
SF3_APPDATA(CameraCtrl_SetPosition, sub_820C5D70, Int, Journal)
SF3_APPDATA(CameraView_SetAndApply, sub_820C5ED8, Void, Journal)
SF3_APPDATA(Input_StickVector, sub_820C7298, Void, Journal)
SF3_APPDATA(CameraShake_Update, sub_820C7730, Void, Journal)
SF3_APPDATA(GlobalManager_CreateAll, sub_820C47F0, Void, Journal)

// GlobalManager: creating and destroying everything it owns.
SF3_APPDATA(GlobalManager_DestroyAll, sub_820C5578, Void, Journal)

// --- Drawing and resource files (82178B10..8217C9B8), round 2: journal checked ---

// Draw2D (the 2D sprite renderer): text with a shadow, its texture list and the quads it draws
// through UIRenderer_DrawIndexedUP (vertex buffers 825E2768 and 825E2708, indices 825C0A14).
SF3_APPDATA(Draw2D_DrawTextShadowed, sub_82178B10, Void, Journal)
SF3_APPDATA(Draw2D_Destructor, sub_82178C90, Void, Journal)
SF3_APPDATA(Draw2D_SetTexture, sub_82178D18, Int, Journal)
SF3_APPDATA(Draw2D_DrawSprite, sub_82178E08, Void, Journal)
SF3_APPDATA(Draw2D_DrawSpriteTinted, sub_82178F28, Void, Journal)
SF3_APPDATA(Draw2D_FillRectGradientH, sub_82179048, Void, Journal)
SF3_APPDATA(Draw2D_FillRectGradientV, sub_82179158, Void, Journal)
SF3_APPDATA(Draw2D_DrawNumber, sub_82179268, Void, Journal)
SF3_APPDATA(LensFlare_Draw, sub_821795C0, Void, Journal)
// The loading screen: its "Global" UI layer and the frame it draws.
SF3_APPDATA(LoadingScreen_DrawGlobalLayer, sub_82179E20, Void, Journal)
SF3_APPDATA(LoadingScreen_DrawFrame, sub_82179FB8, Void, Journal)
// XafManager ([825E17F8]): the six XAF packs (PACK\*.XAF, names at 825C0A30), loaded by its thread.
SF3_APPDATA(XafManager_Destructor, sub_8217A848, Void, Journal)
SF3_APPDATA(XafManager_LoadPack, sub_8217A9C8, Int, Journal)
SF3_APPDATA(PostEffect_DrawFogLightDebug, sub_8217B0D8, Int, Journal)
SF3_APPDATA(PostEffect_Create, sub_8217B448, Int, Journal)
SF3_APPDATA(TileHighlight_Draw, sub_8217C3D0, Void, Journal)
// JobQueue: sixteen slots (+48 jobs, +8 their events, +88 the next) served by a thread.
SF3_APPDATA(JobQueue_Push, sub_8217C5D0, Int, Journal)
SF3_APPDATA(JobQueue_Destructor, sub_8217C7C8, Void, Journal)
SF3_APPDATA(Sf3Media_OpenMemory, sub_8217C928, Int, Journal)
SF3_APPDATA(PostEffect_DrawDebug, sub_8217BCD8, Int, Journal)

// --- Scene settings, data tables and stage objects ---
SF3_APPDATA(SkyBox_Update, sub_820C7DF8, Void, Journal)
SF3_APPDATA(SkyBox_UpdateAll, sub_820C7F28, Void, Journal)
SF3_APPDATA(SkyBox_DrawAll, sub_820C7F98, Void, Journal)
SF3_APPDATA(LensFlareSpots_Draw, sub_820C81F0, Void, Journal)
SF3_APPDATA(LensFlare_Free, sub_820C8450, Void, Journal)
SF3_APPDATA(LensFlareSet_Draw, sub_820C84E8, Void, Journal)
SF3_APPDATA(LensFlare_ReadXml, sub_820C8560, Int, Journal)
SF3_APPDATA(Progress_Reset, sub_820CA650, Void, Journal)
SF3_APPDATA(SortedIdIndex_Build, sub_820CB298, Int, Journal)
SF3_APPDATA(IdSlotIndex_Build, sub_820CB548, Int, Journal)
SF3_APPDATA(VectorConstructorIterator, sub_820CCC70, Void, Journal)
SF3_APPDATA(FxManager_FreeTemporary, sub_820CCD40, Void, Journal)
SF3_APPDATA(FxManager_Update, sub_820CCDD8, Void, Journal)
SF3_APPDATA(FxManager_DetachAll, sub_820CCE90, Void, Journal)
SF3_APPDATA(FxManager_Clear, sub_820CCF28, Void, Journal)
SF3_APPDATA(FxManager_LoadAll, sub_820CD1C8, Void, Journal)
SF3_APPDATA(FxManager_LoadTemporary, sub_820CD3F0, Void, Journal)
SF3_APPDATA(FxManager_Draw, sub_820CD668, Void, Journal)
SF3_APPDATA(FxManager_Create, sub_820CD738, Int, Journal)
SF3_APPDATA(Roster_Build, sub_820D3030, Void, Journal)
SF3_APPDATA(StageObjects_LoadStep, sub_820D3BA0, Int, Journal)
SF3_APPDATA(StageObjects_DrawObjects, sub_820D3E10, Int, Journal)
SF3_APPDATA(StageObjects_Unload, sub_820D3F88, Void, Journal)
SF3_APPDATA(StageObjects_Load, sub_820D4080, Int, Journal)
SF3_APPDATA(StageObjects_Update, sub_820D41D8, Int, Journal)
SF3_APPDATA(ScreenRect_Draw, sub_820D4328, Void, Journal)
SF3_APPDATA(MotionSet_LoadXml, sub_820D4728, Int, Journal)
SF3_APPDATA(MotionTable_LoadFile, sub_820D4820, Int, Journal)
SF3_APPDATA(MotionTable_Construct, sub_820D4B28, Int, Journal)

#undef SF3_APPDATA_INNER
