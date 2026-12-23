// sf3 - recompiled functions with no hook of their own that the native code in
// src/hooks/sf3_appdata.cpp calls: each gets a hook that only records the call for a journal check
// (SF3_JOURNALED in src/hooks/sf3_journal.h) and runs the original.

SF3_JOURNALED(sub_820D58C8, 0x820D58C8)  // called by GlobalManager_CreateAll
SF3_JOURNALED(sub_820D5FF0, 0x820D5FF0)  // called by a virtual table
SF3_JOURNALED(sub_820D6100, 0x820D6100)  // called by a virtual table
SF3_JOURNALED(sub_820D9380, 0x820D9380)  // called by GlobalManager_LoadMissionData
SF3_JOURNALED(sub_820D9D48, 0x820D9D48)  // LevelUpTableSet_Constructor
SF3_JOURNALED(sub_820DA0A0, 0x820DA0A0)  // called by GlobalManager_CreateAll
SF3_JOURNALED(sub_820DDFE0, 0x820DDFE0)  // called by GlobalManager_CreateAll
SF3_JOURNALED(sub_820DE038, 0x820DE038)  // called by GlobalManager_LoadMissionData
SF3_JOURNALED(sub_820DF8A0, 0x820DF8A0)  // called by a virtual table
SF3_JOURNALED(sub_820E0188, 0x820E0188)  // called by a virtual table
SF3_JOURNALED(sub_820E37A0, 0x820E37A0)  // called by a virtual table
SF3_JOURNALED(sub_820E3990, 0x820E3990)  // Cursor_Update
SF3_JOURNALED(sub_820E7EE0, 0x820E7EE0)  // called by a virtual table
SF3_JOURNALED(sub_820E98C8, 0x820E98C8)  // called by a virtual table
SF3_JOURNALED(sub_820E99A8, 0x820E99A8)  // called by a virtual table
SF3_JOURNALED(sub_820E9AD0, 0x820E9AD0)  // called by a virtual table
SF3_JOURNALED(sub_820E9E20, 0x820E9E20)  // called by a virtual table
SF3_JOURNALED(sub_820ED7D0, 0x820ED7D0)  // called by a virtual table
SF3_JOURNALED(sub_820EEA00, 0x820EEA00)  // called by a virtual table
SF3_JOURNALED(sub_820F2420, 0x820F2420)  // called by a virtual table
SF3_JOURNALED(sub_820FDA40, 0x820FDA40)  // BSBattleFlow_Update
SF3_JOURNALED(sub_820FE648, 0x820FE648)  // BSNextUnit_Update
SF3_JOURNALED(sub_820FEAD0, 0x820FEAD0)  // BSPickup_Update
SF3_JOURNALED(sub_820FED98, 0x820FED98)  // called by a virtual table
SF3_JOURNALED(sub_820FF4F8, 0x820FF4F8)  // called by a virtual table
SF3_JOURNALED(sub_820FF5F8, 0x820FF5F8)  // called by a virtual table
SF3_JOURNALED(sub_820FFC58, 0x820FFC58)  // BSPause_Update
SF3_JOURNALED(sub_821010F0, 0x821010F0)  // BSVictory_Update
SF3_JOURNALED(sub_82102300, 0x82102300)  // BSTargetPicker_Update
SF3_JOURNALED(sub_82102CA8, 0x82102CA8)  // BSActionWheel_Enter
SF3_JOURNALED(sub_82104548, 0x82104548)  // BSActionWheel_Update
SF3_JOURNALED(sub_82105960, 0x82105960)  // called by a virtual table
SF3_JOURNALED(sub_82105FF8, 0x82105FF8)  // called by a virtual table
SF3_JOURNALED(sub_821078F8, 0x821078F8)  // BattleFlow_Update
SF3_JOURNALED(sub_82108280, 0x82108280)  // called by a virtual table
SF3_JOURNALED(sub_821086F8, 0x821086F8)  // called by a virtual table
SF3_JOURNALED(sub_82108968, 0x82108968)  // called by a virtual table
SF3_JOURNALED(sub_821089A8, 0x821089A8)  // called by a virtual table
SF3_JOURNALED(sub_821096B0, 0x821096B0)  // called by a virtual table
SF3_JOURNALED(sub_821097F8, 0x821097F8)  // called by a virtual table
SF3_JOURNALED(sub_821099A8, 0x821099A8)  // BSTarget_Update
SF3_JOURNALED(sub_82109C70, 0x82109C70)  // called by a virtual table
SF3_JOURNALED(sub_8210A020, 0x8210A020)  // BSAIAct_Update
SF3_JOURNALED(sub_8210A348, 0x8210A348)  // BSAITarget_Enter
SF3_JOURNALED(sub_8210A528, 0x8210A528)  // BSAITarget_Update
SF3_JOURNALED(sub_8210A848, 0x8210A848)  // AiMove_WalkPath
SF3_JOURNALED(sub_8210AA58, 0x8210AA58)  // BSAIWait_Update
SF3_JOURNALED(sub_82111A10, 0x82111A10)  // called by a virtual table
SF3_JOURNALED(sub_82111C28, 0x82111C28)  // called by a virtual table
SF3_JOURNALED(sub_82111F58, 0x82111F58)  // BSBattleStart_Update
SF3_JOURNALED(sub_821121A0, 0x821121A0)  // BSConditions_Enter
SF3_JOURNALED(sub_821123B8, 0x821123B8)  // BSConditions_Update
SF3_JOURNALED(sub_82118C10, 0x82118C10)  // called by a virtual table
SF3_JOURNALED(sub_821191C8, 0x821191C8)  // called by a virtual table
SF3_JOURNALED(sub_8211B8F8, 0x8211B8F8)  // called by a virtual table
SF3_JOURNALED(sub_8211B960, 0x8211B960)  // called by a virtual table
SF3_JOURNALED(sub_8211B9C8, 0x8211B9C8)  // called by a virtual table
SF3_JOURNALED(sub_8211BA20, 0x8211BA20)  // called by a virtual table
SF3_JOURNALED(sub_8211BA88, 0x8211BA88)  // called by a virtual table
SF3_JOURNALED(sub_8211C308, 0x8211C308)  // called by a virtual table
SF3_JOURNALED(sub_82122A58, 0x82122A58)  // called by GlobalManager_LoadActorFiles
SF3_JOURNALED(sub_82122E80, 0x82122E80)  // called by GlobalManager_CreateAll
SF3_JOURNALED(sub_8212E5E0, 0x8212E5E0)  // called by GlobalManager_CreateAll
SF3_JOURNALED(sub_8212E628, 0x8212E628)  // called by GlobalManager_ResetSceneState
SF3_JOURNALED(sub_8212ECC8, 0x8212ECC8)  // StateTraitTableSet_Constructor
SF3_JOURNALED(sub_8212FAF8, 0x8212FAF8)  // called by GlobalManager_CreateAll
SF3_JOURNALED(sub_82130C80, 0x82130C80)  // called by GlobalManager_LoadMissionData
SF3_JOURNALED(sub_82131F40, 0x82131F40)  // called by GlobalManager_LoadMissionData
SF3_JOURNALED(sub_821345B0, 0x821345B0)  // called by a virtual table
SF3_JOURNALED(sub_821361A8, 0x821361A8)  // called by a virtual table
SF3_JOURNALED(sub_82136690, 0x82136690)  // called by a virtual table
SF3_JOURNALED(sub_82137710, 0x82137710)  // called by a virtual table
SF3_JOURNALED(sub_8213C240, 0x8213C240)  // called by a virtual table
SF3_JOURNALED(sub_8213D198, 0x8213D198)  // called by a virtual table
SF3_JOURNALED(sub_8213F3B8, 0x8213F3B8)  // called by a virtual table
SF3_JOURNALED(sub_821406E0, 0x821406E0)  // called by a virtual table
SF3_JOURNALED(sub_82140F90, 0x82140F90)  // called by a virtual table
SF3_JOURNALED(sub_82142730, 0x82142730)  // called by a virtual table
SF3_JOURNALED(sub_82144C90, 0x82144C90)  // called by a virtual table
SF3_JOURNALED(sub_82145B30, 0x82145B30)  // called by a virtual table
SF3_JOURNALED(sub_82146C70, 0x82146C70)  // called by a virtual table
SF3_JOURNALED(sub_821477E0, 0x821477E0)  // called by a virtual table
SF3_JOURNALED(sub_8214FCA8, 0x8214FCA8)  // called by a virtual table
SF3_JOURNALED(sub_82152250, 0x82152250)  // called by a virtual table
SF3_JOURNALED(sub_82154920, 0x82154920)  // WSMainMap_Update
SF3_JOURNALED(sub_821567E8, 0x821567E8)  // WSMenu_Update
SF3_JOURNALED(sub_82157270, 0x82157270)  // WSMission_Update
SF3_JOURNALED(sub_82159240, 0x82159240)  // called by a virtual table
SF3_JOURNALED(sub_82159620, 0x82159620)  // called by a virtual table
SF3_JOURNALED(sub_82159A80, 0x82159A80)  // TitleStage_VFunc1
SF3_JOURNALED(sub_8215A0E8, 0x8215A0E8)  // TSMainMenu_Update
SF3_JOURNALED(sub_8215A728, 0x8215A728)  // TSTitle_Update
SF3_JOURNALED(sub_8215B420, 0x8215B420)  // called by a virtual table
SF3_JOURNALED(sub_8215CD40, 0x8215CD40)  // MSOrganize_Update
SF3_JOURNALED(sub_8215EF50, 0x8215EF50)  // MSTopMenu_Update
SF3_JOURNALED(sub_8215FA28, 0x8215FA28)  // called by a virtual table
SF3_JOURNALED(sub_8215FDE0, 0x8215FDE0)  // called by a virtual table
SF3_JOURNALED(sub_821619E0, 0x821619E0)  // LoadFileList_Update
SF3_JOURNALED(sub_82162928, 0x82162928)  // called by a virtual table
SF3_JOURNALED(sub_82163488, 0x82163488)  // OptionMenu_Update
SF3_JOURNALED(sub_82167168, 0x82167168)  // called by a virtual table
SF3_JOURNALED(sub_82167280, 0x82167280)  // Save_Update
SF3_JOURNALED(sub_82168550, 0x82168550)  // SLCheckDevice_Update
SF3_JOURNALED(sub_82170370, 0x82170370)  // called by a virtual table
SF3_JOURNALED(sub_821711D0, 0x821711D0)  // called by a virtual table
SF3_JOURNALED(sub_82172FF8, 0x82172FF8)  // called by a virtual table
SF3_JOURNALED(sub_821735B8, 0x821735B8)  // called by a virtual table
SF3_JOURNALED(sub_821764A0, 0x821764A0)  // Actor_RotateAboutSelf
SF3_JOURNALED(sub_821765B0, 0x821765B0)  // Matrix_OrientTowards
SF3_JOURNALED(sub_82179C40, 0x82179C40)  // LoadingScreen_AnimateIcon
SF3_JOURNALED(sub_8217B3D8, 0x8217B3D8)  // PostEffect_Init
SF3_JOURNALED(sub_8217DE40, 0x8217DE40)  // Camera_WorldToScreen
SF3_JOURNALED(sub_82180CD0, 0x82180CD0)  // Platform_Update
SF3_JOURNALED(sub_821B5AA0, 0x821B5AA0)  // called by a virtual table
SF3_JOURNALED(sub_821C1B00, 0x821C1B00)  // ID3DXBuffer::QueryInterface
SF3_JOURNALED(sub_821DA9D8, 0x821DA9D8)  // called by AppResMgr_ReadFile
SF3_JOURNALED(sub_821DD698, 0x821DD698)  // operator_new
SF3_JOURNALED(sub_821DD760, 0x821DD760)  // XUserReadProfileSettings_Wrapper
SF3_JOURNALED(sub_821DD7C8, 0x821DD7C8)  // XUserWriteProfileSettings_Wrapper
SF3_JOURNALED(sub_821DDB58, 0x821DDB58)  // called by a virtual table
SF3_JOURNALED(sub_821DDED8, 0x821DDED8)  // called by a virtual table
SF3_JOURNALED(sub_821DFC08, 0x821DFC08)  // called by the engine allocator
SF3_JOURNALED(sub_821DFD30, 0x821DFD30)  // called by the engine allocator
SF3_JOURNALED(sub_821E0778, 0x821E0778)  // called by AppResMgr_LoadTexture
SF3_JOURNALED(sub_821E0D98, 0x821E0D98)  // called by a virtual table
SF3_JOURNALED(sub_821E13C8, 0x821E13C8)  // called by XafManager_LoadPack
SF3_JOURNALED(sub_821E2530, 0x821E2530)  // called by a virtual table
SF3_JOURNALED(sub_821E2588, 0x821E2588)  // called by a virtual table
SF3_JOURNALED(sub_821E25C0, 0x821E25C0)  // called by a virtual table
SF3_JOURNALED(sub_821E2650, 0x821E2650)  // called by a virtual table
SF3_JOURNALED(sub_821E2778, 0x821E2778)  // called by a virtual table
SF3_JOURNALED(sub_821E2EC0, 0x821E2EC0)  // called by a virtual table
SF3_JOURNALED(sub_821E3018, 0x821E3018)  // called by AGApp_ReadPad
SF3_JOURNALED(sub_821E3F00, 0x821E3F00)  // called by a virtual table
SF3_JOURNALED(sub_821E4368, 0x821E4368)  // called by a virtual table
SF3_JOURNALED(sub_821E88B8, 0x821E88B8)  // operator_delete
SF3_JOURNALED(sub_821E8BD8, 0x821E8BD8)  // called by a virtual table
SF3_JOURNALED(sub_821E8D60, 0x821E8D60)  // called by a virtual table
SF3_JOURNALED(sub_821EA890, 0x821EA890)  // called by a virtual table
SF3_JOURNALED(sub_821EACA0, 0x821EACA0)  // called by a virtual table
SF3_JOURNALED(sub_821EB060, 0x821EB060)  // called by a virtual table
SF3_JOURNALED(sub_821EB300, 0x821EB300)  // called by a virtual table
SF3_JOURNALED(sub_821EB480, 0x821EB480)  // called by a virtual table
SF3_JOURNALED(sub_821EC880, 0x821EC880)  // called by a virtual table
SF3_JOURNALED(sub_821EC900, 0x821EC900)  // called by a virtual table
SF3_JOURNALED(sub_821EC9E8, 0x821EC9E8)  // called by a virtual table
SF3_JOURNALED(sub_821ECA58, 0x821ECA58)  // called by a virtual table
SF3_JOURNALED(sub_821ECAD0, 0x821ECAD0)  // Model_ApplyPose
SF3_JOURNALED(sub_821ECB78, 0x821ECB78)  // called by a virtual table
SF3_JOURNALED(sub_821ECCF8, 0x821ECCF8)  // called by a virtual table
SF3_JOURNALED(sub_821ECE60, 0x821ECE60)  // called by a virtual table
SF3_JOURNALED(sub_821ED300, 0x821ED300)  // called by a virtual table
SF3_JOURNALED(sub_821ED388, 0x821ED388)  // called by a virtual table
SF3_JOURNALED(sub_821EDEC8, 0x821EDEC8)  // called by a virtual table
SF3_JOURNALED(sub_821EDF48, 0x821EDF48)  // called by a virtual table
SF3_JOURNALED(sub_821EE2A8, 0x821EE2A8)  // called by a virtual table
SF3_JOURNALED(sub_821EF060, 0x821EF060)  // called by a virtual table
SF3_JOURNALED(sub_821EF1A8, 0x821EF1A8)  // called by a virtual table
SF3_JOURNALED(sub_821EF2C8, 0x821EF2C8)  // called by a virtual table
SF3_JOURNALED(sub_821EF550, 0x821EF550)  // called by a virtual table
SF3_JOURNALED(sub_821EF8A8, 0x821EF8A8)  // called by a virtual table
SF3_JOURNALED(sub_821EFB30, 0x821EFB30)  // called by a virtual table
SF3_JOURNALED(sub_821EFD40, 0x821EFD40)  // called by a virtual table
SF3_JOURNALED(sub_821EFFE8, 0x821EFFE8)  // called by a virtual table
SF3_JOURNALED(sub_821F02E8, 0x821F02E8)  // called by a virtual table
SF3_JOURNALED(sub_821F0D50, 0x821F0D50)  // called by a virtual table
SF3_JOURNALED(sub_821F0E50, 0x821F0E50)  // called by a virtual table
SF3_JOURNALED(sub_821F13A8, 0x821F13A8)  // called by a virtual table
SF3_JOURNALED(sub_821F1438, 0x821F1438)  // called by a virtual table
SF3_JOURNALED(sub_821F16E8, 0x821F16E8)  // called by a virtual table
SF3_JOURNALED(sub_821F7C40, 0x821F7C40)  // called by FxManager_LoadAll
SF3_JOURNALED(sub_821F87C0, 0x821F87C0)  // called by FxManager_LoadAll
SF3_JOURNALED(sub_821FA998, 0x821FA998)  // called by a virtual table
SF3_JOURNALED(sub_821FABB0, 0x821FABB0)  // called by FxManager_LoadAll
SF3_JOURNALED(sub_821FAFE0, 0x821FAFE0)  // called by FxManager_FreeTemporary
SF3_JOURNALED(sub_821FB278, 0x821FB278)  // called by StageObjects_LoadStep
SF3_JOURNALED(sub_821FB330, 0x821FB330)  // called by StageObjects_LoadStep
SF3_JOURNALED(sub_821FB3E8, 0x821FB3E8)  // called by StageObjects_Update
SF3_JOURNALED(sub_821FBF70, 0x821FBF70)  // called by StageObjects_LoadStep
SF3_JOURNALED(sub_821FC018, 0x821FC018)  // called by StageObjects_Update
SF3_JOURNALED(sub_821FC090, 0x821FC090)  // called by StageObjects_DrawObjects
SF3_JOURNALED(sub_821FC118, 0x821FC118)  // called by StageObjects_Unload
SF3_JOURNALED(sub_821FC340, 0x821FC340)  // called by StageObjects_LoadStep
SF3_JOURNALED(sub_821FC470, 0x821FC470)  // called by StageObjects_LoadStep
SF3_JOURNALED(sub_821FC6C8, 0x821FC6C8)  // called by a virtual table
SF3_JOURNALED(sub_821FC9C8, 0x821FC9C8)  // called by a virtual table
SF3_JOURNALED(sub_821FCDD8, 0x821FCDD8)  // called by a virtual table
SF3_JOURNALED(sub_821FD170, 0x821FD170)  // called by a virtual table
SF3_JOURNALED(sub_821FD3D0, 0x821FD3D0)  // called by a virtual table
SF3_JOURNALED(sub_821FD4E8, 0x821FD4E8)  // called by a virtual table
SF3_JOURNALED(sub_821FD7A0, 0x821FD7A0)  // called by a virtual table
SF3_JOURNALED(sub_821FD848, 0x821FD848)  // called by a virtual table
SF3_JOURNALED(sub_821FD8B8, 0x821FD8B8)  // called by a virtual table
SF3_JOURNALED(sub_821FD9D0, 0x821FD9D0)  // called by a virtual table
SF3_JOURNALED(sub_821FE158, 0x821FE158)  // called by a virtual table
SF3_JOURNALED(sub_821FE1A8, 0x821FE1A8)  // called by a virtual table
SF3_JOURNALED(sub_821FE968, 0x821FE968)  // called by a virtual table
SF3_JOURNALED(sub_821FF238, 0x821FF238)  // called by TileHighlight_Draw
SF3_JOURNALED(sub_821FFFD0, 0x821FFFD0)  // called by a virtual table
SF3_JOURNALED(sub_82201E48, 0x82201E48)  // called by a virtual table
SF3_JOURNALED(sub_82201EA0, 0x82201EA0)  // called by a virtual table
SF3_JOURNALED(sub_82201F70, 0x82201F70)  // called by a virtual table
SF3_JOURNALED(sub_82201FE8, 0x82201FE8)  // called by a virtual table
SF3_JOURNALED(sub_82202030, 0x82202030)  // called by a virtual table
SF3_JOURNALED(sub_82202088, 0x82202088)  // called by a virtual table
SF3_JOURNALED(sub_82202240, 0x82202240)  // called by a virtual table
SF3_JOURNALED(sub_822024E0, 0x822024E0)  // called by a virtual table
SF3_JOURNALED(sub_82203640, 0x82203640)  // called by a virtual table
SF3_JOURNALED(sub_82203798, 0x82203798)  // called by a virtual table
SF3_JOURNALED(sub_822038E8, 0x822038E8)  // called by a virtual table
SF3_JOURNALED(sub_82203988, 0x82203988)  // called by a virtual table
SF3_JOURNALED(sub_82203A10, 0x82203A10)  // called by a virtual table
SF3_JOURNALED(sub_82203A70, 0x82203A70)  // called by a virtual table
SF3_JOURNALED(sub_82203B20, 0x82203B20)  // called by a virtual table
SF3_JOURNALED(sub_82203BB0, 0x82203BB0)  // called by a virtual table
SF3_JOURNALED(sub_82203C08, 0x82203C08)  // called by a virtual table
SF3_JOURNALED(sub_82203C90, 0x82203C90)  // called by a virtual table
SF3_JOURNALED(sub_82203D00, 0x82203D00)  // called by a virtual table
SF3_JOURNALED(sub_82203D68, 0x82203D68)  // called by a virtual table
SF3_JOURNALED(sub_82203E28, 0x82203E28)  // called by a virtual table
SF3_JOURNALED(sub_82204390, 0x82204390)  // called by a virtual table
SF3_JOURNALED(sub_82204508, 0x82204508)  // called by a virtual table
SF3_JOURNALED(sub_822045E8, 0x822045E8)  // called by a virtual table
SF3_JOURNALED(sub_82204710, 0x82204710)  // called by a virtual table
SF3_JOURNALED(sub_822047E0, 0x822047E0)  // called by a virtual table
SF3_JOURNALED(sub_822048B0, 0x822048B0)  // called by a virtual table
SF3_JOURNALED(sub_82205E38, 0x82205E38)  // called by a virtual table
SF3_JOURNALED(sub_82205F68, 0x82205F68)  // called by a virtual table
