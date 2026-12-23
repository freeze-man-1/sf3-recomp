// leafgen: calls only.
// sf3 - part of src/hooks/sf3_worldmap.cpp (included inside its namespace): see there.
// Logo, title, party select and game clear: 82159168..8215FA28 and 82173218..82173858.
//
// The stages (LogoStage, TitleStage, MarshalingStage, GameClearStage) and the scene nodes of the
// title (TSTitle, TSMainMenu) and of party select (MSTopMenu, MSOrganize, MSRetreat) are singletons,
// one global each; how they fit together is in NOTES.md. Party select's party list (MSOrganize) is a
// doubly linked list of 0x18-byte nodes: +0 character id, +4 its status record, +8 selected,
// +0xC the node before it in sorted order, +0x10 previous, +0x14 next.

}  // namespace

#define SF3_GUEST(symbol) extern "C" void symbol(PPCContext& __restrict, u8*);
SF3_GUEST(sub_820E02C8)  // StageBase_Constructor(stage): base vtable, +4 (finished) = 0
SF3_GUEST(sub_820E02E0)  // StageBase_Destructor(stage)
SF3_GUEST(sub_820FC558)  // (vector, capacity): reserves a pointer vector
SF3_GUEST(sub_82137930)  // WSArrangeSelect_Create()
SF3_GUEST(sub_82158A88)  // WSPerformance_Create() for [825E2188]
SF3_GUEST(sub_821587A8)  // WSPerformance_Create() for [825E2180]
SF3_GUEST(sub_8215A6B8)  // TSMainMenu_Create()
SF3_GUEST(sub_8215B1E8)  // MarshalingStage_ClearChosen(stage)
SF3_GUEST(sub_8215B1F8)  // MarshalingStage_AddChosen(stage, id)
SF3_GUEST(sub_8215B8E0)  // MarshalingStage_Create(): the instance
SF3_GUEST(sub_8215C190)  // MSOrganize_Create()
SF3_GUEST(sub_8215D458)  // MSRetreat_Create()
SF3_GUEST(sub_8215EC70)  // MSTopMenu_SetPhase(menu, phase)
SF3_GUEST(sub_8215F888)  // MSTopMenu_Create(): the instance
SF3_GUEST(sub_82163280)  // MissionDetail_Create()
SF3_GUEST(sub_82163B28)  // OptionMenu_Create()
SF3_GUEST(sub_82168A88)  // SLCheckDevice_Create()
SF3_GUEST(sub_8216DB10)  // WSCharDetail_Create()
SF3_GUEST(sub_82175188)  // StateNodeBase_Destructor(node): the base vtable 8200676C
SF3_GUEST(sub_821753A0)  // StateNode_AddChild(node, child)
SF3_GUEST(sub_821753D8)  // StateNode_Constructor(node)
SF3_GUEST(sub_821E88B8)  // operator_delete
SF3_GUEST(sub_820D3F80)  // (one-load getter of +0x2C): MarshalingStage's chosen member count
SF3_GUEST(sub_820DCF08)  // IconManager_ApplyIcon(manager, 0, character id, binding, 0)
SF3_GUEST(sub_820FBDE8)  // (MSSceneManager's +0x10 member: destructor)
SF3_GUEST(sub_82121320)  // (battle object's model +0x50: draw (model, 0))
SF3_GUEST(sub_8212F4A0)  // MenuCursor_Set(cursor, count, index, rows per page, 0)
SF3_GUEST(sub_8212F4E0)  // MenuCursor_Down(cursor, no wrap)
SF3_GUEST(sub_8212F558)  // MenuCursor_Up(cursor, no wrap)
SF3_GUEST(sub_8215B228)  // MarshalingStage_GetChosen(stage, i)
SF3_GUEST(sub_8215BEF0)  // MSOrganize_UpdateFace(list)
SF3_GUEST(sub_82120E50)  // (model parts): before they are taken off
SF3_GUEST(sub_821233B0)  // (effect list, slot): frees the slot
SF3_GUEST(sub_8215D648)  // MSSceneManager_UnloadModel(manager, object)
SF3_GUEST(sub_8215D998)  // MSSceneManager_LoadModel(manager, object, character id)
SF3_GUEST(sub_821600F0)  // ArrowSystem_SetPosition(arrow, f1 x, f2 y)
SF3_GUEST(sub_82175198)  // State_SetNext(node, next): the parent's pending child
SF3_GUEST(sub_82187018)  // D3DDevice_SetRenderState_SrcBlend(device, blend)
SF3_GUEST(sub_821870A8)  // D3DDevice_SetRenderState_DestBlend(device, blend)
SF3_GUEST(sub_82187588)  // D3DDevice_SetRenderState_ZEnable(device, on)
SF3_GUEST(sub_821875C8)  // D3DDevice_SetRenderState_ZWriteEnable(device, on)
SF3_GUEST(sub_821E0CB0)  // (frees the object MSSceneManager keeps at +0x1448)
SF3_GUEST(sub_821F70A0)  // (UI animation set, r6 name, f1 x, f2 y): places the named object
SF3_GUEST(sub_821F7150)  // (UI animation set, r5 name, r6 flag, f1 dt): steps the named object
SF3_GUEST(sub_821FDB18)  // UITexture_Release(binding)
SF3_GUEST(sub_821FDF08)  // UITexture_Init(binding)
SF3_GUEST(sub_821FE270)  // UINode_SetTexture(node, binding)
SF3_GUEST(sub_820C8A60)  // Progress_PushPending via the text table's owner (table, character id)
SF3_GUEST(sub_820C8A98)  // Progress_ClearPending via the text table's owner (table)
SF3_GUEST(sub_820D8318)  // MsgBox_IsYes(box): yes, or a box with one choice
SF3_GUEST(sub_820D8E58)  // MsgBoxManager_Close(manager, flag)
SF3_GUEST(sub_820DD580)  // ScreenWipe_Start(wipe, type)
SF3_GUEST(sub_8212F320)  // MenuCursor_Init(cursor, count, index)
SF3_GUEST(sub_82159FB0)  // TSMainMenu_ShowStorageMessage(menu)
SF3_GUEST(sub_821602B8)  // ArrowSystem_SetTime(arrow, f1)
SF3_GUEST(sub_82168208)  // SLCheckDevice_HasSave(node)
SF3_GUEST(sub_821751F0)  // StateNode_ApplyPending(node)
SF3_GUEST(sub_8217E160)  // Sf3Audio_GetManager(): really the storage manager [825E2838]
SF3_GUEST(sub_8217E3E0)  // (storage: whether the user has a device (manager, user))
SF3_GUEST(sub_8217E490)  // (storage: XContentGetDeviceData (manager, device, flags)): 2 when usable
SF3_GUEST(sub_82181348)  // Sf3Audio_SetMode0(object)
SF3_GUEST(sub_820C9028)  // CharTable_GetStatus(text table, character id): the character's status record
SF3_GUEST(sub_820D1A60)  // CharStatus_Order(status): the character's place in the roster
SF3_GUEST(sub_8211CD68)  // (battle object, matrix): places the model
SF3_GUEST(sub_8211D290)  // (battle object, transform, f1 time): starts its idle motion
SF3_GUEST(sub_821214E8)  // (battle object's model +0x50, f1 dt): animates it
SF3_GUEST(sub_8215B258)  // MarshalingStage_GetPreset(stage, i)
SF3_GUEST(sub_8215B288)  // MarshalingStage_GetMember(stage, i)
SF3_GUEST(sub_8215B2D0)  // MarshalingStage_MemberCount(stage): preset + chosen
SF3_GUEST(sub_821DD698)  // operator_new(size)
SF3_GUEST(sub_821DD758)  // operator_new_array(size)
SF3_GUEST(sub_821E18C0)  // File_Open(path, mode 1, &handle, 0, 0): 0 when opened
SF3_GUEST(sub_821E19D0)  // File_Close(handle)
SF3_GUEST(sub_821E1AE0)  // File_Read(handle, buffer, size)
SF3_GUEST(sub_821E1BF0)  // File_GetSize(handle)
SF3_GUEST(sub_8220A910)  // memcpy
SF3_GUEST(sub_82209E00)  // sprintf
SF3_GUEST(sub_82209D60)  // memset
SF3_GUEST(sub_8220AE40)  // qsort(base, count, size, compare)
SF3_GUEST(sub_8220BCC8)  // operator_delete_array
SF3_GUEST(sub_820C8F70)  // CharTable_Count(text table): the number of status records
SF3_GUEST(sub_820C8FA8)  // CharTable_First(text table): the status records (0xB8 bytes each)
SF3_GUEST(sub_8215BBB0)  // MSOrganize_BuildPresetList(list, &head, &tail)
SF3_GUEST(sub_8215BDE0)  // MSOrganize_IsListed(list, id)
SF3_GUEST(sub_824161E0)  // (one-load getter of +0x48): MarshalingStage's +0x48
SF3_GUEST(sub_820C6300)  // (resource manager, archive): sets the archive it loads from
SF3_GUEST(sub_820C9A28)  // CharTable_GetData(text table, character id): its model and motion ids
SF3_GUEST(sub_820D7508)  // (battle object, motion set): sets the body's motions
SF3_GUEST(sub_820D7560)  // (battle object, character id): sets it up for the character
SF3_GUEST(sub_82120C58)  // (battle model +0x50, motion set): the third part's motions
SF3_GUEST(sub_82120C80)  // (battle model +0x50, motion set): the second part's motions
SF3_GUEST(sub_82122FD8)  // (motion set): prepares it
SF3_GUEST(sub_82123350)  // SkillSlots_Add(motion sets [GM+8], animation, model): a motion set
SF3_GUEST(sub_821218A8)  // (battle model +0x50, 1, f1 time): starts it
SF3_GUEST(sub_8217A7B8)  // (loader, 2): the archive of models
SF3_GUEST(sub_820CA628)  // (starts the game's background loading)
SF3_GUEST(sub_82159378)  // LogoStage_ApplySoundOptions(stage)
SF3_GUEST(sub_82159520)  // BackgroundLoader_Create(): [825E17F8]
SF3_GUEST(sub_82174418)  // AppFlow_SetNextStage(flow, stage)
SF3_GUEST(sub_8217A780)  // (loader): whether its work is done
SF3_GUEST(sub_8217C928)  // Sf3Movie_PlayMemory(movie, data, size, 0)
SF3_GUEST(sub_8217CAF8)  // Sf3MoviePtr_Close(movie)
SF3_GUEST(sub_8217CB28)  // Sf3MoviePtr_IsOpen(movie)
SF3_GUEST(sub_8217CC08)  // Sf3Media_LoadMovie(movie, name, 0): MOVIE\<name>.wmv
SF3_GUEST(sub_8217E238)  // (input: whether a button was pressed to skip)
SF3_GUEST(sub_820DCC40)  // IconManager_SetCharList(manager, ids, count)
SF3_GUEST(sub_820DD098)  // IconManager_LoadAll(manager)
SF3_GUEST(sub_8215AD38)  // TSTitle_SetupUI(title)
SF3_GUEST(sub_82173D78)  // (loads the menu sound cues 5020000..)
SF3_GUEST(sub_82179A48)  // LoadingScreen_Start(renderer): the render thread draws the loading screen
SF3_GUEST(sub_82179AD8)  // LoadingScreen_Stop(renderer)
SF3_GUEST(sub_8217D098)  // Sf3Audio_LoadSfxWav(audio)
SF3_GUEST(sub_8217D410)  // Sf3Audio_PlayBgmWma(audio, name)
SF3_GUEST(sub_82129128)  // PlacedActors_Load (actors, file)
SF3_GUEST(sub_82173CA0)  // (file name: id, extension)
SF3_GUEST(sub_82173CF8)  // (scene file name: id, extension)
SF3_GUEST(sub_82173C48)  // (scene file prepare)
SF3_GUEST(sub_820FC2F8)  // SceneManager_LoadScn (stage scene, file)
SF3_GUEST(sub_8217AC00)  // Loader_LoadArchive (loader, path)
SF3_GUEST(sub_8217A6B0)  // Loader_Release (loader, archive)
SF3_GUEST(sub_82128F28)  // Actors_CollectShown (actors, count, out)
SF3_GUEST(sub_82128EC8)  // Actors_CountRecruits (actors)
SF3_GUEST(sub_8217CF60)  // (audio, name): loads a sound
SF3_GUEST(sub_820C8BA0)  // (database, 5)
SF3_GUEST(sub_82131718)  // MissionManager_CurrentCampaignId
SF3_GUEST(sub_8215EC30)  // MSTopMenu_Load
SF3_GUEST(sub_8215DCB8)  // MSSceneManager_LoadParty
SF3_GUEST(sub_821F5E80)  // UIManager_LoadModule(ui, name): name.Mod
SF3_GUEST(sub_820C70E0)  // Input_IsPressed(input, button, 0)
SF3_GUEST(sub_820CA650)  // Progress_Reset(keep records)
SF3_GUEST(sub_820CA7B8)  // (new game: sets up the progress block)
SF3_GUEST(sub_8212F340)  // MenuCursor_Update(cursor, f1 dt)
SF3_GUEST(sub_82159DC0)  // TSMainMenu_SetupUI(menu)
SF3_GUEST(sub_8215AE40)  // TSTitle_RestartFromMenu(title)
SF3_GUEST(sub_82163BB8)  // OptionMenu_Init(menu, caller)
SF3_GUEST(sub_821682B8)  // SLCheckDevice_Start(node, 2, 1): looks for a save to load
SF3_GUEST(sub_821752C0)  // StateNode_JumpTo(node, child)
SF3_GUEST(sub_821752D0)  // StateMachine_Update(node, f1 dt)
SF3_GUEST(sub_8217D238)  // Sf3Audio_PlayCue(audio, cue, 0, 0)
SF3_GUEST(sub_8217D5D8)  // (audio): stops the music
SF3_GUEST(sub_8217E320)  // (storage: XShowDeviceSelectorUI(manager, user, content type, flags))
SF3_GUEST(sub_8217E3A0)  // (storage: XContentGetDeviceState(manager): nonzero once a device is ready)
SF3_GUEST(sub_8217FE78)  // Storage_MessageBoxResult(manager): -1 while it shows, else the button
SF3_GUEST(sub_821FE328)  // UINode_SetImage(node, image, highlighted)
SF3_GUEST(sub_8215A528)  // TSMainMenu_Reset(menu)
SF3_GUEST(sub_8217D828)  // Sf3Audio_SetBgmVolume(audio, volume)
SF3_GUEST(sub_8217E1D8)  // Input_FindStartPad(): the pad whose Start is down, or -1
SF3_GUEST(sub_8217F7B0)  // Storage_ShowSignin(manager, panes, online only)
SF3_GUEST(sub_8217FDD8)  // Storage_ShowMessageBox(manager, user, title, text, buttons, texts, focus, flags)
SF3_GUEST(sub_8217FE98)  // (storage: starts reading the profile (manager, user, 0)): 0 when done at once
SF3_GUEST(sub_821802B0)  // (storage: a profile setting (manager, id, &setting))
SF3_GUEST(sub_82178340)  // (GM+0x108, user): the controller of that user
SF3_GUEST(sub_820C9770)  // Text_Get(text table, id): a wide string
SF3_GUEST(sub_820DE2B0)  // UIHelpBar_Draw(bar, {button, text} pairs, count)
SF3_GUEST(sub_821F5B20)  // UIScene_FindLayer(ui, name)
SF3_GUEST(sub_821F64F0)  // UILayer_FindChild(layer, name): the page
SF3_GUEST(sub_821F6FF8)  // (UI animation set, r5 name, f1 time): starts the named animation
SF3_GUEST(sub_821F7720)  // (UI animation set, loop, name): sets the named animation's looping
SF3_GUEST(sub_820C8758)  // swprintf(out, format, ...)
SF3_GUEST(sub_820C9368)  // CharTable_Name(text table, character id)
SF3_GUEST(sub_820C93F8)  // CharTable_ClassName(text table, class)
SF3_GUEST(sub_820D1A40)  // CharStatus_CharId(status)
SF3_GUEST(sub_820D1AA0)  // CharStatus_Class(status)
SF3_GUEST(sub_820D2AA0)  // CharStatus_MaxHp(status)
SF3_GUEST(sub_820D2B10)  // CharStatus_MaxSp(status)
SF3_GUEST(sub_821788B8)  // (text draw: r3 drawer, r6 text, r7, r8 colour, f1 x, f2 y, f3-f8 scale, size, depth)
SF3_GUEST(sub_821F5A70)  // UILayer_FindNode(ui, layer, page, node name)
SF3_GUEST(sub_8212F5D0)  // ScrollList_Fraction(list): f1, the scroll position 0..1
SF3_GUEST(sub_8212F618)  // ScrollList_Input(list, f1 dt): how it moved, 0x7FFFFFFF when it did not
SF3_GUEST(sub_8215BD78)  // MSOrganize_CommitParty(list)
SF3_GUEST(sub_8215BE30)  // MSOrganize_SelectNode(list, node): 0 when it cannot be selected
SF3_GUEST(sub_8215CC20)  // MSOrganize_DeselectNode(list, node)
SF3_GUEST(sub_821602C8)  // ArrowSystem_Update(arrow, f1 dt)
SF3_GUEST(sub_82170440)  // WSCharDetail_Init(detail, 2, character id, 0, 1)
SF3_GUEST(sub_821F66C8)  // (UI animation set, 3): plays its animation; a handle
SF3_GUEST(sub_820EB138)  // ArrowSystem_Draw(arrow)
SF3_GUEST(sub_82179048)  // (rectangle draw: r3 drawer, r8 and r9 its two colours, f1 x, f2 y, f3 w, f4 h)
SF3_GUEST(sub_821FE0D8)  // UINode_GetRootAndDispatch(node): draws it
SF3_GUEST(sub_82202190)  // UILayer_DrawBackground(layer): its picture (+0x26C), if any
SF3_GUEST(sub_820D76E8)  // MsgBox_SetSelected(box, index)
SF3_GUEST(sub_820D8D38)  // MsgBoxManager_OpenV(manager, choices, texts, callback, owner, title): the box
SF3_GUEST(sub_82136F48)  // WSArrange_Open(arrange, 1, mode)
SF3_GUEST(sub_821465C0)  // WSEquipList_Open(list, 1)
SF3_GUEST(sub_8215BA28)  // MSTopMenu_ShowSortieConfirm(menu)
SF3_GUEST(sub_8215C468)  // MSOrganize_SetupUI(list)
SF3_GUEST(sub_8215EE80)  // MSTopMenu_StartRetreat(menu)
SF3_GUEST(sub_82160168)  // (arrow): takes its present place as the start of a glide
SF3_GUEST(sub_82160180)  // ArrowSystem_SetMoveSpeed(arrow, f1)
SF3_GUEST(sub_82160190)  // ArrowSystem_MoveTo(arrow, f1 x, f2 y, f3 time)
SF3_GUEST(sub_82160208)  // ArrowSystem_UpdateMove(arrow, f1 dt): nonzero while gliding
SF3_GUEST(sub_82162AC0)  // MissionDetail_Init(detail, 2, mission)
SF3_GUEST(sub_82163C50)  // OptionMenu_BuildLayout(menu)
SF3_GUEST(sub_8252E7A8)  // (one-load getter of +0x10): MarshalingStage's preset member count
#undef SF3_GUEST

namespace {

constexpr uint32_t kTiZeroF = 0x82000CDC;  // 0.0f
constexpr uint32_t kTiOneF = 0x82000CEC;   // 1.0f
constexpr uint32_t kTiAllocator = 0x825C8DB0;  // {alloc(size, flags, file, line) 821DFC08, free(p) 821DFD30}
constexpr uint32_t kTiFreeFn = kTiAllocator + 4;

// Calls a function through a pointer read from guest memory (like mtctr / bctrl).
template <typename... A>
uint64_t TiCallPointer(PPCContext& ctx, u8* base, uint32_t target, A... args) {
  ctx.ctr.u64 = target;
  return CallG(ctx, base, target, rex::ppc::ResolveFunction(target), args...);
}

// ================================================================================================
// Shared: building a scene node with its children
// ================================================================================================

// A node constructor: the StateNode base, the class's vtable, then each child singleton created
// (their X_Create, in order, results kept on the stack at +0x50), the child vector (+0x18) reserved
// for them, +0x24 = 0 and the children added. Returns the node.
void TiConstructNode(PPCContext& ctx, u8* base, uint32_t frame_size, uint32_t vtable,
                     std::initializer_list<std::pair<uint32_t, GuestFn>> creators) {
  const uint32_t node = ctx.r3.u32;
  Frame frame(ctx, base, frame_size);
  G(821753D8, node);
  Store32(base, node, vtable);
  uint32_t at = frame.At(0x50);
  for (const auto& [address, fn] : creators) {
    Store32(base, at, uint32_t(CallG(ctx, base, address, fn)));
    at += 4;
  }
  const uint32_t n = uint32_t(creators.size());
  G(820FC558, node + 0x18, n);
  Store32(base, node + 0x24, 0);
  for (uint32_t i = 0; i < n; ++i) G(821753A0, node, Load32(base, frame.At(0x50 + 4 * i)));
  Ret(ctx, node);
}

// TSMainMenu_Constructor: the title menu, with the storage check and the option screen as children.
void Native_TSMainMenu_Constructor(PPCContext& ctx, u8* base) {
  TiConstructNode(ctx, base, 0x80, 0x82005A98, {{0x82168A88, sub_82168A88}, {0x82163B28, sub_82163B28}});
}
// TSTitle_Constructor: the title flow, with the menu and the New Game opening event [825E2180].
void Native_TSTitle_Constructor(PPCContext& ctx, u8* base) {
  TiConstructNode(ctx, base, 0x80, 0x82005B10, {{0x8215A6B8, sub_8215A6B8}, {0x821587A8, sub_821587A8}});
}
// MSTopMenu_Constructor: party select's top menu and its eight screens: the party list, the
// mission detail, the formation, the storage check, the options, Back Out, the character detail
// and the battle's opening event [825E2188].
void Native_MSTopMenu_Constructor(PPCContext& ctx, u8* base) {
  TiConstructNode(ctx, base, 0x90, 0x82005CDC,
                  {{0x8215C190, sub_8215C190}, {0x82163280, sub_82163280}, {0x82137930, sub_82137930},
                   {0x82168A88, sub_82168A88}, {0x82163B28, sub_82163B28}, {0x8215D458, sub_8215D458},
                   {0x8216DB10, sub_8216DB10}, {0x82158A88, sub_82158A88}});
}

// ================================================================================================
// LogoStage (0x38 bytes, [825E2198]): +8 state, +0xC next state, +0x10 time in the state, +0x14
// the background loader is done, +0x18 + 8i {buffer, size} of the four logo movies in memory.
// ================================================================================================

// LogoStage_Constructor: the stage base, state 0 with state 1 next, the timer at 0 and no movies.
void Native_LogoStage_Constructor(PPCContext& ctx, u8* base) {
  const uint32_t stage = ctx.r3.u32;
  Frame frame(ctx, base, 0x60);
  G(820E02C8, stage);
  Store32(base, stage + 0x8, 0);
  Store32(base, stage + 0x0, 0x82005974);
  Store32(base, stage + 0x10, Load32(base, kTiZeroF));
  Store32(base, stage + 0xC, 1);
  Store32(base, stage + 0x14, 0);
  for (uint32_t i = 0; i < 4; ++i) {
    Store32(base, stage + 0x18 + 8 * i, 0);
    Store32(base, stage + 0x1C + 8 * i, 0);
  }
  Ret(ctx, stage);
}

// LogoStage_DestructorBody: frees the four movie buffers through the game allocator (without
// clearing the pointers), then the stage base.
void Native_LogoStage_DestructorBody(PPCContext& ctx, u8* base) {
  const uint32_t stage = ctx.r3.u32;
  Frame frame(ctx, base, 0x80);
  Store32(base, stage, 0x82005974);
  for (uint32_t i = 0; i < 4; ++i) {
    const uint32_t buffer = Load32(base, stage + 0x18 + 8 * i);
    if (buffer != 0) TiCallPointer(ctx, base, Load32(base, kTiFreeFn), buffer);
  }
  G(820E02E0, stage);
}

// ================================================================================================
// MarshalingStage (0x54 bytes, [825E21A8]): +0x10 preset member count, +0x14 their ids, +0x2C
// chosen member count, +0x30 their ids (six in all).
// ================================================================================================

// MarshalingStage_GetMember(stage, i): the preset members first, then the chosen ones; 0 past the end.
void Native_MarshalingStage_GetMember(PPCContext& ctx, u8* base) {
  const uint32_t stage = ctx.r3.u32;
  const int32_t i = S32(ctx.r4.u32);
  if (i < 0) return void(Ret(ctx, 0));
  const int32_t preset = S32(Load32(base, stage + 0x10));
  if (i < preset) return void(Ret(ctx, Load32(base, stage + 0x14 + 4 * i)));
  if (i < S32(Load32(base, stage + 0x2C)) + preset) return void(Ret(ctx, Load32(base, stage + 0x30 + 4 * (i - preset))));
  Ret(ctx, 0);
}

// ================================================================================================
// MSOrganize (0xAC bytes, [825E21B0]), the party list: +0x14 the cursor row, +0x34 rows, +0x38
// preset members (listed first), +0x3C the list head, +0x40 selected count, +0x44 the first
// selectable node, +0x48 unselected count, +0x4C the first unselected node.
// ================================================================================================

// MSOrganize_CompareByOrder: qsort comparator of the 12-byte sort records {id, status, order}:
// 1 when a's order (+8) is smaller, -1 when larger; equal orders go by address (1, 0, -1).
void Native_MSOrganize_CompareByOrder(PPCContext& ctx, u8* base) {
  const uint32_t a = ctx.r3.u32, b = ctx.r4.u32;
  const int32_t oa = S32(Load32(base, a + 8)), ob = S32(Load32(base, b + 8));
  if (oa < ob) return void(Ret(ctx, 1));
  if (oa != ob) return void(Ret(ctx, uint32_t(-1)));
  if (a < b) return void(Ret(ctx, 1));
  Ret(ctx, a == b ? 0 : uint32_t(-1));
}

// MSOrganize_IsListed(list, id): whether the id is among the preset and selected members (the
// first +0x38 + +0x40 nodes).
void Native_MSOrganize_IsListed(PPCContext& ctx, u8* base) {
  const uint32_t list = ctx.r3.u32, id = ctx.r4.u32;
  const int32_t n = S32(Load32(base, list + 0x40)) + S32(Load32(base, list + 0x38));
  uint32_t node = Load32(base, list + 0x3C);
  for (int32_t i = 0; i < n; ++i) {
    if (node == 0) continue;  // (the original keeps counting without moving)
    if (Load32(base, node) == id) return void(Ret(ctx, 1));
    node = Load32(base, node + 0x14);
  }
  Ret(ctx, 0);
}

// MSOrganize_DestructorBody: frees every list node, then the node base.
void Native_MSOrganize_DestructorBody(PPCContext& ctx, u8* base) {
  const uint32_t list = ctx.r3.u32;
  Frame frame(ctx, base, 0x70);
  uint32_t node = Load32(base, list + 0x3C);
  Store32(base, list, 0x82005BA0);
  while (node != 0) {
    const uint32_t next = Load32(base, node + 0x14);
    G(821E88B8, node);
    node = next;
  }
  G(82175188, list);
}

// MSOrganize_CommitParty (the party list's "done" button): the selected members become the stage's
// chosen members, and the top menu goes back to its menu (phase 1).
void Native_MSOrganize_CommitParty(PPCContext& ctx, u8* base) {
  const uint32_t list = ctx.r3.u32;
  Frame frame(ctx, base, 0x80);
  G(8215B1E8, uint32_t(G(8215B8E0)));
  uint32_t node = Load32(base, list + 0x44);
  for (int32_t i = 0; i < S32(Load32(base, list + 0x40)); ++i) {
    const uint32_t id = Load32(base, node);
    G(8215B1F8, uint32_t(G(8215B8E0)), id);
    node = Load32(base, node + 0x14);
  }
  G(8215EC70, uint32_t(G(8215F888)), 1);
}

// The y of a list row: float(row) * the row height (82005BB8) + the top (fmadds).
double TiRowY(const u8* base, int32_t row, uint32_t top_field_address) {
  const double r = double(float(double(row)));
  return double(float(std::fma(r, double(LoadF32(base, 0x82005BB8)), double(LoadF32(base, top_field_address)))));
}
// The node at the cursor row (+0x14), counted from the list head (+0x3C).
uint32_t TiNodeAtCursor(const u8* base, uint32_t list) {
  uint32_t node = Load32(base, list + 0x3C);
  for (int32_t n = S32(Load32(base, list + 0x14)); n > 0; --n) node = Load32(base, node + 0x14);
  return node;
}
// The cursor arrow (+0x8C) at x +0x90 and the row on screen (+0x28) below +0x94.
void TiPlaceListArrow(PPCContext& ctx, u8* base, uint32_t list) {
  ctx.r3.u64 = Load32(base, list + 0x8C);
  ctx.f1.f64 = LoadF32(base, list + 0x90);
  ctx.f2.f64 = TiRowY(base, S32(Load32(base, list + 0x28)), list + 0x94);
  CallSet(ctx, base, 0x821600F0, sub_821600F0, kR3, kF1 | kF2);
}

// MSOrganize_UpdateFace: shows the face of the character at the cursor in the portrait (+0x9C) and
// moves the "CurFace" frame (in the animation set +0x98) to the cursor row (x +0xA4, top +0xA8).
void Native_MSOrganize_UpdateFace(PPCContext& ctx, u8* base) {
  const uint32_t list = ctx.r3.u32;
  Frame frame(ctx, base, 0x4C0);
  const uint32_t binding = frame.At(0x60);
  constexpr uint32_t kCurFace = 0x82004F94;  // "CurFace"
  G(821FDF08, binding);
  const uint32_t node = TiNodeAtCursor(base, list);
  G(820DCF08, Load32(base, GM(ctx, base) + 0x114), 0, Load32(base, node), binding, 0);
  G(821FE270, Load32(base, list + 0x9C), binding);
  ctx.r3.u64 = Load32(base, list + 0x98);
  ctx.r6.u64 = kCurFace;
  ctx.f1.f64 = LoadF32(base, list + 0xA4);
  ctx.f2.f64 = TiRowY(base, S32(Load32(base, list + 0x28)), list + 0xA8);
  CallSet(ctx, base, 0x821F70A0, sub_821F70A0, kR3 | kR6, kF1 | kF2);
  ctx.r3.u64 = Load32(base, list + 0x98);
  ctx.r5.u64 = kCurFace;
  ctx.r6.u64 = 0;
  ctx.f1.f64 = LoadF32(base, kTiZeroF);
  CallSet(ctx, base, 0x821F7150, sub_821F7150, kR3 | kR5 | kR6, kF1);
  G(821FDB18, binding);
}

// MSOrganize_PrevChar / NextChar (the character detail's up and down): the cursor one row up or
// down without wrapping, the face and the arrow follow; returns the character id at the cursor.
void TiMoveCharCursor(PPCContext& ctx, u8* base, bool down) {
  const uint32_t list = ctx.r3.u32;
  Frame frame(ctx, base, 0x70);
  if (down)
    G(8212F4E0, list + 0x10, 1);
  else
    G(8212F558, list + 0x10, 1);
  G(8215BEF0, list);
  TiPlaceListArrow(ctx, base, list);
  Ret(ctx, Load32(base, TiNodeAtCursor(base, list)));
}
void Native_MSOrganize_PrevChar(PPCContext& ctx, u8* base) { TiMoveCharCursor(ctx, base, false); }
void Native_MSOrganize_NextChar(PPCContext& ctx, u8* base) { TiMoveCharCursor(ctx, base, true); }

// MSOrganize_ReturnFromDetail: back from the character detail, the cursor goes to the first
// unselected row (preset + selected, at most the last row); face and arrow follow, and the list
// becomes its parent's next screen again.
void Native_MSOrganize_ReturnFromDetail(PPCContext& ctx, u8* base) {
  const uint32_t list = ctx.r3.u32;
  Frame frame(ctx, base, 0x70);
  const int32_t last = S32(Load32(base, list + 0x34)) - 1;
  int32_t row = S32(Load32(base, list + 0x40)) + S32(Load32(base, list + 0x38));
  if (!(row < last)) row = last;
  G(8212F4A0, list + 0x10, Load32(base, list + 0x18), uint32_t(row), Load32(base, list + 0x20), 0);
  G(8215BEF0, list);
  TiPlaceListArrow(ctx, base, list);
  G(82175198, list, list);
}

// ================================================================================================
// MSSceneManager (0x1610 bytes, [825E2140]): the party's 3D models behind the menu. +0x1444 and
// +0x1448 scene objects, +0x15D0 how many are shown, +0x15D4 their character ids, +0x15EC six
// battle objects, +0x1604 visible.
// ================================================================================================

constexpr uint32_t kTiDevice = 0x825E86D8;  // the D3D device
constexpr uint32_t kTiSceneManager = 0x825E2140;

// MSSceneManager_DestructorBody: frees +0x1448, releases +0x1444 (its slot 0x18), unloads and frees
// the six battle objects, then the base class (vtable 82005C78) clears the singleton.
void Native_MSSceneManager_DestructorBody(PPCContext& ctx, u8* base) {
  const uint32_t mgr = ctx.r3.u32;
  Frame frame(ctx, base, 0x80);
  Store32(base, mgr, 0x82005C7C);
  G(821E0CB0, Load32(base, mgr + 0x1448));
  Store32(base, mgr + 0x1448, 0);
  if (const uint32_t object = Load32(base, mgr + 0x1444); object != 0) {
    CallVirtual(ctx, base, object, 0x18);
    Store32(base, mgr + 0x1444, 0);
  }
  for (uint32_t i = 0; i < 6; ++i) {
    const uint32_t slot = mgr + 0x15EC + 4 * i;
    G(8215D648, mgr, Load32(base, slot));
    TiCallPointer(ctx, base, Load32(base, kTiFreeFn), Load32(base, slot));
  }
  Store32(base, mgr + 0x15D0, 0);
  Store32(base, mgr, 0x82005C78);
  Store32(base, kTiSceneManager, 0);
  G(820FBDE8, mgr + 0x10);
}
void W_MSSceneManager_DestructorBody(std::vector<Range>& w, const PPCContext& c, const u8*) {
  w.push_back({c.r3.u32, 4});
  w.push_back({c.r3.u32 + 0x1444, 8});
  w.push_back({c.r3.u32 + 0x15D0, 4});
  w.push_back({kTiSceneManager, 4});
}

// MSSceneManager_Draw: when visible, depth on, alpha blending, and each shown battle object whose
// model is loaded (+0x48) is drawn. Returns whether it drew.
void Native_MSSceneManager_Draw(PPCContext& ctx, u8* base) {
  const uint32_t mgr = ctx.r3.u32;
  Frame frame(ctx, base, 0x70);
  if (Load32(base, mgr + 0x1604) == 0) return void(Ret(ctx, 0));
  G(82187588, Load32(base, kTiDevice), 1);
  G(821875C8, Load32(base, kTiDevice), 1);
  G(82187018, Load32(base, kTiDevice), 6);
  G(821870A8, Load32(base, kTiDevice), 7);
  if (S32(Load32(base, mgr + 0x15D0)) > 0) {
    int32_t i = 0;
    do {
      const uint32_t object = Load32(base, mgr + 0x15EC + 4 * i);
      if (Load32(base, object + 0x48) != 0) G(82121320, object + 0x50, 0);
      ++i;
    } while (i < S32(Load32(base, mgr + 0x15D0)));
  }
  Ret(ctx, 1);
}

// MSSceneManager_LoadParty: loads the models of the stage's chosen members into the battle
// objects, keeping their ids. Returns 1.
void Native_MSSceneManager_LoadParty(PPCContext& ctx, u8* base) {
  const uint32_t mgr = ctx.r3.u32;
  Frame frame(ctx, base, 0x80);
  const uint32_t stage = Load32(base, 0x825E21A8);
  const int32_t n = S32(uint32_t(G(820D3F80, stage)));
  Store32(base, mgr + 0x15D0, uint32_t(n));
  if (n > 0) {
    int32_t i = 0;
    do {
      const uint32_t id = uint32_t(G(8215B228, stage, uint32_t(i)));
      const uint32_t object = Load32(base, mgr + 0x15EC + 4 * i);
      Store32(base, mgr + 0x15D4 + 4 * i, id);
      G(8215D998, mgr, object, id);
      ++i;
    } while (i < S32(Load32(base, mgr + 0x15D0)));
  }
  Ret(ctx, 1);
}
void W_MSSceneManager_LoadParty(std::vector<Range>& w, const PPCContext& c, const u8*) {
  w.push_back({c.r3.u32 + 0x15D0, 0x1C});
}

// MSOrganize_DeselectNode(list, node) (B on the party list): the node leaves the selected run and
// goes back to its sorted place: after the nearest node before it in sorted order (+0xC) that is
// not selected, or, when there is none, after the last selected node (and it becomes the first
// unselected one, +0x4C). Returns 1.
void Native_MSOrganize_DeselectNode(PPCContext& ctx, u8* base) {
  const uint32_t list = ctx.r3.u32, node = ctx.r4.u32;
  auto next = [&](uint32_t n) { return Load32(base, n + 0x14); };
  uint32_t after = Load32(base, node + 0xC);
  while (after != 0 && Load32(base, after + 8) != 0) after = Load32(base, after + 0xC);
  bool move = true;
  if (after == 0) {
    const int32_t selected = S32(Load32(base, list + 0x40));
    auto last_selected = [&] {
      uint32_t n = Load32(base, list + 0x44);
      for (int32_t i = 1; i < selected; ++i) n = next(n);
      return n;
    };
    if (last_selected() == node) {
      Store32(base, list + 0x4C, node);  // it is already in place
      move = false;
    } else {
      after = last_selected();
      Store32(base, list + 0x4C, node);
    }
  }
  if (move) {
    // Unlink it (fixing the head and the first selectable node) ...
    if (Load32(base, list + 0x3C) == node) Store32(base, list + 0x3C, next(node));
    if (Load32(base, list + 0x44) == node) Store32(base, list + 0x44, next(node));
    if (const uint32_t prev = Load32(base, node + 0x10); prev != 0) Store32(base, prev + 0x14, next(node));
    if (const uint32_t n = next(node); n != 0) Store32(base, n + 0x10, Load32(base, node + 0x10));
    // ... and link it in after `after`.
    const uint32_t follower = next(after);
    Store32(base, node + 0x10, after);
    Store32(base, node + 0x14, follower);
    if (const uint32_t n = next(after); n != 0) Store32(base, n + 0x10, node);
    Store32(base, after + 0x14, node);
  }
  Store32(base, node + 8, 0);
  Store32(base, list + 0x48, Load32(base, list + 0x48) + 1);
  Store32(base, list + 0x40, Load32(base, list + 0x40) - 1);
  Ret(ctx, 1);
}
// The list's fields +0x3C..+0x4F and every node of the list (at most 64).
void W_TiPartyList(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  const uint32_t list = c.r3.u32;
  w.push_back({list + 0x3C, 0x14});
  uint32_t node = Load32(base, list + 0x3C);
  for (int i = 0; i < 64 && node >= 0x10000 && node < 0xF0000000u; ++i, node = Load32(base, node + 0x14))
    w.push_back({node, 0x18});
}

// ================================================================================================
// MSTopMenu (0x158 bytes, [825E21B8]): +0x2C its cursor (+0x30 the item: 0 Party Select,
// 1 Mission Info, 2 Equip, 3 Data, 4 Back Out, 5 Sortie), +0x3C phase, +0x40 next phase,
// +0x44 Back Out allowed, +0xC8 the open message box, +0xD4 the arrow, +0xD8 the arrow is on a
// submenu, +0x11C.. the arrow's positions.
// ================================================================================================

constexpr uint32_t kTiWipe = 0x825E1FB8;  // the screen wipe
constexpr uint32_t kTiStage = 0x825E21A8;  // MarshalingStage

// MSTopMenu_OnSortieConfirm(box, -, menu): the answer to "Sortie?". Yes: the chosen members are
// recorded as the party for the battle, the box closes and the battle's opening event [825E2188]
// takes over (next phase 2). No: the box closes and the menu comes back.
void Native_MSTopMenu_OnSortieConfirm(PPCContext& ctx, u8* base) {
  const uint32_t box = ctx.r3.u32, menu = ctx.r5.u32;
  Frame frame(ctx, base, 0x80);
  if (G(820D8318, box) != 0) {
    G(820C8A98, Load32(base, GM(ctx, base) + 0xC0));
    if (S32(uint32_t(G(820D3F80, Load32(base, kTiStage)))) > 0) {
      int32_t i = 0;
      do {
        const uint32_t stage = Load32(base, kTiStage);
        const uint32_t texts = Load32(base, GM(ctx, base) + 0xC0);
        G(820C8A60, texts, uint32_t(G(8215B228, stage, uint32_t(i))));
        ++i;
      } while (i < S32(uint32_t(G(820D3F80, Load32(base, kTiStage)))));
    }
    G(820D8E58, Load32(base, GM(ctx, base) + 0xF8), 0);
    Store32(base, menu + 0x14, Load32(base, 0x825E2188));
    G(821751F0, menu);
    Store32(base, menu + 0x40, 2);
  } else {
    G(820D8E58, Load32(base, GM(ctx, base) + 0xF8), 0);
    Store32(base, menu + 0xC8, 0);
    G(8215EC70, menu, 1);
  }
}
void W_MSTopMenu_OnSortieConfirm(std::vector<Range>& w, const PPCContext& c, const u8*) {
  w.push_back({c.r5.u32 + 0x14, 4});
  w.push_back({c.r5.u32 + 0x40, 4});
  w.push_back({c.r5.u32 + 0xC8, 4});
}

// The arrow (+0xD4) restarted (time 0) and put at x, at `row` times `step` below `top`.
void TiMenuArrow(PPCContext& ctx, u8* base, uint32_t menu, uint32_t x, uint32_t row, uint32_t step, uint32_t top,
                 bool row_first) {
  ctx.r3.u64 = Load32(base, menu + 0xD4);
  ctx.f1.f64 = LoadF32(base, kTiZeroF);
  CallSet(ctx, base, 0x821602B8, sub_821602B8, kR3, kF1);
  const double r = double(float(double(S32(Load32(base, menu + row)))));
  const double k = LoadF32(base, menu + step), t = LoadF32(base, menu + top);
  // (fmadds: row * step + top; the operands' order differs between the callers, the value does not)
  ctx.f2.f64 = double(float(row_first ? std::fma(r, k, t) : std::fma(k, r, t)));
  ctx.f1.f64 = LoadF32(base, menu + x);
  ctx.r3.u64 = Load32(base, menu + 0xD4);
  CallSet(ctx, base, 0x821600F0, sub_821600F0, kR3, kF1 | kF2);
}

// MSTopMenu_SetPhase(menu, phase): coming back to the menu (or into a submenu). A wipe when it
// leaves a child screen other than the party list; from the party list the stage's +0x50 is
// cleared and the phase taken at once. The 3D party shows again. The arrow goes to the submenu's
// row (phase 4: row +0xFC, phase 7: row +0x148) or, except from the party list, to the menu's row.
void Native_MSTopMenu_SetPhase(PPCContext& ctx, u8* base) {
  const uint32_t menu = ctx.r3.u32, phase = ctx.r4.u32;
  Frame frame(ctx, base, 0x70);
  if (Load32(base, menu + 0x3C) == 3 && Load32(base, menu + 0x30) != 1) G(820DD580, Load32(base, kTiWipe), 8);
  if (Load32(base, menu + 0x30) == 1) {
    Store32(base, Load32(base, kTiStage) + 0x50, 0);
    Store32(base, menu + 0x3C, phase);
  }
  Store32(base, Load32(base, kTiSceneManager) + 0x1604, 1);
  Store32(base, menu + 0x40, phase);
  if (phase == 4) {
    Store32(base, menu + 0xD8, 1);
    TiMenuArrow(ctx, base, menu, 0x124, 0xFC, 0x118, 0x128, true);
  } else if (phase == 7) {
    Store32(base, menu + 0xD8, 1);
    TiMenuArrow(ctx, base, menu, 0x124, 0x148, 0x118, 0x128, true);
  } else {
    Store32(base, menu + 0xD8, 0);
    if (Load32(base, menu + 0x30) == 1) return;
    TiMenuArrow(ctx, base, menu, 0x11C, 0x30, 0x12C, 0x120, false);
  }
}
void W_MSTopMenu_SetPhase(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  w.push_back({c.r3.u32 + 0x3C, 8});
  w.push_back({c.r3.u32 + 0xD8, 4});
  w.push_back({Load32(base, kTiStage) + 0x50, 4});
  w.push_back({Load32(base, kTiSceneManager) + 0x1604, 4});
}

// ================================================================================================
// TSMainMenu (0x64 bytes, [825E21A0]), the title menu: +0x40 its cursor (+0x44 the item: 0 New
// Game, 1 Continue, 2 Option), +0x50 the blink alpha, +0x54 the blink speed, +0x58 the idle timer,
// +0x5C phase, +0x60 next phase.
// ================================================================================================

constexpr uint32_t kTiStorage = 0x825E2838;  // the storage manager (sign-in, content, devices)

// TSMainMenu_Reset: blink and timers reset, phase 0 with the menu (1) next. Unless the user's
// content was already looked at, it checks for a save; with none it looks for a usable storage
// device (1..19) and, finding none, shows the "no storage device" message (next phase 4). The
// cursor starts on Continue when SLCheckDevice says there is a save.
void Native_TSMainMenu_Reset(PPCContext& ctx, u8* base) {
  const uint32_t menu = ctx.r3.u32;
  Frame frame(ctx, base, 0x70);
  Store32(base, menu + 0x50, Load32(base, 0x820017B8));
  Store32(base, menu + 0x5C, 0);
  Store32(base, menu + 0x54, Load32(base, kTiOneF));
  Store32(base, menu + 0x60, 1);
  Store32(base, menu + 0x58, Load32(base, kTiZeroF));
  auto storage = [&] { return uint32_t(G(8217E160)); };
  const uint32_t user = Load32(base, storage() + 4);
  Store32(base, storage() + 0x30, 0);
  if (Load32(base, storage() + (user + 0xF) * 4) == 2) G(82181348, Load32(base, GM(ctx, base) + 0x110));
  if (Load32(base, storage() + 0x2C) == 0) {
    const uint32_t u = Load32(base, storage() + 4);
    if (G(8217E3E0, storage(), u) == 0) {
      bool found = false;
      for (uint32_t device = 1; device < 0x14 && !found; ++device) found = S32(uint32_t(G(8217E490, storage(), device, 0x12000))) == 2;
      if (!found) {
        G(82159FB0, menu);
        Store32(base, menu + 0x60, 4);
      }
    }
  }
  const bool has_save = G(82168208, Load32(base, 0x825E2210)) != 0;
  G(8212F320, menu + 0x40, 3, has_save ? 1 : 0);
}
void W_TSMainMenu_Reset(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  w.push_back({c.r3.u32 + 0x50, 0x14});
  w.push_back({Load32(base, kTiStorage) + 0x30, 4});
}

// MSSceneManager_Update(manager, f1 dt): when visible, keeps the six battle objects in step with
// the stage's members: a slot whose member changed gets the new model, placed at its spot
// (+0x1470 + 0x40 i, its matrix at +0x10) and started; slots past the members lose their model
// (id -1). Then the loaded models are animated. Returns whether it ran.
void Native_MSSceneManager_Update(PPCContext& ctx, u8* base) {
  const uint32_t mgr = ctx.r3.u32;
  const double dt = ctx.f1.f64;
  Frame frame(ctx, base, 0xB0);
  if (Load32(base, mgr + 0x1604) == 0) return void(Ret(ctx, 0));
  const uint32_t stage = Load32(base, kTiStage);
  const int32_t n = S32(uint32_t(G(8215B2D0, stage)));
  for (int32_t i = 0; i < 6; ++i) {
    const uint32_t slot = mgr + 0x15EC + 4 * i, id_at = mgr + 0x15D4 + 4 * i;
    const uint32_t spot = mgr + 0x1470 + 0x40 * i;
    if (i < n) {
      const uint32_t id = uint32_t(G(8215B288, stage, uint32_t(i)));
      if (id == Load32(base, id_at)) continue;
      G(8215D648, mgr, Load32(base, slot));
      G(8215D998, mgr, Load32(base, slot), id);
      G(8211CD68, Load32(base, slot), spot + 0x10);
      ctx.r3.u64 = Load32(base, slot);
      ctx.r4.u64 = spot;
      ctx.f1.f64 = LoadF32(base, kTiZeroF);
      CallSet(ctx, base, 0x8211D290, sub_8211D290, kR3 | kR4, kF1);
      Store32(base, id_at, id);
    } else if (i < S32(Load32(base, mgr + 0x15D0))) {
      G(8215D648, mgr, Load32(base, slot));
      Store32(base, id_at, uint32_t(-1));
    }
  }
  Store32(base, mgr + 0x15D0, uint32_t(n));
  for (int32_t i = 0; i < S32(Load32(base, mgr + 0x15D0)); ++i) {
    const uint32_t object = Load32(base, mgr + 0x15EC + 4 * i);
    if (Load32(base, object + 0x48) == 0) continue;
    ctx.r3.u64 = object + 0x50;
    ctx.f1.f64 = dt;
    CallSet(ctx, base, 0x821214E8, sub_821214E8, kR3, kF1);
  }
  Ret(ctx, 1);
}

// LogoStage_LoadMovies: reads the four logo movies (IF, Nippon Ichi... in the order below) whole
// into memory: each path is copied into a zeroed 0x40-byte buffer (sp+0x60 + 0x40 i); a file that
// opens gets its size (+0x1C + 8i) and a buffer from the game allocator (+0x18 + 8i, tagged
// "LogoStage.cpp" line 0x61), is read and closed.
void Native_LogoStage_LoadMovies(PPCContext& ctx, u8* base) {
  const uint32_t stage = ctx.r3.u32;
  Frame frame(ctx, base, 0x190);
  struct Movie { uint32_t path, length; };
  static constexpr Movie kMovies[4] = {
      {0x82005A1C, 0x23},  // "game:\360Resource\MOVIE\..." the IF logo
      {0x820059F8, 0x22},  // ... Nippon Ichi (NLand)
      {0x820059D0, 0x25},  // ... XPEC
      {0x820059A8, 0x26},  // ... Atlus
  };
  constexpr uint32_t kSourceFile = 0x8200598C;  // ".\Stage\Logo\LogoStage.cpp"
  for (uint32_t i = 0; i < 4; ++i) {
    const uint32_t buffer = frame.At(0x60 + 0x40 * i);
    CallPure(ctx, base, 0x8220A910, sub_8220A910, buffer, kMovies[i].path, kMovies[i].length);
    CallPure(ctx, base, 0x82209D60, sub_82209D60, buffer + kMovies[i].length, 0, 0x40 - kMovies[i].length);
  }
  const uint32_t handle = frame.At(0x50);
  for (uint32_t i = 0; i < 4; ++i) {
    if (S32(uint32_t(G(821E18C0, frame.At(0x60 + 0x40 * i), 1, handle, 0, 0))) != 0) continue;
    const uint32_t size = uint32_t(G(821E1BF0, Load32(base, handle)));
    Store32(base, stage + 0x1C + 8 * i, size);
    const uint32_t data = uint32_t(TiCallPointer(ctx, base, Load32(base, kTiAllocator), size, 0, kSourceFile, 0x61));
    Store32(base, stage + 0x18 + 8 * i, data);
    G(821E1AE0, Load32(base, handle), data, Load32(base, stage + 0x1C + 8 * i));
    G(821E19D0, Load32(base, handle));
  }
}
void W_LogoStage_LoadMovies(std::vector<Range>& w, const PPCContext& c, const u8*) { w.push_back({c.r3.u32 + 0x18, 0x20}); }

// MSOrganize_BuildPresetList(list, &head, &tail): the preset members (fixed by the story) as a
// chain of new list nodes, selected, sorted by roster order (records {id, status, order} sorted in
// a temporary array with MSOrganize_CompareByOrder). Returns their count.
void Native_MSOrganize_BuildPresetList(PPCContext& ctx, u8* base) {
  const uint32_t head_at = ctx.r4.u32, tail_at = ctx.r5.u32;
  Frame frame(ctx, base, 0xB0);
  const uint32_t texts = Load32(base, GM(ctx, base) + 0xC0);
  const uint32_t stage = uint32_t(G(8215B8E0));
  const uint32_t n = uint32_t(G(8252E7A8, stage));
  const uint32_t records = uint32_t(G(821DD758, n > 0x15555555u ? 0xFFFFFFFFu : n * 12));
  for (int32_t i = 0; i < S32(n); ++i) {
    const uint32_t record = records + 12 * i;
    const uint32_t id = uint32_t(G(8215B258, stage, uint32_t(i)));
    Store32(base, record, id);
    const uint32_t status = uint32_t(G(820C9028, texts, id));
    Store32(base, record + 4, status);
    Store32(base, record + 8, uint32_t(int32_t(int16_t(G(820D1A60, status)))));
  }
  CallPure(ctx, base, 0x8220AE40, sub_8220AE40, records, n, 12, 0x8215BB70);
  uint32_t last = 0;
  for (int32_t i = 0; i < S32(n); ++i) {
    if (last == 0) {
      const uint32_t node = uint32_t(G(821DD698, 0x18));
      Store32(base, head_at, node);
      Store32(base, node + 0x10, 0);
      Store32(base, Load32(base, head_at) + 0x14, 0);
      Store32(base, Load32(base, head_at) + 0xC, 0);
      last = Load32(base, head_at);
    } else {
      const uint32_t node = uint32_t(G(821DD698, 0x18));
      Store32(base, last + 0x14, node);
      Store32(base, node + 0x10, last);
      Store32(base, Load32(base, last + 0x14) + 0x14, 0);
      Store32(base, Load32(base, last + 0x14) + 0xC, last);
      last = Load32(base, last + 0x14);
    }
    const uint32_t record = records + 12 * i;
    Store32(base, last, Load32(base, record));
    Store32(base, last + 8, 1);
    Store32(base, last + 4, Load32(base, record + 4));
  }
  Store32(base, tail_at, last);
  G(8220BCC8, records);
  Ret(ctx, n);
}
// The two out-pointers. (The nodes and the temporary array are new allocations.)
void W_MSOrganize_BuildPresetList(std::vector<Range>& w, const PPCContext& c, const u8*) {
  w.push_back({c.r4.u32, 4});
  w.push_back({c.r5.u32, 4});
}

// MSOrganize_BuildList: the party list. First the preset members (selected, BuildPresetList), then
// every other character of the player's nation (12, the low 7 bits of the record's byte 1) sorted by
// roster order, unselected; the first of those is the first selectable (+0x44, when there was no
// preset) and the first unselected (+0x4C) node. +0x34 rows, +0x38 presets, +0x40 selected (0),
// +0x48 unselected; +0x50 the stage's +0x48.
void Native_MSOrganize_BuildList(PPCContext& ctx, u8* base) {
  const uint32_t list = ctx.r3.u32;
  Frame frame(ctx, base, 0xB0);
  const uint32_t texts = Load32(base, GM(ctx, base) + 0xC0);
  const uint32_t stage = uint32_t(G(8215B8E0));
  const uint32_t tail_at = frame.At(0x50);
  Store32(base, tail_at, 0);
  const uint32_t presets = uint32_t(G(8215BBB0, list, list + 0x3C, tail_at));
  Store32(base, list + 0x40, 0);
  Store32(base, list + 0x38, presets);
  Store32(base, list + 0x34, presets);
  Store32(base, list + 0x44, 0);
  uint32_t status = uint32_t(G(820C8FA8, texts));
  const uint32_t count = uint32_t(G(820C8F70, texts));
  const uint32_t records = uint32_t(G(821DD758, count > 0x15555555u ? 0xFFFFFFFFu : count * 12));
  int32_t n = 0;
  for (int32_t k = S32(count); k > 0; --k, status += 0xB8) {
    const uint32_t character = Load32(base, status);
    if ((Load8(base, character + 1) & 0x7F) != 12) continue;
    if (G(8215BDE0, list, Load32(base, character + 0x38)) != 0) continue;
    const uint32_t record = records + 12 * n++;
    Store32(base, record + 4, status);
    Store32(base, record, Load32(base, Load32(base, status) + 0x38));
    Store32(base, record + 8, uint32_t(int32_t(int16_t(G(820D1A60, status)))));
  }
  CallPure(ctx, base, 0x8220AE40, sub_8220AE40, records, uint32_t(n), 12, 0x8215BB70);
  uint32_t last = Load32(base, tail_at);
  for (int32_t i = 0; i < n; ++i) {
    if (last == 0) {
      last = uint32_t(G(821DD698, 0x18));
      Store32(base, last + 0x10, 0);
      Store32(base, last + 0x14, 0);
      Store32(base, last + 0xC, 0);
      Store32(base, list + 0x3C, last);
      Store32(base, list + 0x44, last);
    } else {
      const uint32_t node = uint32_t(G(821DD698, 0x18));
      Store32(base, last + 0x14, node);
      Store32(base, node + 0x10, last);
      Store32(base, Load32(base, last + 0x14) + 0x14, 0);
      Store32(base, Load32(base, last + 0x14) + 0xC, last);
      last = Load32(base, last + 0x14);
    }
    const uint32_t record = records + 12 * i;
    Store32(base, last, Load32(base, record));
    Store32(base, last + 4, Load32(base, record + 4));
    Store32(base, last + 8, 0);
    if (Load32(base, list + 0x44) == 0) Store32(base, list + 0x44, last);
    const uint32_t unselected = Load32(base, list + 0x48);
    if (unselected == 0) Store32(base, list + 0x4C, last);
    Store32(base, list + 0x48, unselected + 1);
    Store32(base, list + 0x34, Load32(base, list + 0x34) + 1);
  }
  G(8220BCC8, records);
  Store32(base, list + 0x50, uint32_t(G(824161E0, stage)));
}
// +0x34..+0x53. The nodes (and the last preset node's +0x14) are new allocations made inside the
// call, unknown at entry; their stores are plain, idempotent ones.
void W_MSOrganize_BuildList(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  w.push_back({c.r3.u32 + 0x34, 0x20});
}

// The resource manager is shared; a loader claims it (+0x228 owner, +0x224 claimed) unless another
// one holds it, and gives it back afterwards.
void TiClaimResources(u8* base, uint32_t owner) {
  const uint32_t res = Load32(base, kResources);
  const uint32_t holder = Load32(base, res + 0x228);
  if (holder != 0 && holder != owner) {
    Store32(base, res + 0x224, 0);
  } else {
    Store32(base, res + 0x228, owner);
    Store32(base, res + 0x224, 1);
  }
}
void TiReleaseResources(u8* base, uint32_t owner) {
  const uint32_t res = Load32(base, kResources);
  if (Load32(base, res + 0x228) != owner) return;
  Store32(base, res + 0x228, 0);
  Store32(base, res + 0x224, 0);
}
void W_TiResourceClaim(std::vector<Range>& w, const PPCContext&, const u8* base) {
  w.push_back({Load32(base, kResources) + 0x224, 8});
}

// MSSceneManager_LoadModel(manager, object, character id): the character's 3D model for party
// select. The object is set up for the character; then for each of its three parts (body and two
// more, ids in the character data) the model "ACTOR\MODEL\%07d.XXM" is loaded (resource manager
// slot 0x30, then its slot 0x14 with the manager's +0x1440) and the motions "ACTOR\ANIM\%07d.XXA"
// (slot 0x38) are made into a motion set and attached. Finally the model starts at time 0.
// (Its row in worldmap_title_sites.h waits for the journal line elsewhere to go.)
void Native_MSSceneManager_LoadModel(PPCContext& ctx, u8* base) {
  const uint32_t mgr = ctx.r3.u32, object = ctx.r4.u32, id = ctx.r5.u32;
  Frame frame(ctx, base, 0xC0);
  constexpr uint32_t kModelPath = 0x82005C98;  // "ACTOR\MODEL\%07d.XXM"
  constexpr uint32_t kAnimPath = 0x82005C84;   // "ACTOR\ANIM\%07d.XXA"
  const uint32_t texts = Load32(base, GM(ctx, base) + 0xC0);
  G(820D7560, object, id);
  const uint32_t data = uint32_t(G(820C9A28, texts, id));
  TiClaimResources(base, mgr);
  const uint32_t res = Load32(base, kResources);
  G(820C6300, res, uint32_t(G(8217A7B8, Load32(base, 0x825E17F8), 2)));
  const uint32_t path = frame.At(0x50);
  struct Part { uint32_t model, anim; int attach; };  // offsets of the ids in the character data
  static constexpr Part kParts[3] = {{0x3C, 0x40, 0}, {0x4C, 0x50, 1}, {0x44, 0x48, 2}};
  for (const Part& part : kParts) {
    CallPure(ctx, base, 0x82209E00, sub_82209E00, path, kModelPath, Load32(base, data + part.model));
    const uint32_t model = uint32_t(CallVirtual(ctx, base, Load32(base, kResources), 0x30, path, 0));
    if (model != 0) CallVirtual(ctx, base, model, 0x14, Load32(base, mgr + 0x1440));
    CallPure(ctx, base, 0x82209E00, sub_82209E00, path, kAnimPath, Load32(base, data + part.anim));
    const uint32_t anim = uint32_t(CallVirtual(ctx, base, Load32(base, kResources), 0x38, path));
    const uint32_t motions = uint32_t(G(82123350, Load32(base, GM(ctx, base) + 8), anim, model));
    if (motions == 0) continue;
    G(82122FD8, motions);
    if (part.attach == 0)
      G(820D7508, object, motions);
    else if (part.attach == 1)
      G(82120C80, object + 0x50, motions);
    else
      G(82120C58, object + 0x50, motions);
  }
  ctx.r3.u64 = object + 0x50;
  ctx.r4.u64 = 1;
  ctx.f1.f64 = LoadF32(base, kTiZeroF);
  CallSet(ctx, base, 0x821218A8, sub_821218A8, kR3 | kR4, kF1);
  TiReleaseResources(base, mgr);
}

// ================================================================================================
// LogoStage_Update(stage, f1 dt): the logos and the opening movie.
// ================================================================================================

constexpr uint32_t kTiLoader = 0x825E17F8;  // the background loader
constexpr uint32_t kTiMovie = 0x825E2830;   // the movie player
constexpr uint32_t kTiAppFlow = 0x825E2340;

// States: 1 starts the background loader; 2, 6, 3, 4 play the four logos from memory (movies 3, 0,
// 1, 2), each when the one before has ended; 5 waits for the loader too, then plays the intro
// "2004800"; 7 plays the opening "OP"; 8 waits for it; a button press in 7 or 8 skips. Entering 9
// waits for the loader and applies the sound options; 9 then moves on to the title (stage 4).
void Native_LogoStage_Update(PPCContext& ctx, u8* base) {
  const uint32_t stage = ctx.r3.u32;
  const double dt = ctx.f1.f64;
  Frame frame(ctx, base, 0x80);
  GM(ctx, base);
  StoreF32(base, stage + 0x10, Fadds(dt, LoadF32(base, stage + 0x10)));
  if (const uint32_t next = Load32(base, stage + 0xC); next != Load32(base, stage + 8)) {
    Store32(base, stage + 8, next);
    Store32(base, stage + 0x10, Load32(base, kTiZeroF));
    if (next == 9) {
      if (Load32(base, stage + 0x14) == 0) {
        while (G(8217A780, Load32(base, kTiLoader)) == 0) {
        }
        Store32(base, stage + 0x14, 1);
      }
      G(82159378, stage);
    }
  }
  auto go = [&](uint32_t state) { Store32(base, stage + 0xC, state); };
  auto movie = [&] { return Load32(base, kTiMovie); };
  auto is_open = [&] { return (G(8217CB28, movie()) & 0xFF) != 0; };
  // Plays logo i from memory once the movie before it has ended.
  auto play_logo = [&](uint32_t i, uint32_t then, bool wait) {
    if (movie() == 0 || (wait && is_open())) return;
    G(8217C928, movie(), Load32(base, stage + 0x18 + 8 * i), Load32(base, stage + 0x1C + 8 * i), 0);
    go(then);
  };
  // In the opening: a button press closes it and goes on.
  auto skipped = [&] {
    if (G(8217E238) == 0) return false;
    G(8217CAF8, movie());
    go(9);
    return true;
  };
  switch (Load32(base, stage + 8)) {
    case 1:
      if (Load32(base, kTiLoader) == 0) G(82159520);
      G(820CA628);
      go(2);
      break;
    case 2: play_logo(3, 6, false); break;
    case 6: play_logo(0, 3, true); break;
    case 3: play_logo(1, 4, true); break;
    case 4: play_logo(2, 5, true); break;
    case 5:
      if (movie() == 0 || is_open()) break;
      if (G(8217A780, Load32(base, kTiLoader)) == 0) break;
      G(8217CC08, movie(), 0x82005A50, 0);  // "2004800"
      go(7);
      break;
    case 7:
      if (movie() == 0 || skipped() || is_open()) break;
      G(8217CC08, movie(), 0x82005A4C, 0);  // "OP"
      go(8);
      break;
    case 8:
      if (movie() == 0 || skipped() || is_open()) break;
      go(9);
      break;
    case 9:
      G(82174418, Load32(base, kTiAppFlow), 4);
      Store32(base, stage + 4, 1);
      break;
  }
}

// ================================================================================================
// TitleStage
// ================================================================================================

constexpr uint32_t kTiGlobalManager = 0x825E16E0;  // what GlobalManager_Get returns

// The 41 portraits the title's screens (the save list) show.
constexpr uint32_t kTiTitlePortraits[41] = {
    0x01, 0x05, 0x06, 0x0F, 0x10, 0x29, 0x2A, 0x2B, 0x3C, 0x3D, 0x3F, 0x4A, 0x4B, 0x71,
    0x98, 0xE7, 0xE8, 0xE9, 0xEA, 0xEB, 0xEC, 0xED, 0xEF, 0xF0, 0xF1, 0xF2, 0xF3, 0xF4,
    0xF5, 0xF6, 0xF7, 0xF8, 0xF9, 0xFA, 0xFB, 0xFD, 0xFE, 0xFF, 0x100, 0x101, 0x102};

// TitleStage_Load: behind the loading screen (renderer [GM+0xFC], +0xA88 set while it runs),
// once the background loader is done: the UI module "Title", the title's layout, the sound cues and
// effects, the title music (its id at text table +0x37C4, as "%07i"), the model archive, and the
// portraits of the 41 characters above.
void Native_TitleStage_Load(PPCContext& ctx, u8* base) {
  const uint32_t stage = ctx.r3.u32;
  Frame frame(ctx, base, 0x150);
  Store32(base, Load32(base, GM(ctx, base) + 0xFC) + 0xA88, 1);
  G(82179A48, Load32(base, GM(ctx, base) + 0xFC));
  while (G(8217A780, Load32(base, kTiLoader)) == 0) {
  }
  TiClaimResources(base, stage);
  G(821F5E80, Load32(base, GM(ctx, base) + 0xE8), 0x82005A70);  // "Title"
  G(8215AD38, Load32(base, 0x825E21A4));
  G(82173D78);
  G(8217D098, Load32(base, kAudio));
  const uint32_t name = frame.At(0x100);
  CallPure(ctx, base, 0x82209E00, sub_82209E00, name, 0x82003400, Load32(base, Load32(base, GM(ctx, base) + 0xC0) + 0x37C4));  // "%07i"
  G(8217D410, Load32(base, kAudio), name);
  const uint32_t res = Load32(base, kResources);  // (read before the call, as the original does)
  G(820C6300, res, uint32_t(G(8217A7B8, Load32(base, kTiLoader), 4)));
  const uint32_t ids = frame.At(0x50);
  for (uint32_t i = 0; i < 41; ++i) Store32(base, ids + 4 * i, kTiTitlePortraits[i]);
  G(820DCC40, Load32(base, GM(ctx, base) + 0x114), ids, 41);
  G(820DD098, Load32(base, GM(ctx, base) + 0x114));
  TiReleaseResources(base, stage);
  G(82179AD8, Load32(base, GM(ctx, base) + 0xFC));
  Store32(base, Load32(base, GM(ctx, base) + 0xFC) + 0xA88, 0);
}
void W_TitleStage_Load(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  W_TiResourceClaim(w, c, base);
  w.push_back({Load32(base, kTiGlobalManager + 0xFC) + 0xA88, 4});
}

// ================================================================================================
// TSMainMenu_Update(menu, f1 dt): the title menu. +0x34 + 4i the item buttons (New Game,
// Continue, Option; +0x40 of a button is its alpha byte), +0x40 the cursor {previous, current}.
// ================================================================================================

// The title music again: its id at text table +0x37C4, as "%07i" in a buffer at sp+0x50.
void TiPlayTitleMusic(PPCContext& ctx, u8* base, uint32_t name) {
  CallPure(ctx, base, 0x82209E00, sub_82209E00, name, 0x82003400, Load32(base, Load32(base, GM(ctx, base) + 0xC0) + 0x37C4));
  G(8217D410, Load32(base, kAudio), name);
}

// Phases: 1 the menu (below); 2 a child screen (Continue's save list or the options) runs;
// 3 the attract movie "SF3" plays after 120 s idle, until it ends or a button is pressed, then the
// music and the title come back; 4 asks for a storage device (when the selector may be shown) and
// 5 waits for the selector, back to the "no device" message (4) when none was chosen.
// In the menu, A or Start picks the item: New Game resets the progress and starts the opening
// event [825E2180] with a wipe; Continue and Option wipe to their screens (phase 2). The current
// button blinks: its alpha runs from 255 down to 40 at speed +0x54 (250 a second), then up again.
void Native_TSMainMenu_Update(PPCContext& ctx, u8* base) {
  const uint32_t menu = ctx.r3.u32;
  const double dt = ctx.f1.f64;
  Frame frame(ctx, base, 0x90);
  const uint32_t input = Load32(base, GM(ctx, base));
  if (Load32(base, menu + 0x5C) != Load32(base, menu + 0x60)) Store32(base, menu + 0x5C, Load32(base, menu + 0x60));
  auto storage = [&] { return uint32_t(G(8217E160)); };
  auto button = [&](uint32_t at) { return Load32(base, menu + 0x34 + 4 * Load32(base, menu + at)); };
  switch (Load32(base, menu + 0x5C)) {
    case 5:
      if (Load32(base, storage() + 0xF48) != 0) return;
      if (G(8217E3A0, storage()) == 0) {
        G(82159FB0, menu);
        Store32(base, menu + 0x60, 4);
      } else {
        Store32(base, menu + 0x60, 1);
      }
      return;
    case 4:
      if (Load32(base, storage() + 0x26C) != 0) return;
      if (G(8217FE78, storage()) == 0) {  // the "no storage device" message: "continue without"
        Store32(base, menu + 0x60, 1);
      } else {
        const uint32_t user = Load32(base, storage() + 4);
        G(8217E320, storage(), user, 0x48, 0x200);
        Store32(base, menu + 0x60, 5);
      }
      return;
    case 3: {
      if (Load32(base, kTiMovie) == 0) return;
      if (G(8217E238) != 0) {
        TiPlayTitleMusic(ctx, base, frame.At(0x50));
        G(8217CAF8, Load32(base, kTiMovie));
      } else {
        if ((G(8217CB28, Load32(base, kTiMovie)) & 0xFF) != 0) return;
        TiPlayTitleMusic(ctx, base, frame.At(0x50));
      }
      G(8215AE40, Load32(base, 0x825E21A4));
      return;
    }
    case 2:
      ctx.r3.u64 = menu;
      ctx.f1.f64 = dt;
      CallSet(ctx, base, 0x821752D0, sub_821752D0, kR3, kF1);
      return;
    case 1:
      break;
    default:
      return;
  }
  ctx.r3.u64 = menu + 0x40;
  ctx.f1.f64 = dt;
  CallSet(ctx, base, 0x8212F340, sub_8212F340, kR3, kF1);
  if (G(820C70E0, input, kButtonA, 0) != 0 || G(820C70E0, input, 2, 0) != 0) {
    const uint32_t item = Load32(base, menu + 0x44);
    if (item == 0) {  // New Game
      G(820CA650, 0);
      G(820CA7B8);
      G(82175198, menu, Load32(base, 0x825E2180));
      G(820DD580, Load32(base, kTiWipe), 2);
    } else if (item == 1) {  // Continue: SLCheckDevice [825E2210]
      G(820DD580, Load32(base, kTiWipe), 8);
      G(821682B8, Load32(base, 0x825E2210), 2, 1);
      G(821752C0, menu, Load32(base, 0x825E2210));
      Store32(base, menu + 0x60, 2);
    } else if (item == 2) {  // Option: OptionMenu [825E2208]
      G(820DD580, Load32(base, kTiWipe), 8);
      G(82163BB8, Load32(base, 0x825E2208), 0);
      G(821752C0, menu, Load32(base, 0x825E2208));
      Store32(base, menu + 0x60, 2);
    }
    PlayCue(ctx, base, kCueOk);
    return;
  }
  if (G(8217E238) != 0) {
    Store32(base, menu + 0x58, Load32(base, kTiZeroF));
  } else {
    const double idle = Fadds(LoadF32(base, menu + 0x58), dt);
    StoreF32(base, menu + 0x58, idle);
    if (idle > LoadF32(base, 0x82000CF0)) {  // 120 s
      if (Load32(base, kTiMovie) != 0) {
        G(8217D5D8, Load32(base, kAudio));
        G(82159DC0, menu);
        G(8217CC08, Load32(base, kTiMovie), 0x82005AEC, 0);  // "SF3"
        Store32(base, menu + 0x60, 3);
      }
      Store32(base, menu + 0x58, Load32(base, kTiZeroF));
      return;
    }
  }
  // The previous button plain and opaque, the current one highlighted and blinking.
  G(821FE328, button(0x40), 0, 0);
  Store8(base, button(0x40) + 0x40, 0xFF);
  G(821FE328, button(0x44), 0, 1);
  const double alpha = Fadds(LoadF32(base, menu + 0x50),
                             Fmuls(Fmuls(LoadF32(base, menu + 0x54), dt), LoadF32(base, 0x82005AE8)));  // 250
  const double top = LoadF32(base, 0x82001998), bottom = LoadF32(base, 0x82002164);  // 255, 40
  if (alpha > top) {
    Store8(base, button(0x44) + 0x40, 0xFF);
    StoreF32(base, menu + 0x50, top);
    StoreF32(base, menu + 0x54, LoadF32(base, 0x82000CE0));  // -1: fading out
  } else if (alpha < bottom) {
    Store8(base, button(0x44) + 0x40, 0x28);
    StoreF32(base, menu + 0x50, bottom);
    StoreF32(base, menu + 0x54, LoadF32(base, kTiOneF));  // fading in
  } else {
    StoreF32(base, menu + 0x50, alpha);
    Store8(base, button(0x44) + 0x40, uint8_t(Fctiwz(alpha)));
  }
}
void W_TSMainMenu_Update(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  w.push_back({c.r3.u32, 0x64});  // all of it, with the cursor
  for (uint32_t i = 0; i < 3; ++i) w.push_back({Load32(base, c.r3.u32 + 0x34 + 4 * i) + 0x40, 1});
}

// ================================================================================================
// TSTitle_Update(title, f1 dt): the title screen. +0x30 the logo node, +0x34 the "Press Start"
// node (+0x40 of a node is its alpha byte), +0x38 step (0 the logo fades in, 1 Press Start),
// +0x3C alpha, +0x40 blink speed, +0x44 idle timer, +0x48 phase, +0x4C next phase.
// ================================================================================================

// A user's profile has been read: the controller is assigned (82178340) and the menu comes up.
void TiTitleToMenu(PPCContext& ctx, u8* base, uint32_t title, uint32_t user, bool assign) {
  if (assign) G(82178340, Load32(base, GM(ctx, base) + 0x108), user);
  G(8215A528, Load32(base, 0x825E21A0));
  G(821752C0, title, Load32(base, 0x825E21A0));
  Store32(base, title + 0x4C, 2);
}
// The pressing user is signed in: start reading their profile (phase 4 waits for it), or, when
// that is done at once, go to the menu.
void TiTitleSignedIn(PPCContext& ctx, u8* base, uint32_t title, uint32_t user) {
  if (G(8217FE98, uint32_t(G(8217E160)), user, 0) == 0) return TiTitleToMenu(ctx, base, title, user, true);
  Store32(base, title + 0x4C, 4);
}

// Phases: 1 the title (the logo fades in at 230 a second, then Press Start blinks; Start from a
// pad makes it the user: signed in, the profile is read; not, the sign-in UI opens (5); 120 s idle
// plays the attract movie "SF3" (3)); 2 the menu runs; 3 the movie, back to 1 when it ends or a
// button is pressed; 4 the profile's setting 0x17 (the sound volumes, three digits: music,
// effects, voices; 1000 = not set, negative = 333) is applied and kept in the options; 5 after the
// sign-in UI: still not signed in asks whether to play without a profile (6); 6 its answer: 0 signs
// in again, 1 plays without saving, else back to the title.
void Native_TSTitle_Update(PPCContext& ctx, u8* base) {
  const uint32_t title = ctx.r3.u32;
  const double dt = ctx.f1.f64;
  Frame frame(ctx, base, 0xB0);
  GM(ctx, base);
  if (Load32(base, title + 0x48) != Load32(base, title + 0x4C)) Store32(base, title + 0x48, Load32(base, title + 0x4C));
  auto go = [&](uint32_t phase) { Store32(base, title + 0x4C, phase); };
  auto signed_in = [&](uint32_t storage, uint32_t user) { return Load32(base, storage + (user + 0xF) * 4) != 0; };
  auto show_signin = [&] {
    G(8217F7B0, Load32(base, kTiStorage), 1, 0);
    go(5);
  };
  switch (Load32(base, title + 0x48)) {
    case 6: {
      const uint32_t storage = Load32(base, kTiStorage);
      if (Load32(base, storage + 0x26C) != 0) return;
      const int32_t answer = S32(uint32_t(G(8217FE78, storage)));
      if (answer == 0) {
        show_signin();
      } else if (answer == 1) {
        Store32(base, uint32_t(G(8217E160)) + 0x2C, 1);  // no saving
        TiTitleToMenu(ctx, base, title, 0, false);
      } else {
        go(1);
      }
      return;
    }
    case 5: {
      const uint32_t storage = Load32(base, kTiStorage);
      if (Load32(base, storage + 0x24C) != 0) return;
      const uint32_t user = Load32(base, storage + 4);
      if (signed_in(storage, user)) return TiTitleSignedIn(ctx, base, title, user);
      // The message box: title 0x27B0, text 0x27B1, the buttons 0x27AD..0x27AF (sp+0x60).
      const uint32_t texts = Load32(base, GM(ctx, base) + 0xC0);
      const uint32_t buttons = frame.At(0x60);
      for (uint32_t i = 0; i < 3; ++i) Store32(base, buttons + 4 * i, Text(ctx, base, texts, 0x27AD + i));
      const uint32_t text = Text(ctx, base, texts, 0x27B1);
      const uint32_t caption = Text(ctx, base, texts, 0x27B0);
      G(8217FDD8, Load32(base, kTiStorage), user, caption, text, 3, buttons, 0, 2);
      go(6);
      return;
    }
    case 4: {
      if (Load32(base, uint32_t(G(8217E160)) + 0x724) != 0) return;
      const uint32_t user = Load32(base, uint32_t(G(8217E160)) + 4);
      const uint32_t setting = frame.At(0x50);
      G(821802B0, uint32_t(G(8217E160)), 0x17, setting);
      const uint32_t record = Load32(base, setting);
      if (record != 0 && S32(Load32(base, record + 8)) != 1000) {
        int32_t v = S32(Load32(base, record + 8));
        if (v < 0) v = 333;
        const int32_t digits[3] = {v / 100, v % 100 / 10, v % 100 % 10};
        // Each digit picks a level from the text table's tables (music +0x3808, effects +0x37E0,
        // voices +0x37F4, as word indices 0xE02 / 0xDF8 / 0xDFD + digit); 0 is silent.
        auto level = [&](int32_t digit, uint32_t index) {
          return digit == 0 ? 0u : Load32(base, Load32(base, GM(ctx, base) + 0xC0) + (uint32_t(digit) + index) * 4);
        };
        G(8217D828, Load32(base, kAudio), level(digits[0], 0xE02));
        Store8(base, Load32(base, GM(ctx, base) + 0xC4) + 0, uint8_t(digits[0]));
        const double scale = LoadF32(base, 0x82003958);  // 0.001
        const uint32_t effects = level(digits[1], 0xDF8);
        StoreF32(base, Load32(base, kAudio) + 0x1F4, Fmuls(double(float(double(S32(effects)))), scale));
        Store8(base, Load32(base, GM(ctx, base) + 0xC4) + 1, uint8_t(digits[1]));
        const uint32_t voices = level(digits[2], 0xDFD);
        StoreF32(base, Load32(base, kAudio) + 0x1F8, Fmuls(double(float(double(S32(voices)))), scale));
        Store8(base, Load32(base, GM(ctx, base) + 0xC4) + 2, uint8_t(digits[2]));
      }
      return TiTitleToMenu(ctx, base, title, user, true);
    }
    case 3: {
      if (Load32(base, kTiMovie) == 0) return;
      if (G(8217E238) != 0) {
        TiPlayTitleMusic(ctx, base, frame.At(0x60));
        G(8217CAF8, Load32(base, kTiMovie));
      } else {
        if ((G(8217CB28, Load32(base, kTiMovie)) & 0xFF) != 0) return;
        TiPlayTitleMusic(ctx, base, frame.At(0x60));
      }
      go(1);
      return;
    }
    case 2:
      ctx.r3.u64 = title;
      ctx.f1.f64 = dt;
      CallSet(ctx, base, 0x821752D0, sub_821752D0, kR3, kF1);
      return;
    case 1:
      break;
    default:
      return;
  }
  const uint32_t step = Load32(base, title + 0x38);
  if (step == 0) {  // the logo fades in
    const double add = Fmuls(Fmuls(LoadF32(base, title + 0x40), dt), LoadF32(base, 0x82005B2C));  // 230
    const uint32_t logo = Load32(base, title + 0x30);
    const double alpha = Fadds(LoadF32(base, title + 0x3C), add);
    if (alpha > LoadF32(base, 0x82001998)) {  // 255
      Store8(base, logo + 0x40, 0xFF);
      Store32(base, title + 0x38, 1);
      Store32(base, title + 0x3C, Load32(base, kTiZeroF));
    } else {
      const double a = Fadds(LoadF32(base, title + 0x3C), add);
      StoreF32(base, title + 0x3C, a);
      Store8(base, logo + 0x40, uint8_t(Fctiwz(a)));
    }
    return;
  }
  if (step != 1) return;
  const int32_t pad = S32(uint32_t(G(8217E1D8)));
  if (pad != -1) {  // Start: that pad's user plays
    Store32(base, Load32(base, kTiStorage) + 4, uint32_t(pad));
    const uint32_t storage = Load32(base, kTiStorage);
    if (signed_in(storage, uint32_t(pad))) return TiTitleSignedIn(ctx, base, title, uint32_t(pad));
    return show_signin();
  }
  if (G(8217E238) != 0) {
    Store32(base, title + 0x44, Load32(base, kTiZeroF));
  } else {
    const double idle = Fadds(LoadF32(base, title + 0x44), dt);
    StoreF32(base, title + 0x44, idle);
    if (idle > LoadF32(base, 0x82000CF0)) {  // 120 s
      if (Load32(base, kTiMovie) != 0) {
        G(8217D5D8, Load32(base, kAudio));
        G(8217CC08, Load32(base, kTiMovie), 0x82005AEC, 0);  // "SF3"
        go(3);
      }
      Store32(base, title + 0x44, Load32(base, kTiZeroF));
      return;
    }
  }
  // Press Start blinks between 255 and 40.
  const double alpha = Fadds(LoadF32(base, title + 0x3C),
                             Fmuls(Fmuls(dt, LoadF32(base, title + 0x40)), LoadF32(base, 0x82005AE8)));  // 250
  const uint32_t press = Load32(base, title + 0x34);
  const double top = LoadF32(base, 0x82001998), bottom = LoadF32(base, 0x82002164);  // 255, 40
  if (alpha > top) {
    Store8(base, press + 0x40, 0xFF);
    StoreF32(base, title + 0x3C, top);
    StoreF32(base, title + 0x40, LoadF32(base, 0x82000CE0));  // -1
  } else if (alpha < bottom) {
    Store8(base, press + 0x40, 0x28);
    StoreF32(base, title + 0x3C, bottom);
    StoreF32(base, title + 0x40, LoadF32(base, kTiOneF));
  } else {
    StoreF32(base, title + 0x3C, alpha);
    Store8(base, press + 0x40, uint8_t(Fctiwz(alpha)));
  }
}
void W_TSTitle_Update(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  const uint32_t title = c.r3.u32, storage = Load32(base, kTiStorage);
  w.push_back({title + 0x38, 0x18});
  w.push_back({Load32(base, title + 0x30) + 0x40, 1});
  w.push_back({Load32(base, title + 0x34) + 0x40, 1});
  w.push_back({storage + 4, 4});
  w.push_back({storage + 0x2C, 4});
  w.push_back({Load32(base, kAudio) + 0x1F4, 8});
  w.push_back({Load32(base, kTiGlobalManager + 0xC4), 3});
}

// MSOrganize_DrawHelp: the help bar of the party list, four {button, text} pairs at sp+0x50.
// While members can still be added (unselected ones left, +0x40 below the limit +0x50) button 0
// says 0x2719; once some are selected button 1 says 0x271A; 2 is 0x277D and 4 is 0x2720 always.
// The layout differs a little with the case, and one case is drawn twice (as the original does).
void Native_MSOrganize_DrawHelp(PPCContext& ctx, u8* base) {
  const uint32_t list = ctx.r3.u32;
  Frame frame(ctx, base, 0x90);
  const uint32_t texts = Load32(base, GM(ctx, base) + 0xC0);
  constexpr uint32_t kNone = 0x82001F30;  // L""
  constexpr uint32_t kAdd = 0x2719, kRemove = 0x271A, kDetail = 0x2720, kDone = 0x277D;  // text ids
  const bool can_add = Load32(base, list + 0x48) != 0 && S32(Load32(base, list + 0x40)) < S32(Load32(base, list + 0x50));
  const bool any = Load32(base, list + 0x40) != 0;
  struct Pair { uint32_t button, text; };  // text 0: none
  Pair pairs[4];
  if (!can_add && !any)
    pairs[0] = {0, 0}, pairs[1] = {1, 0}, pairs[2] = {2, kDone}, pairs[3] = {4, kDetail};
  else if (!can_add)
    pairs[0] = {0, 0}, pairs[1] = {2, kDone}, pairs[2] = {1, kRemove}, pairs[3] = {4, kDetail};
  else if (any)
    pairs[0] = {0, kAdd}, pairs[1] = {1, kRemove}, pairs[2] = {4, kDetail}, pairs[3] = {2, kDone};
  else
    pairs[0] = {0, kAdd}, pairs[1] = {1, 0}, pairs[2] = {2, kDone}, pairs[3] = {4, kDetail};
  const uint32_t out = frame.At(0x50);
  for (uint32_t i = 0; i < 4; ++i) {
    Store32(base, out + 8 * i, pairs[i].button);
    Store32(base, out + 8 * i + 4, pairs[i].text != 0 ? Text(ctx, base, texts, pairs[i].text) : kNone);
  }
  const uint32_t bar = 0x825E1FBC;  // the help bar
  if (can_add && !any) G(820DE2B0, Load32(base, bar), out, 4);
  G(820DE2B0, Load32(base, bar), out, 4);
}

// MSOrganize_SetupUI: the party list's page (layer "Marshal", page 820026FC). The cursor over all
// rows, 9 a page; the arrow (the arrow system [GM+0x10C]) at the "Arrow" node's place (+0x90/+0x94);
// the portrait "CurFace" (+0x9C, shown, its place at +0xA4/+0xA8) with its frame animation
// "Arrange.uia" (the page's animation set +0x98, looping); the scroll bar: its top +0x70 (the bar's
// y + 82004FEC), bottom +0x74, height +0x78, the thumb node +0x88 and its height +0x80 and the
// travel +0x84 (bottom - top + height - thumb - 82001BBC). The cursor then goes to the first
// unselected row; face and arrow follow.
void Native_MSOrganize_SetupUI(PPCContext& ctx, u8* base) {
  const uint32_t list = ctx.r3.u32;
  Frame frame(ctx, base, 0x90);
  constexpr uint32_t kCurFace = 0x82004F94;   // "CurFace"
  constexpr uint32_t kScrollbar1 = 0x82004FD8;  // "botton_scrollbar1"
  const uint32_t layer = uint32_t(G(821F5B20, Load32(base, GM(ctx, base) + 0xE8), 0x82005B58));  // "Marshal"
  const uint32_t page = uint32_t(G(821F64F0, layer, 0x820026FC));
  const uint32_t cursor = list + 0x10;
  G(8212F4A0, cursor, Load32(base, list + 0x34), 0, 9, 0);
  Store32(base, list + 0x54, 0);
  const uint32_t arrow_node = FindChild(ctx, base, page, 0x82004FD0);  // "Arrow"
  Store32(base, list + 0x90, Load32(base, arrow_node + 0x1C));
  Store32(base, list + 0x94, Load32(base, arrow_node + 0x20));
  Store32(base, list + 0x8C, Load32(base, GM(ctx, base) + 0x10C));
  ctx.r3.u64 = Load32(base, list + 0x8C);
  ctx.f1.f64 = LoadF32(base, list + 0x90);
  ctx.f2.f64 = LoadF32(base, list + 0x94);
  CallSet(ctx, base, 0x821600F0, sub_821600F0, kR3, kF1 | kF2);
  ctx.r3.u64 = Load32(base, list + 0x8C);
  ctx.f1.f64 = LoadF32(base, kTiZeroF);
  CallSet(ctx, base, 0x821602B8, sub_821602B8, kR3, kF1);
  const uint32_t face = FindChild(ctx, base, page, kCurFace);
  Store32(base, list + 0x9C, face);
  CallVirtual(ctx, base, face, 0x50);  // shows it
  Store32(base, list + 0xA4, Load32(base, Load32(base, list + 0x9C) + 0x1C));
  Store32(base, list + 0xA8, Load32(base, Load32(base, list + 0x9C) + 0x20));
  CallVirtual(ctx, base, page, 0x24, 0x82004FC4);  // loads "Arrange.uia"
  Store32(base, list + 0x98, Load32(base, page + 0x770));
  ctx.r3.u64 = Load32(base, list + 0x98);
  ctx.r5.u64 = kCurFace;
  ctx.f1.f64 = LoadF32(base, kTiZeroF);
  CallSet(ctx, base, 0x821F6FF8, sub_821F6FF8, kR3 | kR5, kF1);
  G(821F7720, Load32(base, list + 0x98), 1, kCurFace);
  Store32(base, list + 0xA0, 1);
  G(8215BEF0, list);
  const uint32_t bar = FindChild(ctx, base, page, 0x82004FF0);  // "botton_scrollbar"
  StoreF32(base, list + 0x70, Fadds(LoadF32(base, bar + 0x20), LoadF32(base, 0x82004FEC)));
  Store32(base, list + 0x74, Load32(base, FindChild(ctx, base, page, kScrollbar1) + 0x20));
  Store32(base, list + 0x78, Load32(base, FindChild(ctx, base, page, kScrollbar1) + 0x48));
  const uint32_t thumb = FindChild(ctx, base, page, 0x82004F9C);  // "botton_scroll"
  Store32(base, list + 0x88, thumb);
  const double thumb_height = LoadF32(base, thumb + 0x48);
  StoreF32(base, list + 0x80, thumb_height);
  const double span = Fadds(Fsubs(LoadF32(base, list + 0x74), LoadF32(base, list + 0x70)), LoadF32(base, list + 0x78));
  StoreF32(base, list + 0x84, Fsubs(Fsubs(span, thumb_height), LoadF32(base, 0x82001BBC)));
  const int32_t last = S32(Load32(base, list + 0x34)) - 1;
  int32_t row = S32(Load32(base, list + 0x40)) + S32(Load32(base, list + 0x38));
  if (!(row < last)) row = last;
  G(8212F4A0, cursor, Load32(base, cursor + 8), uint32_t(row), Load32(base, cursor + 0x10), 0);
  G(8215BEF0, list);
  TiPlaceListArrow(ctx, base, list);
}
void W_MSOrganize_SetupUI(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  w.push_back({c.r3.u32 + 0x10, 0x18});  // the cursor
  // Where the face is: placing it for the chosen row moves it.
  SbWatchNode(w, base, SePeekLayer(c, base, 0x82005B58, 0x820026FC), 0x82004F94, 0x1C, 0x30);
  w.push_back({c.r3.u32 + 0x54, 4});
  w.push_back({c.r3.u32 + 0x70, 0x3C});
}

// A line of text at (x, y) in a colour (the usual scale 1, size 5000, depth 0).
// (r7: 1 centres it on x.)
void TiDrawText(PPCContext& ctx, u8* base, uint32_t drawer, uint32_t text, uint32_t colour, double x, double y,
                uint32_t centred = 0) {
  ctx.r3.u64 = drawer;
  ctx.r6.u64 = text;
  ctx.r7.u64 = centred;
  ctx.r8.u64 = colour;
  ctx.f1.f64 = x;
  ctx.f2.f64 = y;
  ctx.f3.f64 = ctx.f4.f64 = LoadF32(base, kTiOneF);
  ctx.f5.f64 = ctx.f6.f64 = LoadF32(base, 0x82001834);  // 5000
  ctx.f7.f64 = ctx.f8.f64 = LoadF32(base, kTiZeroF);
  CallSet(ctx, base, 0x821788B8, sub_821788B8, kR3 | kR6 | kR7 | kR8, 0xFF);
}

// MSOrganize_DrawList: the nine visible rows of the party list from the scroll position +0x24,
// 27 apart: level, name, class, max HP and max SP, each at its anchor node of the page
// ("0_DUMMY2", "0_DUMMY", "0_DUMMY7", "0_DUMMY3", "0_DUMMY8"). Preset members are drawn in
// C8E6000A, selected ones in white, the others in FF3B3C3D.
void Native_MSOrganize_DrawList(PPCContext& ctx, u8* base) {
  const uint32_t list = ctx.r3.u32;
  Frame frame(ctx, base, 0x160);
  const uint32_t texts = Load32(base, GM(ctx, base) + 0xC0);
  const uint32_t drawer = Load32(base, GM(ctx, base) + 4);
  uint32_t node = Load32(base, list + 0x3C);
  for (int32_t n = S32(Load32(base, list + 0x24)); n > 0; --n) node = Load32(base, node + 0x14);
  const uint32_t buffer = frame.At(0x80);
  // The anchor of a column: UILayer_FindNode in "Marshal", page 820026FC.
  auto anchor = [&](uint32_t name) {
    const uint32_t a = uint32_t(G(821F5A70, Load32(base, GM(ctx, base) + 0xE8), 0x82005B58, 0x820026FC, name));
    return std::pair<double, double>(LoadF32(base, a + 0x1C), LoadF32(base, a + 0x20));
  };
  for (int32_t row = 0, offset = 0; offset < 0xF3 && node != 0; ++row, offset += 27, node = Load32(base, node + 0x14)) {
    const int32_t index = S32(Load32(base, list + 0x24)) + row;
    const int32_t presets = S32(Load32(base, list + 0x38));
    uint32_t colour = 0xFF3B3C3Du;
    if (index < presets)
      colour = 0xC8E6000Au;
    else if (index < S32(Load32(base, list + 0x40)) + presets)
      colour = 0xFFFFFFFFu;
    const double dy = double(float(double(offset)));
    // The level (the character data's first byte).
    auto [x, y] = anchor(0x820023F8);  // "0_DUMMY2"
    G(820C8758, buffer, 0x82005BE0, uint32_t(int32_t(int8_t(Load8(base, Load32(base, Load32(base, node + 4)))))));
    TiDrawText(ctx, base, drawer, buffer, colour, x, Fadds(dy, y));
    std::tie(x, y) = anchor(0x82002270);  // "0_DUMMY": the name
    const uint32_t name = uint32_t(G(820C9368, texts, uint32_t(int32_t(int16_t(G(820D1A40, Load32(base, node + 4)))))));
    TiDrawText(ctx, base, drawer, name, colour, x, Fadds(dy, y));
    std::tie(x, y) = anchor(0x82002A34);  // "0_DUMMY7": the class
    const uint32_t cls = uint32_t(G(820C93F8, texts, uint32_t(int32_t(int8_t(G(820D1AA0, Load32(base, node + 4)))))));
    TiDrawText(ctx, base, drawer, cls, colour, x, Fadds(dy, y));
    std::tie(x, y) = anchor(0x82003348);  // "0_DUMMY3": max HP
    G(820C8758, buffer, 0x82005BEC, uint32_t(G(820D2AA0, Load32(base, node + 4))));
    TiDrawText(ctx, base, drawer, buffer, colour, x, Fadds(dy, y));
    std::tie(x, y) = anchor(0x820029D4);  // "0_DUMMY8": max SP
    G(820C8758, buffer, 0x82005BF8, uint32_t(G(820D2B10, Load32(base, node + 4))));
    TiDrawText(ctx, base, drawer, buffer, colour, x, Fadds(dy, y));
  }
}

// MSOrganize_Update(list, f1 dt): the party list's input. Up/down move the cursor (scrolling 9
// rows). Y (4) opens the character detail [825E2214] on the cursor's character (the 3D party is
// hidden). A on an unselected row adds that character (the cursor moves on a row, the list
// scrolling with it; a preset or already selected row buzzes "5020004"); A when no more can be
// added, B with nobody selected, and Start commit the party. B removes the last selected member.
// After a move (not one that ran into an end of the list) the arrow, the face and its frame
// animation follow. Every frame the arrow and the frame animation run and the scroll thumb
// (+0x88) is put at top + fraction * travel (+0x7C).
void Native_MSOrganize_Update(PPCContext& ctx, u8* base) {
  const uint32_t list = ctx.r3.u32;
  const double dt = ctx.f1.f64;
  Frame frame(ctx, base, 0xA0);
  constexpr uint32_t kCurFace = 0x82004F94;  // "CurFace"
  constexpr uint32_t kNoMove = 0x7FFFFFFF;
  const uint32_t input = Load32(base, GM(ctx, base));
  const uint32_t cursor = list + 0x10;  // +0x14 the row, +0x18 rows, +0x24 the top row
  ctx.r3.u64 = cursor;
  ctx.f1.f64 = dt;
  uint32_t moved = uint32_t(CallSet(ctx, base, 0x8212F618, sub_8212F618, kR3, kF1));
  bool refresh = false;  // the arrow and the face follow the cursor
  if (G(820C70E0, input, 4, 0) != 0) {  // the character detail
    G(820DD580, Load32(base, kTiWipe), 8);
    Store32(base, Load32(base, kTiSceneManager) + 0x1604, 0);
    G(82170440, Load32(base, 0x825E2214), 2, Load32(base, TiNodeAtCursor(base, list)), 0, 1);
    G(82175198, list, Load32(base, 0x825E2214));
  } else if (G(820C70E0, input, kButtonA, 0) != 0) {
    const int32_t row = S32(Load32(base, list + 0x14));
    if (Load32(base, list + 0x48) == 0 || S32(Load32(base, list + 0x40)) >= S32(Load32(base, list + 0x50))) {
      G(8215BD78, list);
    } else {
      const int32_t presets = S32(Load32(base, list + 0x38));
      if (row < presets || row < presets + S32(Load32(base, list + 0x40))) {
        PlayCue(ctx, base, 0x82002990);  // "5020004": not here
      } else if (G(8215BE30, list, TiNodeAtCursor(base, list)) != 0) {
        // The cursor moves on a row (at most to the last); the view scrolls to keep it in sight.
        const int32_t rows = S32(Load32(base, list + 0x34));
        int32_t top = S32(Load32(base, list + 0x24));
        int32_t next = row + 1;
        if (top < S32(Load32(base, list + 0x40)) + S32(Load32(base, list + 0x38))) {
          if (!(next < rows - 1)) next = rows - 1;
          if (next - top + 1 >= 9) ++top;
        } else {
          if (!(next < rows - 1)) next = rows - 1;
          if (top + 1 < rows - 9 || (next == rows - 1 && top == rows - 10)) ++top;
        }
        G(8212F4A0, cursor, Load32(base, cursor + 8), uint32_t(next), Load32(base, cursor + 0x10), uint32_t(top));
        PlayCue(ctx, base, kCueOk);
      }
      moved = 0;
      refresh = true;
    }
  } else if (G(820C70E0, input, kButtonB, 0) != 0) {
    const int32_t selected = S32(Load32(base, list + 0x40));
    if (selected == 0) {
      G(8215BD78, list);
    } else {
      uint32_t node = Load32(base, list + 0x44);
      for (int32_t i = 1; i < selected; ++i) node = Load32(base, node + 0x14);
      G(8215CC20, list, node);
      moved = 1;
      refresh = true;
    }
  } else if (G(820C70E0, input, 2, 0) != 0) {
    G(8215BD78, list);
  }
  if (!refresh) {
    // A move, unless the cursor ran into the top (0xC) or the bottom (0xD).
    refresh = moved != kNoMove && !(moved == 0xC && Load32(base, cursor) == 0) &&
              !(moved == 0xD && Load32(base, cursor) == Load32(base, list + 0x18) - 1);
  }
  if (refresh) {
    ctx.r3.u64 = Load32(base, list + 0x8C);
    ctx.f1.f64 = LoadF32(base, kTiZeroF);
    CallSet(ctx, base, 0x821602B8, sub_821602B8, kR3, kF1);
    TiPlaceListArrow(ctx, base, list);
    Store32(base, list + 0xA0, 1);
    ctx.r3.u64 = Load32(base, list + 0x98);
    ctx.r5.u64 = kCurFace;
    ctx.f1.f64 = LoadF32(base, kTiZeroF);
    CallSet(ctx, base, 0x821F6FF8, sub_821F6FF8, kR3 | kR5, kF1);
    G(821F7720, Load32(base, list + 0x98), (moved == 0xD || moved == 9) ? 1 : 2, kCurFace);
    G(8215BEF0, list);
  }
  ctx.r3.u64 = Load32(base, list + 0x8C);
  ctx.f1.f64 = dt;
  CallSet(ctx, base, 0x821602C8, sub_821602C8, kR3, kF1);
  if (Load32(base, list + 0xA0) != 0) {
    ctx.r3.u64 = Load32(base, list + 0x98);
    ctx.r5.u64 = kCurFace;
    ctx.r6.u64 = 0;
    ctx.f1.f64 = dt;
    Store32(base, list + 0xA0, uint32_t(CallSet(ctx, base, 0x821F7150, sub_821F7150, kR3 | kR5 | kR6, kF1)));
  }
  G(8212F5D0, cursor);
  const double y = double(float(std::fma(ctx.f1.f64, double(LoadF32(base, list + 0x84)), double(LoadF32(base, list + 0x70)))));
  StoreF32(base, list + 0x7C, y);
  StoreF32(base, Load32(base, list + 0x88) + 0x20, y);
}
void W_MSOrganize_Update(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  w.push_back({c.r3.u32, 0xAC});  // all of it: the cursor is moved by its own function
  w.push_back({Load32(base, c.r3.u32 + 0x88) + 0x20, 4});
  w.push_back({Load32(base, kTiSceneManager) + 0x1604, 4});
}

// MSTopMenu_SetupUI: party select's top menu. In the "Marshal" page 82005028 (+0xCC): the info
// anchor "0_DUMMY9" (+0x48/+0x4C, +0x50 = -1), +0x54 the current mission's data, the "Group1"
// node's +0x25C cleared (the node is found inside; a plain store), the row height +0x12C
// ("0_README"'s height * 820054B8), and the six menu items (+0x58 + 0x10 i: x, y, colour, text
// 0x2778 + i) from "0_DUMMY" down; Back Out (4) is grey when not allowed (+0x44). The arrow at
// "Arrow" (+0xD0, its place +0x11C/+0x120, the arrow system +0xD4, not on a submenu +0xD8).
// In the "World" page 8200506C (+0xDC): the submenu box "0_DUMMY2" (+0x108 x, y, w, h), its row
// step +0x118 (to "0_DUMMY4"), the animations "ASList.uia" (+0xE0, playing: +0xE4), and the two
// submenus' texts (+0xEC: 0x2738..0x273A with cursor +0xF8; +0x134: 0x2722, 0x2735, 0x2749,
// 0x275A with cursor +0x144).
void Native_MSTopMenu_SetupUI(PPCContext& ctx, u8* base) {
  const uint32_t menu = ctx.r3.u32;
  Frame frame(ctx, base, 0x90);
  const uint32_t texts = Load32(base, GM(ctx, base) + 0xC0);
  auto page_of = [&](uint32_t layer, uint32_t page) {
    return uint32_t(G(821F64F0, uint32_t(G(821F5B20, Load32(base, GM(ctx, base) + 0xE8), layer)), page));
  };
  Store32(base, menu + 0xCC, page_of(0x82005B58, 0x82005028));  // "Marshal"
  const uint32_t info = FindChild(ctx, base, Load32(base, menu + 0xCC), 0x820029B0);  // "0_DUMMY9"
  Store32(base, menu + 0x48, Load32(base, info + 0x1C));
  Store32(base, menu + 0x4C, Load32(base, info + 0x20));
  Store32(base, menu + 0x50, uint32_t(-1));
  Store32(base, menu + 0x54, Load32(base, Load32(base, Load32(base, Load32(base, GM(ctx, base) + 0xBC) + 0x7738) + 4) + 0x34) + 4);
  Store32(base, FindChild(ctx, base, Load32(base, menu + 0xCC), 0x8200274C) + 0x25C, 0);  // "Group1"
  const uint32_t readme = FindChild(ctx, base, Load32(base, menu + 0xCC), 0x82002404);  // "0_README"
  StoreF32(base, menu + 0x12C, Fmuls(LoadF32(base, readme + 0x48), LoadF32(base, 0x820054B8)));
  const uint32_t names = frame.At(0x50);
  for (uint32_t i = 0; i < 6; ++i) Store32(base, names + 4 * i, Text(ctx, base, texts, 0x2778 + i));
  const uint32_t first = FindChild(ctx, base, Load32(base, menu + 0xCC), 0x82002270);  // "0_DUMMY"
  const double x = LoadF32(base, first + 0x1C);
  double y = LoadF32(base, first + 0x20);
  for (uint32_t i = 0; i < 6; ++i) {
    const uint32_t item = menu + 0x58 + 0x10 * i;
    StoreF32(base, item, x);
    StoreF32(base, item + 4, y);
    Store32(base, item + 8, (Load32(base, menu + 0x44) == 0 && i == 4) ? 0xFF7F7F7Fu : 0xFFFFFFFFu);
    Store32(base, item + 0xC, Load32(base, names + 4 * i));
    y = Fadds(LoadF32(base, menu + 0x12C), y);
  }
  const uint32_t arrow_node = FindChild(ctx, base, Load32(base, menu + 0xCC), 0x82004FD0);  // "Arrow"
  Store32(base, menu + 0xD0, arrow_node);
  Store32(base, menu + 0x11C, Load32(base, arrow_node + 0x1C));
  Store32(base, menu + 0x120, Load32(base, arrow_node + 0x20));
  Store32(base, menu + 0xD4, Load32(base, GM(ctx, base) + 0x10C));
  ctx.r3.u64 = Load32(base, menu + 0xD4);
  ctx.f1.f64 = LoadF32(base, menu + 0x11C);
  ctx.f2.f64 = LoadF32(base, menu + 0x120);
  CallSet(ctx, base, 0x821600F0, sub_821600F0, kR3, kF1 | kF2);
  ctx.r3.u64 = Load32(base, menu + 0xD4);
  ctx.f1.f64 = LoadF32(base, kTiZeroF);
  CallSet(ctx, base, 0x821602B8, sub_821602B8, kR3, kF1);
  Store32(base, menu + 0xD8, 0);
  Store32(base, menu + 0xDC, page_of(0x82004E50, 0x8200506C));  // "World"
  const uint32_t box = FindChild(ctx, base, Load32(base, menu + 0xDC), 0x820023F8);  // "0_DUMMY2"
  Store32(base, menu + 0x108, Load32(base, box + 0x1C));
  Store32(base, menu + 0x10C, Load32(base, box + 0x20));
  Store32(base, menu + 0x110, Load32(base, box + 0x44));
  Store32(base, menu + 0x114, Load32(base, box + 0x48));
  const uint32_t second = FindChild(ctx, base, Load32(base, menu + 0xDC), 0x820022DC);  // "0_DUMMY4"
  StoreF32(base, menu + 0x118, Fsubs(LoadF32(base, second + 0x20), LoadF32(base, menu + 0x10C)));
  CallVirtual(ctx, base, Load32(base, menu + 0xDC), 0x24, 0x82005770);  // loads "ASList.uia"
  Store32(base, menu + 0xE0, Load32(base, Load32(base, menu + 0xDC) + 0x770));
  Store32(base, menu + 0xE4, uint32_t(G(821F66C8, Load32(base, menu + 0xE0), 3)));
  Store32(base, menu + 0xE8, 0);
  Store32(base, menu + 0x130, 0);
  for (uint32_t i = 0; i < 3; ++i) Store32(base, menu + 0xEC + 4 * i, Text(ctx, base, texts, 0x2738 + i));
  G(8212F320, menu + 0xF8, 3, 0);
  static constexpr uint32_t kDataItems[4] = {0x2722, 0x2735, 0x2749, 0x275A};
  for (uint32_t i = 0; i < 4; ++i) Store32(base, menu + 0x134 + 4 * i, Text(ctx, base, texts, kDataItems[i]));
  G(8212F320, menu + 0x144, 4, 0);
}
void W_MSTopMenu_SetupUI(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  const uint32_t menu = c.r3.u32;
  // Where the box is: loading its animations moves the nodes it was read from.
  const uint32_t layer = SePeekLayer(c, base, 0x82004E50, 0x8200506C);
  SbWatchNode(w, base, layer, 0x820023F8, 0x1C, 0x30);
  SbWatchNode(w, base, layer, 0x820022DC, 0x1C, 0x30);
  w.push_back({menu + 0x48, 0x70});
  w.push_back({menu + 0xCC, 0x2C});
  w.push_back({menu + 0x108, 0x1C});
  w.push_back({menu + 0x12C, 0x18});
}

// The cursor bar: a filled rectangle in the two cursor colours.
void TiDrawBar(PPCContext& ctx, u8* base, uint32_t drawer, double x, double y, double w, double h) {
  ctx.r3.u64 = drawer;
  ctx.r8.u64 = 0xFF643219;
  ctx.r9.u64 = 0x00643219;
  ctx.f1.f64 = x;
  ctx.f2.f64 = y;
  ctx.f3.f64 = w;
  ctx.f4.f64 = h;
  CallSet(ctx, base, 0x82179048, sub_82179048, kR3 | kR8 | kR9, kF1 | kF2 | kF3 | kF4);
}
// float(row) * step + top (fmadds), the row read as a signed word.
double TiRowAt(const u8* base, uint32_t row_at, uint32_t step_at, double top) {
  return double(float(std::fma(double(float(double(S32(Load32(base, row_at))))), double(LoadF32(base, step_at)), top)));
}

// MSTopMenu_DrawMenu(menu, active): the top menu. The page's background flag +0x510 cleared;
// with a submenu open its box (the "World" page) with the cursor bar (unless +0xE8) and its items
// centred in the animation's colour (+0xE4 +0x30): Mission Info's three (phases 4-6) or Data's
// four (7-9). Then "Group2" lit or dimmed (slots 0xC / 0x10) by `active`, the "Marshal" page, the
// bar at the cursor's item, the mission info line (+0x54, colour +0x50, drawn with mode 2), the
// seven item lines (grey when not active) and the arrow.
void Native_MSTopMenu_DrawMenu(PPCContext& ctx, u8* base) {
  const uint32_t menu = ctx.r3.u32, active = ctx.r4.u32;
  Frame frame(ctx, base, 0xF0);
  const uint32_t drawer = Load32(base, GM(ctx, base) + 4);
  G(82202190, Load32(base, menu + 0xCC));
  Store32(base, Load32(base, menu + 0xCC) + 0x510, 0);
  if (Load32(base, menu + 0xD8) != 0) {
    G(821FE0D8, Load32(base, menu + 0xDC));
    const uint32_t phase = Load32(base, menu + 0x3C);
    if (Load32(base, menu + 0xE8) == 0 && (phase == 4 || phase == 7)) {
      TiDrawBar(ctx, base, drawer, LoadF32(base, menu + 0x108),
                TiRowAt(base, menu + (phase == 4 ? 0xFC : 0x148), menu + 0x118, LoadF32(base, menu + 0x10C)),
                LoadF32(base, menu + 0x110), LoadF32(base, menu + 0x114));
    }
    const uint32_t colour = Load32(base, Load32(base, menu + 0xE4) + 0x30);
    const double x = double(float(std::fma(double(LoadF32(base, menu + 0x110)), double(LoadF32(base, 0x82000E0C)),
                                           double(LoadF32(base, menu + 0x108)))));  // the box's middle
    double y = LoadF32(base, menu + 0x10C);
    const uint32_t phase2 = Load32(base, menu + 0x3C);
    uint32_t items = 0, count = 0;
    if (phase2 == 4 || phase2 == 5 || phase2 == 6)
      items = menu + 0xEC, count = 3;
    else if (phase2 == 7 || phase2 == 8 || phase2 == 9)
      items = menu + 0x134, count = 4;
    for (uint32_t i = 0; i < count; ++i) {
      TiDrawText(ctx, base, drawer, Load32(base, items + 4 * i), colour, x, y, 1);
      y = Fadds(LoadF32(base, menu + 0x118), y);
    }
  }
  const uint32_t group = FindChild(ctx, base, Load32(base, menu + 0xCC), 0x8200260C);  // "Group2"
  CallVirtual(ctx, base, group, active != 0 ? 0xC : 0x10);
  G(821FE0D8, Load32(base, menu + 0xCC));
  GM(ctx, base);
  const uint32_t page = uint32_t(G(821F64F0, uint32_t(G(821F5B20, Load32(base, GM(ctx, base) + 0xE8), 0x82005B58)), 0x82005028));
  const uint32_t first = FindChild(ctx, base, page, 0x82002270);  // "0_DUMMY"
  TiDrawBar(ctx, base, drawer, LoadF32(base, first + 0x1C), TiRowAt(base, menu + 0x30, menu + 0x12C, LoadF32(base, first + 0x20)),
            LoadF32(base, first + 0x44), LoadF32(base, menu + 0x12C));
  Store32(base, drawer + 0x38, 2);
  TiDrawText(ctx, base, drawer, Load32(base, menu + 0x54), Load32(base, menu + 0x50), LoadF32(base, menu + 0x48),
             LoadF32(base, menu + 0x4C));
  Store32(base, drawer + 0x38, 1);
  for (uint32_t i = 0; i < 7; ++i) {
    const uint32_t item = menu + 0x58 + 0x10 * i;  // x, y, colour, text
    TiDrawText(ctx, base, drawer, Load32(base, item + 0xC), active != 0 ? Load32(base, item + 8) : 0xFF7F7F7Fu,
               LoadF32(base, item), LoadF32(base, item + 4));
  }
  G(820EB138, Load32(base, menu + 0xD4));
}
void W_MSTopMenu_DrawMenu(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  w.push_back({Load32(base, c.r3.u32 + 0xCC) + 0x510, 4});
  w.push_back({Load32(base, kTiGlobalManager + 4) + 0x38, 4});
}

// ================================================================================================
// MSTopMenu_Update(menu, f1 dt): party select's top menu.
// ================================================================================================

constexpr uint32_t kTiGroup = 0x82001F28;  // "Group": the submenu box's animation

// The arrow (+0xD4) helpers: its time reset, and its place x, row * step + top (f2) set or glided to.
void TiArrowTime(PPCContext& ctx, u8* base, uint32_t menu, uint32_t slot, double t) {
  ctx.r3.u64 = Load32(base, menu + 0xD4);
  ctx.f1.f64 = t;
  CallSet(ctx, base, slot == 0 ? 0x821602B8 : (slot == 1 ? 0x821602C8 : 0x82160180),
          slot == 0 ? sub_821602B8 : (slot == 1 ? sub_821602C8 : sub_82160180), kR3, kF1);
}
void TiArrowPlace(PPCContext& ctx, u8* base, uint32_t menu, double x, double y, bool glide) {
  ctx.r3.u64 = Load32(base, menu + 0xD4);
  ctx.f1.f64 = x;
  ctx.f2.f64 = y;
  if (!glide) return void(CallSet(ctx, base, 0x821600F0, sub_821600F0, kR3, kF1 | kF2));
  ctx.f3.f64 = LoadF32(base, 0x82000E88);  // 0.2 s
  CallSet(ctx, base, 0x82160190, sub_82160190, kR3, kF1 | kF2 | kF3);
}
// The arrow's place in the menu (x +0x11C, the cursor row +0x30, step +0x12C, top +0x120).
double TiMenuRowY(const u8* base, uint32_t menu) { return TiRowAt(base, menu + 0x30, menu + 0x12C, LoadF32(base, menu + 0x120)); }

// The submenu box animation (+0xE0) of "Group" restarted with `mode` (3 opens, 4 closes ...),
// playing (+0xE4), for menu item 2 (Mission Info, next phase 5) or 3 (Data, 8).
void TiOpenSubmenu(PPCContext& ctx, u8* base, uint32_t menu, uint32_t next, uint32_t mode) {
  PlayCue(ctx, base, kCueOk);
  Store32(base, menu + 0x40, next);
  Store32(base, menu + 0xE8, 1);
  G(821F7720, Load32(base, menu + 0xE0), mode, kTiGroup);
  ctx.r3.u64 = Load32(base, menu + 0xE0);
  ctx.r5.u64 = kTiGroup;
  ctx.f1.f64 = LoadF32(base, kTiZeroF);
  CallSet(ctx, base, 0x821F6FF8, sub_821F6FF8, kR3 | kR5, kF1);
  ctx.r3.u64 = Load32(base, menu + 0xE0);
  ctx.r5.u64 = kTiGroup;
  ctx.r6.u64 = 0;
  ctx.f1.f64 = LoadF32(base, kTiZeroF);
  CallSet(ctx, base, 0x821F7150, sub_821F7150, kR3 | kR5 | kR6, kF1);
  Store32(base, menu + 0xE4, uint32_t(G(821F66C8, Load32(base, menu + 0xE0), mode)));
  Store32(base, menu + 0x130, 1);
  G(82160168, Load32(base, menu + 0xD4));
  TiArrowTime(ctx, base, menu, 2, LoadF32(base, kTiZeroF));
  TiArrowTime(ctx, base, menu, 0, LoadF32(base, kTiZeroF));
}
// The box animation stepped (`closing`: 1), the box's place (+0x108) and the arrow's place in it
// (+0x124) read again from the "World" page.
void TiStepSubmenuBox(PPCContext& ctx, u8* base, uint32_t menu, double dt, uint32_t closing) {
  ctx.r3.u64 = Load32(base, menu + 0xE0);
  ctx.r5.u64 = kTiGroup;
  ctx.r6.u64 = closing;
  ctx.f1.f64 = dt;
  Store32(base, menu + 0xE8, uint32_t(CallSet(ctx, base, 0x821F7150, sub_821F7150, kR3 | kR5 | kR6, kF1)));
  const uint32_t box = FindChild(ctx, base, Load32(base, menu + 0xDC), 0x820023F8);  // "0_DUMMY2"
  Store32(base, menu + 0x108, Load32(base, box + 0x1C));
  Store32(base, menu + 0x10C, Load32(base, box + 0x20));
  const uint32_t arrow = FindChild(ctx, base, Load32(base, menu + 0xDC), 0x82004FD0);  // "Arrow"
  Store32(base, menu + 0x124, Load32(base, arrow + 0x1C));
  Store32(base, menu + 0x128, Load32(base, arrow + 0x20));
}
void TiUpdateArrowGlide(PPCContext& ctx, u8* base, uint32_t menu, double dt) {
  ctx.r3.u64 = Load32(base, menu + 0xD4);
  ctx.r5.u64 = 0;
  ctx.f1.f64 = dt;
  Store32(base, menu + 0x130, uint32_t(CallSet(ctx, base, 0x82160208, sub_82160208, kR3 | kR5, kF1)));
}
// A child screen takes over (phase 3) after a wipe.
void TiMenuEnter(PPCContext& ctx, u8* base, uint32_t menu, uint32_t child) {
  G(821752C0, menu, child);
  Store32(base, menu + 0x40, 3);
}

// Phases: 1 the menu: A on Party Select opens the party list, Mission Info the mission detail,
// Equip and Data open their submenus (5 / 8 while the box opens, then 4 / 7), Back Out asks to
// retreat, Sortie (or Start) asks to start the battle; B asks to retreat. 2 and 3 run a child
// screen. In a submenu (4 Equip: formation, formation, equipment; 7 Data: save, load, options,
// quit) B closes it (6 / 9 while the box closes, back to 1) and A opens the item's screen; quitting
// asks first (callback MSTopMenu_OnQuitConfirm). While a message box is open only the arrow runs
// and +0x154 is set, which skips the next frame.
void Native_MSTopMenu_Update(PPCContext& ctx, u8* base) {
  const uint32_t menu = ctx.r3.u32;
  const double dt = ctx.f1.f64;
  Frame frame(ctx, base, 0xA0);
  const uint32_t input = Load32(base, GM(ctx, base));
  if (Load32(base, menu + 0x3C) != Load32(base, menu + 0x40)) Store32(base, menu + 0x3C, Load32(base, menu + 0x40));
  if (Load32(base, Load32(base, GM(ctx, base) + 0xF8) + 0x578) != 0) {
    if (Load32(base, menu + 0xD4) != 0) TiArrowTime(ctx, base, menu, 1, dt);
    Store32(base, menu + 0x154, 1);
    return;
  }
  auto scene_shown = [&](uint32_t on) { Store32(base, Load32(base, kTiSceneManager) + 0x1604, on); };
  auto wipe = [&] { G(820DD580, Load32(base, kTiWipe), 8); };
  const uint32_t phase = Load32(base, menu + 0x3C);
  if (Load32(base, menu + 0x154) != 0) {
  } else if (phase == 1) {
    ctx.r3.u64 = menu + 0x2C;
    ctx.f1.f64 = dt;
    uint32_t moved = uint32_t(CallSet(ctx, base, 0x8212F340, sub_8212F340, kR3, kF1));
    bool force = false;
    if (G(820C70E0, input, kButtonA, 0) != 0) {
      switch (Load32(base, menu + 0x30)) {
        case 0:  // Party Select
          wipe();
          G(8215C468, Load32(base, 0x825E21B0));
          G(821752C0, menu, Load32(base, 0x825E21B0));
          scene_shown(0);
          Store32(base, menu + 0x40, 3);
          break;
        case 1:  // Mission Info
          Store32(base, Load32(base, kTiStage) + 0x50, 1);
          G(82162AC0, Load32(base, 0x825E2204), 2, Load32(base, Load32(base, GM(ctx, base) + 0xBC) + 0x7738));
          Store32(base, menu + 0x40, 3);
          Store32(base, menu + 0x14, Load32(base, 0x825E2204));
          break;
        case 2: TiOpenSubmenu(ctx, base, menu, 5, 3); break;
        case 3: TiOpenSubmenu(ctx, base, menu, 8, 4); break;
        case 4: G(8215EE80, menu); break;
        case 5:
          G(8215BA28, menu);
          Store32(base, menu + 0x40, 10);
          scene_shown(1);
          break;
      }
    } else if (G(820C70E0, input, kButtonB, 0) != 0) {
      G(8215EE80, menu);
      force = true;
    } else if (G(820C70E0, input, 2, 0) != 0) {  // Start: sortie
      G(8215BA28, menu);
      Store32(base, menu + 0x40, 10);
      moved = 1;
      scene_shown(1);
    }
    if (force || moved != 0) {
      TiArrowTime(ctx, base, menu, 0, LoadF32(base, kTiZeroF));
      TiArrowPlace(ctx, base, menu, LoadF32(base, menu + 0x11C), TiMenuRowY(base, menu), false);
    }
    TiArrowTime(ctx, base, menu, 1, dt);
  } else if (phase == 2 || phase == 3) {
    ctx.r3.u64 = menu;
    ctx.f1.f64 = dt;
    CallSet(ctx, base, 0x821752D0, sub_821752D0, kR3, kF1);
  } else if (phase == 5 || phase == 8) {  // the submenu box opens
    Store32(base, menu + 0xD8, 1);
    if (Load32(base, menu + 0xE8) == 0 && Load32(base, menu + 0x130) == 0) {
      Store32(base, menu + 0x40, phase == 5 ? 4 : 7);
    } else {
      TiStepSubmenuBox(ctx, base, menu, dt, 0);
      const double top = LoadF32(base, menu + 0x128);
      const uint32_t now = Load32(base, menu + 0x3C);
      if (now == 5 || now == 8)
        TiArrowPlace(ctx, base, menu, LoadF32(base, menu + 0x124),
                     TiRowAt(base, menu + (now == 5 ? 0xFC : 0x148), menu + 0x118, top), true);
      TiUpdateArrowGlide(ctx, base, menu, dt);
    }
  } else if (phase == 6 || phase == 9) {  // it closes
    if (Load32(base, menu + 0xE8) == 0 && Load32(base, menu + 0x130) == 0) {
      Store32(base, menu + 0xD8, 0);
      Store32(base, menu + 0x40, 1);
    } else {
      TiStepSubmenuBox(ctx, base, menu, dt, 1);
      TiUpdateArrowGlide(ctx, base, menu, dt);
    }
  } else if (phase == 4 || phase == 7) {  // in a submenu
    ctx.r3.u64 = menu + (phase == 4 ? 0xF8 : 0x144);
    ctx.f1.f64 = dt;
    if (CallSet(ctx, base, 0x8212F340, sub_8212F340, kR3, kF1) != 0) {
      TiArrowTime(ctx, base, menu, 0, LoadF32(base, kTiZeroF));
      const uint32_t now = Load32(base, menu + 0x3C);
      if (now == 4 || now == 7)
        TiArrowPlace(ctx, base, menu, LoadF32(base, menu + 0x124),
                     TiRowAt(base, menu + (now == 4 ? 0xFC : 0x148), menu + 0x118, LoadF32(base, menu + 0x128)), false);
    }
    TiArrowTime(ctx, base, menu, 1, dt);
    if (G(820C70E0, input, kButtonB, 0) != 0) {  // close the submenu; the arrow glides back
      const uint32_t now = Load32(base, menu + 0x3C);
      if (now == 4) Store32(base, menu + 0x40, 6);
      else if (now == 7) Store32(base, menu + 0x40, 9);
      Store32(base, menu + 0xE8, 1);
      Store32(base, menu + 0x130, 1);
      TiArrowTime(ctx, base, menu, 0, LoadF32(base, kTiZeroF));
      G(82160168, Load32(base, menu + 0xD4));
      TiArrowPlace(ctx, base, menu, LoadF32(base, menu + 0x11C), TiMenuRowY(base, menu), true);
      TiArrowTime(ctx, base, menu, 2, LoadF32(base, kTiZeroF));
    } else if (G(820C70E0, input, kButtonA, 0) != 0) {
      const uint32_t now = Load32(base, menu + 0x3C);
      if (now == 4) {
        scene_shown(0);
        const uint32_t item = Load32(base, menu + 0xFC);
        if (item <= 1) {  // the formation screen, mode 0 / 1
          wipe();
          G(82136F48, Load32(base, 0x825E2138), 1, item);
          TiMenuEnter(ctx, base, menu, Load32(base, 0x825E2138));
        } else if (item == 2) {  // equipment
          wipe();
          G(821465C0, Load32(base, 0x825E215C), 1);
          TiMenuEnter(ctx, base, menu, Load32(base, 0x825E215C));
        }
      } else if (now == 7) {
        scene_shown(0);
        const uint32_t item = Load32(base, menu + 0x148);
        if (item <= 1) {  // save (0) or load (1): SLCheckDevice
          wipe();
          G(821682B8, Load32(base, 0x825E2210), 1, item);
          TiMenuEnter(ctx, base, menu, Load32(base, 0x825E2210));
        } else if (item == 2) {  // options
          wipe();
          G(82163C50, Load32(base, 0x825E2208));
          G(82163BB8, Load32(base, 0x825E2208), 3);
          TiMenuEnter(ctx, base, menu, Load32(base, 0x825E2208));
        } else if (item == 3) {  // quit: "Yes" / "No" and the question 0x278F
          scene_shown(1);
          const uint32_t texts = frame.At(0x50);
          Store32(base, texts, Text(ctx, base, Load32(base, GM(ctx, base) + 0xC0), 0x3F0));
          Store32(base, texts + 4, Text(ctx, base, Load32(base, GM(ctx, base) + 0xC0), 0x3EF));
          const uint32_t question = Text(ctx, base, Load32(base, GM(ctx, base) + 0xC0), 0x278F);
          const uint32_t box = uint32_t(G(820D8D38, Load32(base, GM(ctx, base) + 0xF8), 2, texts, 0x8215EAA0, menu, question));
          G(820D76E8, box, 1);
        }
      }
    }
  }
  Store32(base, menu + 0x154, 0);
}
void W_MSTopMenu_Update(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  w.push_back({c.r3.u32, 0x158});  // all of it: the cursors are moved by their own functions
  w.push_back(MessageBoxFlag(base));
  w.push_back({Load32(base, kTiSceneManager) + 0x1604, 4});
  w.push_back({Load32(base, kTiStage) + 0x50, 4});
}

void W_LogoStage_Update(std::vector<Range>& w, const PPCContext& c, const u8*) {
  w.push_back({c.r3.u32, 0x18});
  w.push_back({kTiLoader, 4});  // made here
}

// MSSceneManager_UnloadModel (8215D648): (manager, object): takes a character's body (+0x94), head
// (+0x98) and base (+0x90) models off the object and lets each go: the resource manager drops what
// it is made from (slot 0x3C), the model is released (its slot 0x18, then slot 0x34) and the slot
// in the effect list [GM+8] freed.
void Native_MSSceneManager_UnloadModel(PPCContext& ctx, u8* base) {
  const uint32_t object = ctx.r4.u32;
  Frame frame(ctx, base, 0xE0);
  if (Load32(base, object + 0x90) == 0) return;
  const uint32_t zero = frame.At(0x60);
  for (uint32_t i = 0; i < 3; ++i) Store32(base, zero + 4 * i, Load32(base, kTiZeroF));
  Store32(base, zero + 0xC, 0);
  G(8211CD68, object, zero);
  struct Part {
    uint32_t slot, model, source;
  };
  const auto part = [&](uint32_t at) {
    const uint32_t slot = Load32(base, object + at);
    // With no model the original takes an unset stack word, and never uses it.
    return Part{slot, slot != 0 ? Load32(base, slot + 0x1C) : 0, slot != 0 ? Load32(base, slot + 0x18) : 0};
  };
  const Part body = part(0x94), head = part(0x98), whole = part(0x90);
  const uint32_t parts = object + 0x50;
  G(82120E50, parts);
  const auto release = [&](const Part& p) {
    CallVirtual(ctx, base, Load32(base, kResources), 0x3C, p.source);
    CallVirtual(ctx, base, p.model, 0x18);
    CallVirtual(ctx, base, Load32(base, kResources), 0x34, p.model);
    G(821233B0, Load32(base, GM(ctx, base) + 8), p.slot);
  };
  if (body.slot != 0) {
    G(82120C58, parts, 0);
    release(body);
  }
  if (head.slot != 0) {
    G(82120C80, parts, 0);
    release(head);
  }
  if (whole.slot != 0) {
    G(820D7508, object, 0);
    release(whole);
  }
}
void W_MSSceneManager_UnloadModel(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  w.push_back({c.r4.u32 + 0x90, 0xC});  // cleared by the calls that take the models off
  for (uint32_t at : {0x90u, 0x94u, 0x98u}) {
    const uint32_t slot = Load32(base, c.r4.u32 + at);
    if (slot == 0) continue;
    w.push_back({slot + 0x18, 8});
    WatchTable(w, Load32(base, slot + 0x1C));
  }
}

// MarshalingStage_Load (8215B420): the party select stage. The loading screen runs while it loads the
// placed characters of the mission's battle ("%d.CPN"), the archive 04162.xaf with the scene
// 416200.SCN, the characters' models, the "Marshal" UI, the banners and the menu; then the sounds
// and the music (database +0x37C0). The members the battle fixes are in the party from the start (+0x14,
// count +0x10 of at most 6). Last the progress is copied to the database's save image.
void W_MarshalingStage_Load(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  w.push_back({c.r3.u32 + 0x10, 0x20});
  w.push_back({c.r3.u32 + 0x48, 4});
  w.push_back({Load32(base, kEvFiles) + 0x224, 8});
}
void Native_MarshalingStage_Load(PPCContext& ctx, u8* base) {
  const uint32_t stage = ctx.r3.u32;
  constexpr uint32_t kRenderer = 0x825E1800;
  Frame frame(ctx, base, 0x260);
  const uint32_t banners = frame.At(0x50), music = frame.At(0x100), path = frame.At(0x110);
  const auto files = [&] { return Load32(base, kEvFiles); };
  const auto loader = [&] { return Load32(base, kEvLoader); };
  const auto actors = [&] { return Load32(base, GM(ctx, base) + 0xB4); };
  G(82179A48, Load32(base, kRenderer));
  if (const uint32_t owner = Load32(base, files() + 0x228); owner != 0 && owner != stage) {
    Store32(base, files() + 0x224, 0);
  } else {
    Store32(base, files() + 0x228, stage);
    Store32(base, files() + 0x224, 1);
  }
  const uint32_t campaign = uint32_t(G(82131718, Load32(base, 0x825E2120)));
  {
    const uint32_t from = files();
    const uint32_t cpn = uint32_t(CallVirtual(ctx, base, from, 0x50, uint32_t(G(82173CA0, campaign, 0x8200208C))));
    if (cpn != 0) {
      G(82129128, actors(), cpn);
      CallVirtual(ctx, base, files(), 0x54, cpn);
    }
  }
  CallPure(ctx, base, 0x82209E00, sub_82209E00, path, 0x820020BC, 0x1042);  // "%05d.xaf"
  const uint32_t archive = uint32_t(G(8217AC00, loader(), path));
  G(820C6300, files(), archive);
  {
    const uint32_t from = files();
    const uint32_t scn = uint32_t(CallVirtual(ctx, base, from, 0x50, uint32_t(G(82173CF8, 416200, 0x82001E90))));
    if (scn != 0) {
      G(82173C48, scn);
      G(820FC2F8, Load32(base, stage + 8) + 0x10, scn);
      CallVirtual(ctx, base, files(), 0x54, scn);
    }
  }
  G(8217A6B0, loader(), archive);
  Store32(base, stage + 0x10, 6);
  G(82128F28, actors(), stage + 0x10, stage + 0x14);
  Store32(base, stage + 0x2C, 0);
  Store32(base, stage + 0x48, uint32_t(G(82128EC8, actors())));
  G(8215DCB8, Load32(base, stage + 8));
  {
    const uint32_t to = files();
    G(820C6300, to, uint32_t(G(8217A7B8, loader(), 4)));
  }
  G(821F5E80, Load32(base, GM(ctx, base) + 0xE8), 0x82005B58);  // "Marshal"
  static constexpr uint32_t kBanners[41] = {1,   5,   6,   15,  16,  41,  42,  43,  60,  61,  63,
                                            74,  75,  113, 152, 231, 232, 233, 234, 235, 236, 237,
                                            239, 240, 241, 242, 243, 244, 245, 246, 247, 248, 249,
                                            250, 251, 253, 254, 255, 256, 257, 258};
  for (uint32_t i = 0; i < 41; ++i) Store32(base, banners + 4 * i, kBanners[i]);
  G(820DCC40, Load32(base, GM(ctx, base) + 0x114), banners, 41);
  G(820DD098, Load32(base, GM(ctx, base) + 0x114));
  G(8215EC30, Load32(base, 0x825E21B8));
  if (Load32(base, files() + 0x228) == stage) {
    Store32(base, files() + 0x228, 0);
    Store32(base, files() + 0x224, 0);
  }
  G(82179AD8, Load32(base, kRenderer));
  G(82173D78);
  G(8217CF60, Load32(base, kAudio), 0x820020E4);  // "5020010"
  G(8217D098, Load32(base, kAudio));
  const uint32_t music_id = Load32(base, Load32(base, GM(ctx, base) + 0xC0) + 0x37C0);
  CallPure(ctx, base, 0x82209E00, sub_82209E00, music, 0x82003400, music_id);  // "%07i"
  G(8217D410, Load32(base, kAudio), music);
  G(820C8BA0, Load32(base, GM(ctx, base) + 0xC0), 5);
  const uint32_t progress = Load32(base, GM(ctx, base) + 0xC4);
  CallPure(ctx, base, 0x8220A910, sub_8220A910, Load32(base, GM(ctx, base) + 0xC0) + 4, progress != 0 ? progress + 4 : 0,
           0x3798);
}
