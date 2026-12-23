// leafgen: calls only.
// sf3 - part of src/hooks/sf3_worldmap.cpp (included inside its namespace): see there.
// Events, missions and the world map stage: 8212EE40..82136528. The objects (layouts in NOTES.md and
// names_A_notes.md):
//   [825E2118] CameraCtrl, the world map camera (0xA0 bytes)
//   [825E211C] EventManager ([GlobalManager+B8]): EVENT\*.XML, conditions and actions
//   [825E2120] MissionManager ([GlobalManager+BC]): MISSION\MISSION.XML, the jobs on offer
//   [825E2124] NationWar: the armies' wars between months and their screens
//   [825E2128] WorldMapStage, [825E212C] WorldSceneManager (the 3D map), [825E2134] the 2D map data

}  // namespace

#define SF3_GUEST(symbol) extern "C" void symbol(PPCContext& __restrict, u8*);
SF3_GUEST(sub_820C6300)  // Files_Release (files, group)
SF3_GUEST(sub_820C70E0)  // Input_IsPressed (input, button, 3)
SF3_GUEST(sub_820C7D68)  // ([GM+18]: scene file part)
SF3_GUEST(sub_820C8708)  // ([GM+1C]: scene file part)
SF3_GUEST(sub_820C8AF0)  // Game_StoryStage: the s16 at progress block +6
SF3_GUEST(sub_820C8B18)  // Game_Month ([GM+C0])
SF3_GUEST(sub_820C8BD8)  // Game_Value147E: the s16 at progress block +147E
SF3_GUEST(sub_820C8E28)  // Game_ArmyFlag(data, army): Progress_ArmyFlag(army - 1)
SF3_GUEST(sub_820C8F00)  // (game data: set a pair (a, b))
SF3_GUEST(sub_820C8F70)  // Characters_Count ([GM+C0])
SF3_GUEST(sub_820C8FE0)  // Characters_At ([GM+C0], index)
SF3_GUEST(sub_820C9028)  // Game_FindCharacter(data, id): the character's status record, or 0
SF3_GUEST(sub_820C9368)  // Characters_Name ([GM+C0], char id)
SF3_GUEST(sub_820C93F8)  // Classes_Name ([GM+C0], class)
SF3_GUEST(sub_820C9700)  // Nations_Name ([GM+C0], nation)
SF3_GUEST(sub_820C9770)  // Text_Get ([GM+C0], id)
SF3_GUEST(sub_820C9CB8)  // Nations_Entry ([GM+C0], index)
SF3_GUEST(sub_820CA490)  // (entry list at [GM+C0]+3834: find(id))
SF3_GUEST(sub_820CA560)  // (entry list at [GM+C0]+3834: set(id, 1))
SF3_GUEST(sub_820CAA90)  // Progress_RegionOwnerAt (block, region): the owner byte
SF3_GUEST(sub_820CAD58)  // Progress_CellSeen
SF3_GUEST(sub_820CAD88)  // Progress_ArmyFlag(block, army - 1)
SF3_GUEST(sub_820CADE0)  // Progress_ArmyValueA
SF3_GUEST(sub_820CAE08)  // Progress_AddArmyValueA
SF3_GUEST(sub_820CAE58)  // Progress_ArmyValueB
SF3_GUEST(sub_820CAEA0)  // Progress_AddArmyValueB
SF3_GUEST(sub_820CAEF8)  // Progress_SetEFC(block, a, b, mode)
SF3_GUEST(sub_820CCFA8)  // EffectManager_Get (manager, effect id): a free preloaded effect, or 0
SF3_GUEST(sub_820CD160)  // EffectManager_Preload(effect id, 0)
SF3_GUEST(sub_820CD1C8)  // EffectManager_Finish ([825E1804])
SF3_GUEST(sub_820D1758)  // CharStatus_SetNation
SF3_GUEST(sub_820D1A40)  // CharStatus_CharId
SF3_GUEST(sub_820D1A60)  // CharStatus_Order
SF3_GUEST(sub_820D1AA0)  // CharStatus_Class
SF3_GUEST(sub_820D1FD8)  // CharStatus_Resistance (status, k)
SF3_GUEST(sub_820D20D8)  // CharStatus_Attribute (status, k)
SF3_GUEST(sub_820D2AA0)  // CharStatus_MaxHp
SF3_GUEST(sub_820D2B10)  // CharStatus_MaxSp
SF3_GUEST(sub_820D36C0)  // Nations_Update ([GM+E0]): before the month's jobs and wars
SF3_GUEST(sub_820D3840)  // Nations_TransferTerritory ([GM+E0], loser, winner)
SF3_GUEST(sub_820D38C0)  // Nation_TierOf ([GM+E0], army)
SF3_GUEST(sub_820D4328)  // (the stage objects' draw, [GM+DC])
SF3_GUEST(sub_820D4538)  // (event action 0xF: (id, 1))
SF3_GUEST(sub_820D8F58)  // FlagEntries_Set(flags, id, 1)
SF3_GUEST(sub_820D8FD8)  // FlagEntries_Get(flags, id)
SF3_GUEST(sub_820DBB68)  // Sprite_Draw (r5 sprite, r6 colour, r7 align, f1 x, f2 y, f3 w, f4 h)
SF3_GUEST(sub_820DCC40)  // Banners_Load ([GM+114], ids, count)
SF3_GUEST(sub_820DD098)  // Banners_Finish ([GM+114])
SF3_GUEST(sub_820DD580)  // UIFade_Start ([825E1FB8], kind)
SF3_GUEST(sub_820DE2B0)  // UIHelpBar_Draw (bar, pairs, count)
SF3_GUEST(sub_820F2530)  // Terrain_TileToWorld (terrain, x, y, out)
SF3_GUEST(sub_820FBDF0)  // SceneManager_Finish (stage scene)
SF3_GUEST(sub_820FC2F8)  // SceneManager_LoadScn (stage scene, file)
SF3_GUEST(sub_820FC360)  // SceneManager_Constructor (the 3D scene base)
SF3_GUEST(sub_82123970)  // SkillXml_Name
SF3_GUEST(sub_82123978)  // SkillXml_FirstChild
SF3_GUEST(sub_82123980)  // SkillXml_NextChild
SF3_GUEST(sub_821239A0)  // SkillXml_Children
SF3_GUEST(sub_821239F0)  // SkillXml_ForEachChild(node, callback, user)
SF3_GUEST(sub_82123A88)  // SkillXml_ReadInt(node, name, out)
SF3_GUEST(sub_82123B10)  // SkillXml_ReadEnum(node, name, out)
SF3_GUEST(sub_82123BA8)  // SkillXml_CountChildren
SF3_GUEST(sub_821248D0)  // SkillXml_ReadString(node, name, out, max chars, out length)
SF3_GUEST(sub_82128C50)  // Map_CollectAreaTiles(max, count out, tiles out, area id)
SF3_GUEST(sub_8212EDE0)  // AreaIndicator_Free
SF3_GUEST(sub_8212EE40)  // AreaIndicator_ReadAreas
SF3_GUEST(sub_8212F320)  // ListCursor_Init (cursor, count, index)
SF3_GUEST(sub_8212F4E0)  // ScrollList_Next (list, wrap)
SF3_GUEST(sub_8212F558)  // ScrollList_Prev (list, wrap)
SF3_GUEST(sub_8212FCB0)  // CameraCtrl_ApplyToCamera
SF3_GUEST(sub_8212FFA8)  // CameraCtrl_ApplyIfActive
SF3_GUEST(sub_8212FFD0)  // CameraCtrl_Activate
SF3_GUEST(sub_8212FFF0)  // Events_StoreToProgress
SF3_GUEST(sub_821303B0)  // EventManager_EvalAnyUntilEnd
SF3_GUEST(sub_82130420)  // EventManager_RunAction
SF3_GUEST(sub_821308F8)  // EventManager_EvalCondition
SF3_GUEST(sub_82130C10)  // EventManager_EvalAllUntilEnd
SF3_GUEST(sub_82130E38)  // EventManager_TryEvent
SF3_GUEST(sub_82131060)  // Missions_StoreToProgress
SF3_GUEST(sub_821310C8)  // MissionManager_ClearJobGroups
SF3_GUEST(sub_821312E8)  // MissionManager_SetJobGroupA
SF3_GUEST(sub_821312F8)  // MissionManager_SetJobGroupB
SF3_GUEST(sub_82131308)  // MissionManager_SetJobGroupC
SF3_GUEST(sub_82131318)  // MissionManager_UnlockMission
SF3_GUEST(sub_82131368)  // MissionManager_SetMissionDone
SF3_GUEST(sub_821313B0)  // MissionManager_IsMissionCleared
SF3_GUEST(sub_82131400)  // MissionManager_IsCurrentMission
SF3_GUEST(sub_82131428)  // MissionManager_CampaignFlagAIfCurrent
SF3_GUEST(sub_82131470)  // MissionManager_CampaignFlagBIfCurrent
SF3_GUEST(sub_821314B0)  // MissionManager_CanArmyOfferJobs
SF3_GUEST(sub_821317D0)  // MissionManager_ReadMission
SF3_GUEST(sub_82131C08)  // MissionManager_GenerateRandomJobs
SF3_GUEST(sub_82131D68)  // MissionManager_GenerateArmyJobs
SF3_GUEST(sub_82131E98)  // MissionManager_GenerateStoryJobs
SF3_GUEST(sub_82132008)  // MissionManager_GenerateJobsFromList
SF3_GUEST(sub_821324A0)  // NationWar_PickWeightedArmy
SF3_GUEST(sub_821325E0)  // NationWar_AddBattle (war, defender, attacker, ?, defender falls, ?)
SF3_GUEST(sub_82132648)  // NationWar_AddPlayerMissionResult
SF3_GUEST(sub_82132730)  // NationWar_AttackRandomNation
SF3_GUEST(sub_82132868)  // NationWar_RandomSkirmishes
SF3_GUEST(sub_82132B60)  // NationWar_Army ([825E2124], army): its entry
SF3_GUEST(sub_82132BA0)  // NationWar_BindUiNodes
SF3_GUEST(sub_82132F28)  // NationWar_SetupBattleText
SF3_GUEST(sub_821331D8)  // NationWar_ShowWinner
SF3_GUEST(sub_821332B8)  // NationWar_LoadRuinTextures (war, nation): below
SF3_GUEST(sub_82133478)  // NationWar_ReleaseRuinTextures
SF3_GUEST(sub_82133998)  // NationWar_LoadUi
SF3_GUEST(sub_82133B60)  // NationWar_UpdatePhase
SF3_GUEST(sub_82134FD0)  // WorldSceneManager_LoadScene
SF3_GUEST(sub_82135468)  // WorldSceneManager_FocusNation
SF3_GUEST(sub_82135500)  // WorldSceneManager_PlayConquest
SF3_GUEST(sub_82135700)  // WS2DMap_NationRegionCentres (map, nation, xs, ys, count)
SF3_GUEST(sub_82135758)  // WS2DMap_Load
SF3_GUEST(sub_82135B28)  // WS2DMap_SetNationHighlight
SF3_GUEST(sub_82135BA8)  // WS2DMap_SetAllHighlights
SF3_GUEST(sub_82135BE8)  // WS2DMap_TransferRegions
SF3_GUEST(sub_82135C28)  // WS2DMap_Draw
SF3_GUEST(sub_82135FC0)  // WS2DMap_UpdateNationColours
SF3_GUEST(sub_821360F0)  // WS2DMap_ApplyColours
SF3_GUEST(sub_82158F50)  // WSWorldMapFlow_Start
SF3_GUEST(sub_82173948)  // Random_Float(min f1, max f2): a random float in [min, max)
SF3_GUEST(sub_82173C48)  // (scene file prepare)
SF3_GUEST(sub_82173CF8)  // (scene file name: id, extension)
SF3_GUEST(sub_82173D78)  // (after loading)
SF3_GUEST(sub_82174C40)  // SceneList_Add ([825E2344], scene root)
SF3_GUEST(sub_82175450)  // Memory_Alloc
SF3_GUEST(sub_821762E8)  // Effect_Create (effect id)
SF3_GUEST(sub_82176368)  // Effect_GetPosition (out, effect node): its world position
SF3_GUEST(sub_82176720)  // Effect_Start (effect, position, loop)
SF3_GUEST(sub_821788B8)  // Font_DrawText (r3 drawer, r6 text, r7, r8 colour, f1-f8 position, scale, size)
SF3_GUEST(sub_82179A48)  // (load start, [GM+FC])
SF3_GUEST(sub_82179AD8)  // (load end, [GM+FC])
SF3_GUEST(sub_8217A6B0)  // Loader_Release ([825E17F8], archive)
SF3_GUEST(sub_8217A780)  // Loader_IsIdle ([825E17F8])
SF3_GUEST(sub_8217A7B8)  // Loader_Group ([825E17F8], kind)
SF3_GUEST(sub_8217AC00)  // Loader_LoadArchive ([825E17F8], path)
SF3_GUEST(sub_8217CF60)  // Sf3Audio_LoadSfx ([825E2834], name)
SF3_GUEST(sub_8217D098)  // Sf3Audio_LoadSfxWav
SF3_GUEST(sub_8217D238)  // Sf3Audio_PlayCue
SF3_GUEST(sub_8217D410)  // Sf3Audio_PlayBgmWma ([825E2834], name)
SF3_GUEST(sub_821815B8)  // (heap check)
SF3_GUEST(sub_82187018)  // D3DDevice_SetSrcBlend
SF3_GUEST(sub_821870A8)  // D3DDevice_SetDestBlend
SF3_GUEST(sub_82187588)  // D3DDevice_SetZEnable
SF3_GUEST(sub_821875C8)  // D3DDevice_SetZWriteEnable
SF3_GUEST(sub_821F5B20)  // UIScene_FindLayer (scenes, name)
SF3_GUEST(sub_821F5E80)  // UIScene_LoadLayers ([GM+E8], name)
SF3_GUEST(sub_821F64F0)  // UILayer_FindChild (layer, name)
SF3_GUEST(sub_821F66C8)  // UIMaterialList_At (list, index)
SF3_GUEST(sub_821FDB18)  // UITexture_Release (binding)
SF3_GUEST(sub_821FDE20)  // UITexture_Set (binding, texture)
SF3_GUEST(sub_821FDF08)  // UITexture_Init (binding)
SF3_GUEST(sub_821FE0D8)  // UINode_GetRootAndDispatch (draws a layout)
SF3_GUEST(sub_821FE270)  // UINode_SetTexture (node, binding)
SF3_GUEST(sub_821FF158)  // UIAnim_Pose (node, ?, r5 0, f1 time): poses a node's animation
SF3_GUEST(sub_821FF238)  // UIAnim_SetTime (an overlay's animation at a time)
SF3_GUEST(sub_82201DF8)  // UIScene_PlayIn (scene, f1 dt): nonzero while it moves
SF3_GUEST(sub_82201E18)  // UIScene_PlayOut (scene, f1 dt): nonzero while it moves
SF3_GUEST(sub_82201E30)  // UIScene_Reset (scene, f1 time)
SF3_GUEST(sub_82209D60)  // memset
SF3_GUEST(sub_82209E00)  // sprintf
SF3_GUEST(sub_8220A690)  // wcscmp
SF3_GUEST(sub_8220A910)  // memcpy
SF3_GUEST(sub_8220AE40)  // qsort
SF3_GUEST(sub_8220B288)  // wcscpy
SF3_GUEST(sub_823D4C30)  // (the camera controller's release)
#undef SF3_GUEST

namespace {

// ================================================================================================
// Shared
// ================================================================================================

constexpr uint32_t kEvGameAllocator = 0x825C8DB0;  // {alloc(size, flags, file, line), free(p)}
constexpr uint32_t kEvCamera = 0x825E2118;         // CameraCtrl*
constexpr uint32_t kEvEvents = 0x825E211C;         // EventManager*
constexpr uint32_t kEvMissions = 0x825E2120;       // MissionManager*
constexpr uint32_t kEvNationWar = 0x825E2124;      // NationWar*
constexpr uint32_t kEvStage = 0x825E2128;          // WorldMapStage*
constexpr uint32_t kEvScene = 0x825E212C;          // WorldSceneManager*
constexpr uint32_t kEvMap2D = 0x825E2134;          // the 2D map data
constexpr uint32_t kEvEffects = 0x825E1804;        // the effect manager
constexpr uint32_t kEvBattle = 0x825E1FC4;         // the battle object: +10 the terrain
constexpr uint32_t kEvSceneCamera = 0x825E2484;    // +134 the scene camera
constexpr uint32_t kEvLoader = 0x825E17F8;         // the background loader
constexpr uint32_t kEvUiHelp = 0x825E1FBC;         // the button help bar (820DE2B0)
constexpr uint32_t kEvUiFade = 0x825E1FB8;         // a UI helper (820DD580(x, 4)); +1CE84 busy
constexpr uint32_t kEvFlow = 0x825E2194;           // WSWorldMapFlow, the world map's state root
constexpr uint32_t kEvLoadedScene = 0x825E2344;    // [[..]] the scene file currently loaded
constexpr uint32_t kEvD3DDevice = 0x825E86D8;

// The game's allocator: alloc(size, 0, source file, line) and free(p), function pointers at
// 825C8DB0 / 825C8DB4 (821DFC08 / 821DFD30).
uint32_t EvAlloc(PPCContext& ctx, u8* base, uint32_t size, uint32_t file, uint32_t line) {
  const uint32_t fn = Load32(base, kEvGameAllocator);
  ctx.ctr.u64 = fn;
  return uint32_t(CallG(ctx, base, fn, rex::ppc::ResolveFunction(fn), size, 0, file, line));
}
void EvFree(PPCContext& ctx, u8* base, uint32_t p) {
  const uint32_t fn = Load32(base, kEvGameAllocator + 4);
  ctx.ctr.u64 = fn;
  CallG(ctx, base, fn, rex::ppc::ResolveFunction(fn), p);
}

// int to float as the game does it (extsw, fcfid, frsp).
double EvFloat(int32_t v) { return double(float(double(v))); }
// fmadds / fnmsubs: fused, then rounded to single.
double EvFmadds(double a, double c, double b) { return double(float(std::fma(a, c, b))); }
double EvFnmsubs(double a, double c, double b) { return double(float(-std::fma(a, c, -b))); }
double EvLoadF(const u8* base, uint32_t a) { return double(LoadF32(base, a)); }
void EvStoreF(u8* base, uint32_t a, double v) { StoreF32(base, a, float(v)); }

// ================================================================================================
// Lists (shared by many menus) and the world map camera (CameraCtrl.cpp)
// ================================================================================================

// ScrollList_ScrollFraction (8212F5D0): where the scroll bar of a list stands, top row / (rows -
// page size) (+14 / (+8 - +20)), 0 when the list fits on one page.
void Native_ScrollList_ScrollFraction(PPCContext& ctx, u8* base) {
  const uint32_t list = ctx.r3.u32;
  const int32_t hidden = S32(Load32(base, list + 0x8) - Load32(base, list + 0x20));
  ctx.f1.f64 = 0.0;
  if (hidden <= 0) return;
  ctx.f1.f64 = Fdivs(EvFloat(S32(Load32(base, list + 0x14))), EvFloat(hidden));
}

// CameraCtrl_UpdateMove (8212F830): a camera move in progress: time +74 += dt over the duration +78,
// the position (+8, +C, +10) eased out from the start (+7C..+84) to the target (+88..+90); at the
// end the move flag +70 is cleared.
void Native_CameraCtrl_UpdateMove(PPCContext& ctx, u8* base) {
  const uint32_t cam = ctx.r3.u32;
  const double t = Fadds(ctx.f1.f64, EvLoadF(base, cam + 0x74));
  EvStoreF(base, cam + 0x74, t);
  double done = Fdivs(t, EvLoadF(base, cam + 0x78));
  if (done > 1.0) {
    Store32(base, cam + 0x70, 0);
    done = 1.0;
  }
  const double left = Fsubs(1.0, done);
  const double eased = EvFnmsubs(left, left, 1.0);  // 1 - left^2
  // The axes in the order the game computes them: start x/z/y at +7C/+80/+84, out at +8/+10/+C.
  const double x0 = EvLoadF(base, cam + 0x7C), x1 = EvLoadF(base, cam + 0x88);
  const double z0 = EvLoadF(base, cam + 0x80), z1 = EvLoadF(base, cam + 0x8C);
  const double y0 = EvLoadF(base, cam + 0x84), y1 = EvLoadF(base, cam + 0x90);
  EvStoreF(base, cam + 0x8, EvFmadds(Fsubs(x1, x0), eased, x0));
  EvStoreF(base, cam + 0x10, EvFmadds(Fsubs(z1, z0), eased, z0));
  EvStoreF(base, cam + 0xC, EvFmadds(Fsubs(y1, y0), eased, y0));
}

// CameraCtrl_SnapRotationTo45 (8212F8A8): once the turn speed +44 passes +-100, the heading +40 is
// rounded on to the next multiple of 45 degrees in that direction: the target +50 (kept in
// 0..360), the turn left +4C and the direction +48 (+1, -1, or 0 below the threshold).
void Native_CameraCtrl_SnapRotationTo45(PPCContext& ctx, u8* base) {
  const uint32_t cam = ctx.r3.u32;
  const double speed = EvLoadF(base, cam + 0x44);
  int32_t direction = 0;
  if (speed > 100.0) {
    const double angle = EvLoadF(base, cam + 0x40);
    const int32_t n = int32_t(uint32_t(Fctiwz(angle)) + 405);
    const int32_t rem = int32_t(uint32_t(n) - uint32_t(DivW(n, 45)) * 45);
    const double target = EvFloat(int32_t(uint32_t(n) - uint32_t(rem) - 360));
    EvStoreF(base, cam + 0x50, target);
    EvStoreF(base, cam + 0x4C, Fsubs(target, angle));
    if (target > 360.0) EvStoreF(base, cam + 0x50, Fsubs(target, 360.0));
    direction = 1;
  } else if (speed < -100.0) {
    const double angle = EvLoadF(base, cam + 0x40);
    const int32_t n = int32_t(uint32_t(Fctiwz(angle)) - 405);
    const int32_t m = int32_t(0u - uint32_t(n));
    const int32_t rem = int32_t(uint32_t(m) - uint32_t(DivW(m, 45)) * 45);
    const double target = EvFloat(int32_t(uint32_t(rem) + uint32_t(n) + 360));
    EvStoreF(base, cam + 0x50, target);
    EvStoreF(base, cam + 0x4C, Fsubs(target, angle));
    if (target < 0.0) EvStoreF(base, cam + 0x50, Fadds(target, 360.0));
    direction = -1;
  }
  Store32(base, cam + 0x48, uint32_t(direction));
}

// CameraCtrl_SetTargetAngle (8212F9C0): turn to `angle` (f1): kept in 0..360 as the target +50, the
// shortest signed turn at +4C, its direction at +48.
void Native_CameraCtrl_SetTargetAngle(PPCContext& ctx, u8* base) {
  const uint32_t cam = ctx.r3.u32;
  double angle = ctx.f1.f64;
  while (angle > 360.0) angle = Fsubs(angle, 360.0);
  while (angle < 0.0) angle = Fadds(angle, 360.0);
  const double turn = Fsubs(angle, EvLoadF(base, cam + 0x40));
  EvStoreF(base, cam + 0x4C, turn);
  if (turn > 180.0)
    EvStoreF(base, cam + 0x4C, Fsubs(turn, 360.0));
  else if (turn < -180.0)
    EvStoreF(base, cam + 0x4C, Fadds(turn, 360.0));
  Store32(base, cam + 0x48, EvLoadF(base, cam + 0x4C) > 0.0 ? 1u : uint32_t(-1));
  EvStoreF(base, cam + 0x50, angle);
}

// ================================================================================================
// Small list helpers of the missions, the war and the 2D map
// ================================================================================================

// MissionManager_ClearJobGroups (821310C8), action 0xA: the three 9-byte job-group switches of the
// mission save part (+78, +81, +8A) off.
void Native_MissionManager_ClearJobGroups(PPCContext& ctx, u8* base) {
  const uint32_t mm = ctx.r3.u32;
  for (uint32_t i = 0; i < 9; ++i) {
    Store8(base, Load32(base, mm) + i + 0x78, 0);
    Store8(base, Load32(base, mm) + i + 0x81, 0);
    Store8(base, Load32(base, mm) + i + 0x8A, 0);
  }
}
void W_MissionSavePart(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  w.push_back({Load32(base, c.r3.u32), 0x98});  // the save part's header up to the mission entries
}

// The mission records: 0x8C bytes each from +4, the count at +6D64; +30 points at the record's
// 8-byte save entry (+5 state: 0 locked, 1 offered, 2 done; +6 cleared).
constexpr uint32_t kEvMissionRecords = 0x4, kEvMissionSize = 0x8C, kEvMissionCount = 0x6D64;

// MissionManager_UnlockMission (82131318), action 0x11: every mission with that id still locked
// (state 0) is offered (state 1).
void Native_MissionManager_UnlockMission(PPCContext& ctx, u8* base) {
  const uint32_t mm = ctx.r3.u32, id = ctx.r4.u32;
  for (int32_t i = 0; i < S32(Load32(base, mm + kEvMissionCount)); ++i) {
    const uint32_t record = mm + kEvMissionRecords + i * kEvMissionSize;
    if (Load32(base, record) != id) continue;
    const uint32_t entry = Load32(base, record + 0x30);
    if (Load8(base, entry + 5) == 0) Store8(base, entry + 5, 1);
  }
}
// MissionManager_SetMissionDone (82131368), action 0x12: state 2 for the mission with that id.
void Native_MissionManager_SetMissionDone(PPCContext& ctx, u8* base) {
  const uint32_t mm = ctx.r3.u32, id = ctx.r4.u32;
  for (int32_t i = 0; i < S32(Load32(base, mm + kEvMissionCount)); ++i) {
    const uint32_t record = mm + kEvMissionRecords + i * kEvMissionSize;
    if (Load32(base, record) == id) Store8(base, Load32(base, record + 0x30) + 5, 2);
  }
}
// The mission entries of the save part (where +30 of the records points).
void W_MissionEntries(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  w.push_back({Load32(base, c.r3.u32) + 0x98, 8 * 200});
}
// MissionManager_IsMissionCleared (821313B0), condition 0x11: 1 if a mission with that id has been
// cleared (its save entry +6).
void Native_MissionManager_IsMissionCleared(PPCContext& ctx, u8* base) {
  const uint32_t mm = ctx.r3.u32, id = ctx.r4.u32;
  const int32_t count = S32(Load32(base, mm + kEvMissionCount));
  for (int32_t i = 0; i < count; ++i) {
    const uint32_t record = mm + kEvMissionRecords + i * kEvMissionSize;
    if (Load32(base, record) == id && Load8(base, Load32(base, record + 0x30) + 6) != 0) {
      Ret(ctx, 1);
      return;
    }
  }
  Ret(ctx, 0);
}
// MissionManager_SetSpecialCampaigns (82131578): the battles (campaign ids) of the built-in
// mission: `count` ids copied to +7770, the count to +777C.
void Native_MissionManager_SetSpecialCampaigns(PPCContext& ctx, u8* base) {
  const uint32_t mm = ctx.r3.u32, ids = ctx.r5.u32;
  const int32_t count = S32(ctx.r4.u32);
  Store32(base, mm + 0x777C, uint32_t(count));
  for (int32_t i = 0; i < count; ++i) Store32(base, mm + 0x7770 + 4 * i, Load32(base, ids + 4 * i));
}
void W_MissionSpecialCampaigns(std::vector<Range>& w, const PPCContext& c, const u8*) {
  w.push_back({c.r3.u32 + 0x777C, 4});
  if (S32(c.r4.u32) > 0) w.push_back({c.r3.u32 + 0x7770, 4 * std::min<uint32_t>(c.r4.u32, 0x400)});
}

// NationWar_FindArmy (82132B60): the 12-byte entry {army id, alive, can fight} of an army among the
// ten from +14, or 0.
void Native_NationWar_FindArmy(PPCContext& ctx, u8* base) {
  const uint32_t war = ctx.r3.u32;
  for (uint32_t i = 0; i < 10; ++i)
    if (Load32(base, war + 0x14 + 12 * i) == ctx.r4.u32) {
      Ret(ctx, war + 0x14 + 12 * i);
      return;
    }
  Ret(ctx, 0);
}

// The 2D map data ([825E2134]): from +E0 eleven nations of 0x20 bytes: +0 highlight mode, +4 the
// first of the nation's regions (each region: +8/+C its centre, +10 the next one), +8 base colour,
// +C drawn colour, +18 the overlay material. 8 + 32 * nation lands on +E4 for nation 1 (+C4 + 32n).
constexpr uint32_t kEvMapNations = 0xC4;  // + 32 * nation: the nation's region list head

// WS2DMap_NationRegionCentres (82135700): the centres of a nation's regions into xs (r5) and ys
// (r6), their count into *r7.
void Native_WS2DMap_NationRegionCentres(PPCContext& ctx, u8* base) {
  const uint32_t map = ctx.r3.u32, xs = ctx.r5.u32, ys = ctx.r6.u32, count = ctx.r7.u32;
  Store32(base, count, 0);
  for (uint32_t region = Load32(base, map + kEvMapNations + (ctx.r4.u32 << 5)); region != 0;
       region = Load32(base, region + 0x10)) {
    Store32(base, (Load32(base, count) << 2) + xs, Load32(base, region + 0x8));
    Store32(base, (Load32(base, count) << 2) + ys, Load32(base, region + 0xC));
    Store32(base, count, Load32(base, count) + 1);
  }
}
void W_WS2DMap_NationRegionCentres(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  w.push_back({c.r7.u32, 4});
  uint32_t n = 0;
  for (uint32_t r = Load32(base, c.r3.u32 + kEvMapNations + (c.r4.u32 << 5)); r != 0 && n < 64; r = Load32(base, r + 0x10)) ++n;
  if (n) {
    w.push_back({c.r5.u32, 4 * n});
    w.push_back({c.r6.u32, 4 * n});
  }
}

// WS2DMap_TransferRegions (82135BE8): a conquest: the regions of nation `from` (r5) are appended
// to the list of nation `to` (r4) (whose list must not be empty), and `from` has none left.
void Native_WS2DMap_TransferRegions(PPCContext& ctx, u8* base) {
  const uint32_t map = ctx.r3.u32;
  const uint32_t to = map + (ctx.r4.u32 << 5), from = map + (ctx.r5.u32 << 5);
  uint32_t last = Load32(base, to + kEvMapNations);
  while (Load32(base, last + 0x10) != 0) last = Load32(base, last + 0x10);
  Store32(base, last + 0x10, Load32(base, from + kEvMapNations));
  Store32(base, from + kEvMapNations, 0);
}
void W_WS2DMap_TransferRegions(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  w.push_back({c.r3.u32 + kEvMapNations + (c.r5.u32 << 5), 4});
  uint32_t last = Load32(base, c.r3.u32 + kEvMapNations + (c.r4.u32 << 5));
  for (int i = 0; i < 64 && last && Load32(base, last + 0x10); ++i) last = Load32(base, last + 0x10);
  if (last) w.push_back({last + 0x10, 4});
}

// CharEntry_CompareByOrder (821362C8): the qsort order of the player's character list: higher
// order value (s16 at +48 of the entry) first, equal ones by address (1 if a < b, 0 if the same, -1).
void Native_CharEntry_CompareByOrder(PPCContext& ctx, u8* base) {
  const uint32_t a = ctx.r3.u32, b = ctx.r4.u32;
  const int32_t oa = int16_t(Load16(base, Load32(base, a) + 0x48));
  const int32_t ob = int16_t(Load16(base, Load32(base, b) + 0x48));
  if (oa < ob) {
    Ret(ctx, 1);
  } else if (oa != ob) {
    Ret(ctx, uint32_t(-1));
  } else {
    Ret(ctx, a < b ? 1u : a == b ? 0u : uint32_t(-1));
  }
}

// ================================================================================================
// EventManager.cpp ([825E211C] = [GlobalManager+B8], 0x7A00 bytes)
// ================================================================================================
// +0 condition count, +4 the conditions (8 bytes: s32 type, then an s32 parameter or two s16s),
// +2EE4 the condition cursor, +2EE8 action count, +2EEC the actions (same form), +5DCC the action
// cursor, +5DD0 event count, +5DD4 the events (24 bytes: +0 id, +4 conditions, +8 the first one, +C
// actions, +10 the first one, +14 the event's u16 in the progress block: low nibble of its second
// byte 0 not yet, 1 happened), +79F4 the event being read or tried, +79F8 how many armies are still
// in the game, +79FC the story stage while the events run (progress block +6).

constexpr uint32_t kEvCondCursor = 0x2EE4, kEvActionCount = 0x2EE8, kEvActionCursor = 0x5DCC;
constexpr uint32_t kEvEventCount = 0x5DD0, kEvEventList = 0x5DD4, kEvEventSize = 0x18;
constexpr uint32_t kEvCurrentEvent = 0x79F4, kEvArmiesLeft = 0x79F8, kEvStoryStage = 0x79FC;
constexpr uint32_t kEvCondEnd = 9;  // the entry that closes an AND/OR group
constexpr uint32_t kEvGlobalManager = 0x825E16E0;
// XML attribute names (wide strings in the game's data).
constexpr uint32_t kEvAttrType = 0x82000F98;   // L"Type"
constexpr uint32_t kEvAttrPara1 = 0x82004BA8;  // L"Para1"
constexpr uint32_t kEvAttrPara2 = 0x82004B9C;  // L"Para2"
constexpr uint32_t kEvReadNode = 0x82130708;   // EventManager_ReadNode, the children callback

void W_EventManager(std::vector<Range>& w, const PPCContext& c, const u8*) { w.push_back({c.r3.u32, 0x7A00}); }
// The manager and the events' state u16s in the progress block (+1224, 300 events).
void W_EventManagerAndStates(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  w.push_back({c.r3.u32, 0x7A00});
  const uint32_t progress = Load32(base, kEvGlobalManager + 0xC4);
  if (progress) w.push_back({progress + 0x1220, 4 + 2 * 300});
}

// Events_LoadFromProgress (82130088): after a load: the saved event u16s (block +1224, count
// +1220) are copied aside, the list is written out afresh (Events_StoreToProgress), then each
// event whose id byte and high nibble match a saved one gets the saved state nibble back.
void Native_Events_LoadFromProgress(PPCContext& ctx, u8* base) {
  const uint32_t events = ctx.r3.u32;
  Frame frame(ctx, base, 0x2D0);
  const uint32_t saved = frame.At(0x50);
  const int32_t count = S32(Load32(base, Load32(base, GM(ctx, base) + 0xC4) + 0x1220));
  const uint32_t states = Load32(base, GM(ctx, base) + 0xC4) + 0x1224;
  CallPure(ctx, base, 0x8220A910, sub_8220A910, saved, states, uint32_t(count) << 1);
  G(8212FFF0, events);
  for (int32_t i = 0; i < S32(Load32(base, events + kEvEventCount)); ++i) {
    const uint32_t state = states + 2 * i;
    if (count <= 0) continue;
    const uint8_t id = Load8(base, state);
    for (int32_t k = 0; k < count; ++k) {
      const uint8_t old_id = Load8(base, saved + 2 * k), old_state = Load8(base, saved + 2 * k + 1);
      const uint8_t now = Load8(base, state + 1);
      if (old_id == id && ((now ^ old_state) & 0xF0) == 0) Store8(base, state + 1, uint8_t((now & 0xF0) | (old_state & 0x0F)));
    }
  }
}
void W_EventStates(std::vector<Range>& w, const PPCContext&, const u8* base) {
  const uint32_t progress = Load32(base, kEvGlobalManager + 0xC4);
  if (progress) w.push_back({progress + 0x1220, 4 + 2 * 300});
}

// EventManager_EvalAnyUntilEnd (821303B0): an OR group: evaluates the conditions up to the end
// entry (type 9), 1 if any was true; the cursor ends past the end entry.
void Native_EventManager_EvalAnyUntilEnd(PPCContext& ctx, u8* base) {
  const uint32_t events = ctx.r3.u32;
  Frame frame(ctx, base, 0x70);
  uint32_t any = 0;
  while (Load32(base, Load32(base, events + kEvCondCursor)) != kEvCondEnd)
    if (G(821308F8, events) != 0) any = 1;
  Store32(base, events + kEvCondCursor, Load32(base, events + kEvCondCursor) + 8);
  Ret(ctx, any);
}
// EventManager_EvalAllUntilEnd (82130C10): an AND group: 1 if every condition up to the end entry
// was true. All of them are evaluated (no short cut), so the cursor ends past the end entry.
void Native_EventManager_EvalAllUntilEnd(PPCContext& ctx, u8* base) {
  const uint32_t events = ctx.r3.u32;
  Frame frame(ctx, base, 0x70);
  uint32_t all = 1;
  while (Load32(base, Load32(base, events + kEvCondCursor)) != kEvCondEnd)
    if (G(821308F8, events) == 0) all = 0;
  Store32(base, events + kEvCondCursor, Load32(base, events + kEvCondCursor) + 8);
  Ret(ctx, all);
}

// EventManager_EvalCondition (821308F8): evaluates the condition at the cursor and moves the cursor
// past it (groups move it past their whole content). The types (para = the s32 parameter, p1/p2
// the two s16s):
//   1 NOT of the next condition, 2 OR group, 3 AND group (both up to a type 9),
//   0xA story stage (progress +6) == para, 0xB/0xC/0xD the cleared-mission counter of group p1 for
//   Filter 1/2/3 >= p2, 0xE armies left == p1, 0xF armies left <= p1, 0x10 army p1 is out
//   (Progress_ArmyFlag), 0x11 mission `para` cleared, 0x12 mission `para` is the current job,
//   0x15/0x16/0x17 character `para` is in nation 0 / 13 / 12, 0x19/0x1A army p1's value A/B > p2,
//   0x1F entry `para` of [GM+C0]+3834 has flag 0x40, 0x29 map cell `para` seen, 0x33 flag entry
//   `para` set, 0x47/0x48 campaign flag A/B while on campaign `para`, 0x51 [GM+108][para-1] (para 1
//   or 2), 0x5B progress +147E >= p1; any other type is false.
void Native_EventManager_EvalCondition(PPCContext& ctx, u8* base) {
  const uint32_t events = ctx.r3.u32;
  Frame frame(ctx, base, 0x90);
  const uint32_t cond = Load32(base, events + kEvCondCursor);
  const uint32_t missions = Load32(base, kEvMissions);
  const uint32_t data = Load32(base, GM(ctx, base) + 0xC0);
  const uint32_t progress = Load32(base, GM(ctx, base) + 0xC4);
  const uint32_t flags = Load32(base, GM(ctx, base) + 0xF4);
  Store32(base, events + kEvCondCursor, Load32(base, events + kEvCondCursor) + 8);
  const int32_t type = S32(Load32(base, cond));
  const uint32_t para = Load32(base, cond + 4);
  const int32_t p1 = int16_t(Load16(base, cond + 4)), p2 = int16_t(Load16(base, cond + 6));
  // The nation byte (+1, low 7 bits) of character `para`'s record, or -1 when there is none.
  auto nation_of = [&]() -> int32_t {
    const uint32_t record = uint32_t(G(820C9028, data, para));
    if (record == 0) return -1;
    return Load8(base, Load32(base, record) + 1) & 0x7F;
  };
  auto counter = [&](int32_t first) {  // the cleared-mission counters of the save part
    return S32(Load32(base, Load32(base, missions) + uint32_t(p1 + first) * 4)) >= p2;
  };
  uint32_t result = 0;
  switch (type) {
    case 1: result = G(821308F8, events) == 0; break;
    case 2: result = uint32_t(G(821303B0, events)); break;
    case 3: result = uint32_t(G(82130C10, events)); break;
    case 0xA: result = uint32_t(G(820C8AF0, data)) == para; break;
    case 0xB: result = counter(2); break;
    case 0xC: result = counter(0xB); break;
    case 0xD: result = counter(0x14); break;
    case 0xE: result = S32(Load32(base, events + kEvArmiesLeft)) == p1; break;
    case 0xF: result = S32(Load32(base, events + kEvArmiesLeft)) <= p1; break;
    case 0x10: result = uint32_t(G(820C8E28, data, p1)); break;
    case 0x11: result = uint32_t(G(821313B0, missions, para)); break;
    case 0x12: result = uint32_t(G(82131400, missions, para)); break;
    case 0x15: result = nation_of() == 0; break;
    case 0x16: result = nation_of() == 0xD; break;
    case 0x17: result = nation_of() == 0xC; break;
    case 0x19: result = int16_t(G(820CADE0, progress, p1)) > p2; break;
    case 0x1A: result = int16_t(G(820CAE58, progress, p1)) > p2; break;
    case 0x1F: {
      const uint32_t entry = uint32_t(G(820CA490, data + 0x3834, para));
      result = entry != 0 && (Load8(base, entry + 1) & 0x40) != 0;
      break;
    }
    case 0x29: result = uint32_t(G(820CAD58, progress, para)); break;
    case 0x33: result = uint32_t(G(820D8FD8, flags, para)); break;
    case 0x47: result = uint32_t(G(82131428, missions, para)); break;
    case 0x48: result = uint32_t(G(82131470, missions, para)); break;
    case 0x51: {
      const uint32_t values = Load32(base, GM(ctx, base) + 0x108);
      result = S32(para - 1) < 2 ? Load32(base, values + para * 4 - 4) : 0;
      break;
    }
    case 0x5B: result = S32(uint32_t(G(820C8BD8, data))) >= p1; break;
    default: break;
  }
  Ret(ctx, result);
}

// EventManager_RunAction (82130420): carries out one action (para = its s32 parameter, p1/p2 the
// two s16s):
//   0xA a new round: the job groups off, story stage (+79FC) = para; 0xB/0xC/0xD job group p1 of
//   Filter 1/2/3 on; 0xF 820D4538(para, 1); 0x11 mission `para` offered; 0x12 mission `para` done;
//   0x15/0x16/0x17 the war (Progress_SetEFC(p1, p2, mode 1/2/3)); 0x19 character `para` joins the
//   player's nation 12; 0x1B/0x1C army p1's value A/B += the low byte of p2; 0x1F entry `para` of
//   [GM+C0]+3834 set; 0x33 flag entry `para` set (if not yet); 0x3D `para` appended to the list at
//   [GM+100] (+10 count, +14 the values); 0x3E 820C8F00(p1, p2); 0x5B [GM+C0]+37A4 = 1.
void Native_EventManager_RunAction(PPCContext& ctx, u8* base) {
  const uint32_t events = ctx.r3.u32, action = ctx.r4.u32;
  Frame frame(ctx, base, 0x80);
  const uint32_t missions = Load32(base, kEvMissions);
  const uint32_t data = Load32(base, GM(ctx, base) + 0xC0);
  const uint32_t flags = Load32(base, GM(ctx, base) + 0xF4);
  const uint32_t para = Load32(base, action + 4);
  const int32_t p1 = int16_t(Load16(base, action + 4)), p2 = int16_t(Load16(base, action + 6));
  const int32_t p2_low = int8_t(Load16(base, action + 6) & 0xFF);
  auto set_war = [&](uint32_t mode) { G(820CAEF8, Load32(base, GM(ctx, base) + 0xC4), p1, p2, mode); };
  switch (S32(Load32(base, action))) {
    case 0x12: G(82131368, missions, para); break;
    case 0x11: G(82131318, missions, para); break;
    case 0xF: G(820D4538, para, 1); break;
    case 0xD: G(82131308, missions, p1, 1); break;
    case 0xC: G(821312F8, missions, p1, 1); break;
    case 0xB: G(821312E8, missions, p1, 1); break;
    case 0xA:
      G(821310C8, missions);
      Store32(base, events + kEvStoryStage, Load32(base, action + 4));
      break;
    case 0x15: set_war(1); break;
    case 0x16: set_war(2); break;
    case 0x17: set_war(3); break;
    case 0x33:
      if (G(820D8FD8, flags, para) == 0) G(820D8F58, flags, para, 1);
      break;
    case 0x1F: G(820CA560, data + 0x3834, para, 1); break;
    case 0x1C: G(820CAEA0, Load32(base, GM(ctx, base) + 0xC4), p1 - 1, p2_low); break;
    case 0x1B: G(820CAE08, Load32(base, GM(ctx, base) + 0xC4), p1 - 1, p2_low); break;
    case 0x19: {
      const uint32_t record = uint32_t(G(820C9028, data, para));
      if (record != 0) G(820D1758, record, 0xC);
      break;
    }
    case 0x3D: {
      const uint32_t list = Load32(base, GM(ctx, base) + 0x100);
      Store32(base, list + (Load32(base, list + 0x10) + 5) * 4, para);
      Store32(base, list + 0x10, Load32(base, list + 0x10) + 1);
      break;
    }
    case 0x3E: G(820C8F00, data, p1, p2); break;
    case 0x5B: Store32(base, data + 0x37A4, 1); break;
    default: break;
  }
}
void W_EventManager_RunAction(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  w.push_back({c.r3.u32 + kEvStoryStage, 4});
  const uint32_t data = Load32(base, kEvGlobalManager + 0xC0);
  if (data) w.push_back({data + 0x37A4, 4});
  const uint32_t list = Load32(base, kEvGlobalManager + 0x100);
  if (list) w.push_back({list + 0x10, 4 + 4 + 4 * std::min<uint32_t>(Load32(base, list + 0x10), 0x400)});
}

// EventManager_ReadAction (821307C8): an <Action Type Para1 [Para2]> node into the next action
// slot: the type, then one s32 parameter for the types 0xA, 0xF, 0x11, 0x12, 0x19, 0x1F, 0x33 and
// 0x3D, two s16s for the others; then its children are read too. (The parameters' stack slots are
// not cleared first: a missing attribute leaves what was there.)
void Native_EventManager_ReadAction(PPCContext& ctx, u8* base) {
  const uint32_t events = ctx.r3.u32, node = ctx.r4.u32;
  Frame frame(ctx, base, 0x80);
  const uint32_t para1 = frame.At(0x50), type = frame.At(0x54), para2 = frame.At(0x58);
  G(82123B10, node, kEvAttrType, type);
  Store32(base, Load32(base, events + kEvActionCursor), uint32_t(int32_t(int16_t(Load32(base, type)))));
  const int32_t t = S32(Load32(base, type));
  const bool one = t == 0xA || t == 0xF || t == 0x11 || t == 0x12 || t == 0x19 || t == 0x1F || t == 0x33 || t == 0x3D;
  if (one) {
    G(82123A88, node, kEvAttrPara1, para1);
    Store32(base, Load32(base, events + kEvActionCursor) + 4, Load32(base, para1));
  } else {
    G(82123A88, node, kEvAttrPara1, para1);
    G(82123A88, node, kEvAttrPara2, para2);
    Store16(base, Load32(base, events + kEvActionCursor) + 4, uint16_t(Load32(base, para1)));
    Store16(base, Load32(base, events + kEvActionCursor) + 6, uint16_t(Load32(base, para2)));
  }
  Store32(base, events + kEvActionCount, Load32(base, events + kEvActionCount) + 1);
  Store32(base, events + kEvActionCursor, Load32(base, events + kEvActionCursor) + 8);
  G(821239F0, node, kEvReadNode, events);
}

// EventManager_TryEvent (82130E38): if the event's conditions hold, runs its actions and marks it
// happened (state nibble 1 in its progress u16); returns whether they held.
void Native_EventManager_TryEvent(PPCContext& ctx, u8* base) {
  const uint32_t events = ctx.r3.u32, event = ctx.r4.u32;
  Frame frame(ctx, base, 0x80);
  Store32(base, events + kEvCurrentEvent, event);
  Store32(base, events + kEvCondCursor, Load32(base, event + 0x8));
  const uint32_t held = uint32_t(G(821308F8, events));
  if (held != 0) {
    uint32_t action = Load32(base, event + 0x10);
    for (uint32_t n = Load32(base, event + 0xC); n != 0; --n, action += 8) G(82130420, events, action);
    const uint32_t state = Load32(base, event + 0x14);
    Store8(base, state + 1, uint8_t((Load8(base, state + 1) & 0xF0) | 1));
  }
  Ret(ctx, held);
}
void W_EventManager_TryEvent(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  w.push_back({c.r3.u32, 0x7A00});
  w.push_back({Load32(base, c.r4.u32 + 0x14) + 1, 1});
}

// EventManager_RunAll (82130EB0): once a month and from the event scenes: counts the armies still
// in the game (Game_ArmyFlag clear, armies 1..10) into +79F8, then tries every event that has not
// happened yet, with the story stage (progress +6) in +79FC, which the actions may change and which
// is written back at the end.
void Native_EventManager_RunAll(PPCContext& ctx, u8* base) {
  const uint32_t events = ctx.r3.u32;
  Frame frame(ctx, base, 0x70);
  const uint32_t progress = Load32(base, GM(ctx, base) + 0xC4);
  Store32(base, events + kEvArmiesLeft, 0);
  Store32(base, events + kEvStoryStage, uint32_t(int32_t(int16_t(Load16(base, progress + 6)))));
  for (uint32_t army = 1; army <= 10; ++army)
    if (G(820C8E28, Load32(base, GM(ctx, base) + 0xC0), army) == 0)
      Store32(base, events + kEvArmiesLeft, Load32(base, events + kEvArmiesLeft) + 1);
  for (int32_t i = 0; i < S32(Load32(base, events + kEvEventCount)); ++i) {
    const uint32_t event = events + kEvEventList + i * kEvEventSize;
    if ((Load8(base, Load32(base, event + 0x14) + 1) & 0xF) == 0) G(82130E38, events, event);
  }
  Store16(base, Load32(base, GM(ctx, base) + 0xC4) + 6, uint16_t(Load32(base, events + kEvStoryStage)));
}
void W_EventManager_RunAll(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  W_EventManagerAndStates(w, c, base);
  const uint32_t progress = Load32(base, kEvGlobalManager + 0xC4);
  if (progress) w.push_back({progress + 6, 2});
}

// ================================================================================================
// MissionManager.cpp ([825E2120] = [GlobalManager+BC], 0x7874 bytes)
// ================================================================================================
// +0 the mission save part P (progress block +1E4: +0 jobs accepted, +4 the current job (index + 1,
// or -id for the built-in mission), +8 its stage (battle), +9 campaign flag A, +C/+30/+54 the
// cleared-mission counters per LV for Filter 1/2/3, +78/+81/+8A the job groups switched on (per LV),
// +93 mission count, +94 job count, +98 the missions' entries, +6D8 the jobs {u32 id, u32 army}),
// +4 the missions (0x8C bytes: +0 ID, +4 Filter, +8 LV, +C GenerateType, +10 Target, +14 Money, +18
// Exp, +1C the campaigns (count +28), +2C MaxRound, +30 its save entry, +34 its text, +38 ClientName,
// +88 the next mission of its list), +6D64 mission count, +6D6C the jobs on offer (12 bytes: +0 id,
// +4 mission, +8 save slot), +76C8/+76EC/+7710 the lists of Filter 1/2/3 by LV (sorted by
// GenerateType), +7738 the current job, +7748 the built-in job, +7754 its mission, +7840 campaign
// flag B, +7844 per army 1..12 the kind of jobs it offers (1 only Filter 1, 2 others).

constexpr uint32_t kEvJobs = 0x6D6C, kEvJobSize = 12, kEvJobSlots = 0x6D8, kEvJobCount = 0x94;
constexpr uint32_t kEvArmyOffers = 0x7840;  // + 4 * army
constexpr uint32_t kEvAttrId = 0x82000F18;  // L"ID"
constexpr uint32_t kEvFiles = 0x825E89E0;   // the file system: slot 0x50 opens an XML, 0x54 closes it

// The job lists and per-army offer kinds the job generators fill, and the save part they write.
void W_MissionJobs(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  const uint32_t mm = c.r3.u32, part = Load32(base, mm);
  w.push_back({mm + kEvJobs, kEvJobSize * 256});
  w.push_back({mm + kEvArmyOffers, 0x34});
  w.push_back({part + kEvJobCount, 1});
  w.push_back({part + kEvJobSlots, 8 * 256});
}

// Adds `mission` as the next job, offered by `army`: the job entry, its save slot {id, army}, and
// the army's offer kind (+7840 + 4 * army: 1 while it only offers Filter 1 jobs, else 2). The three
// generators share it; the order of the stores is theirs.
void EvAddJob(u8* base, uint32_t mm, uint32_t mission, uint32_t army, uint32_t offer) {
  const uint32_t job = mm + Load8(base, Load32(base, mm) + kEvJobCount) * kEvJobSize;
  Store32(base, job + kEvJobs + 4, mission);
  Store32(base, job + kEvJobs, Load32(base, mission));
  Store32(base, offer, Load32(base, mission + 4) == 1 && Load32(base, offer) != 2 ? 1u : 2u);
  const uint32_t part = Load32(base, mm);
  const uint32_t slot = part + kEvJobSlots + Load8(base, part + kEvJobCount) * 8;
  Store32(base, slot + 4, army);
  Store32(base, slot, Load32(base, mission));
  Store32(base, job + kEvJobs + 8, slot);
  Store8(base, Load32(base, mm) + kEvJobCount, uint8_t(Load8(base, Load32(base, mm) + kEvJobCount) + 1));
}

// The mission text: the text table's virtual base V = table + [[table+4]+4]; V+4 is its id
// accessor, whose slot 4 is FindById.
uint32_t EvTableFind(PPCContext& ctx, u8* base, uint32_t table, uint32_t id) {
  const uint32_t v = table + Load32(base, Load32(base, table + 4) + 4);
  return uint32_t(CallVirtual(ctx, base, v + 4, 4, id));
}

// MissionManager_ReadMission (821317D0): a <Mission ID Filter LV GenerateType Target Money Exp
// MaxRound ClientName> node into the next record (defaults Target 0, Money 3000, Exp 500, MaxRound
// -1, no name); inserted into the list of its Filter and LV (+76C8/+76EC/+7710 + 4 * LV) behind the
// ones of the same or a lower GenerateType; then its <Campaign> children and its text ([GM+94]).
// Quirk kept: for a Filter other than 1..3 the GenerateType value itself is used as the list head.
void Native_MissionManager_ReadMission(PPCContext& ctx, u8* base) {
  const uint32_t mm = ctx.r3.u32, node = ctx.r4.u32;
  Frame frame(ctx, base, 0x100);
  const uint32_t target = frame.At(0x50), money = frame.At(0x54), exp = frame.At(0x58),
                 max_round = frame.At(0x5C), id = frame.At(0x60), name_length = frame.At(0x64),
                 lv = frame.At(0x68), filter = frame.At(0x6C), generate = frame.At(0x70), name = frame.At(0x80);
  Store32(base, name_length, 0);
  Store32(base, money, 3000);
  Store32(base, target, 0);
  Store32(base, exp, 500);
  Store32(base, max_round, uint32_t(-1));
  G(82123A88, node, kEvAttrId, id);
  G(82123B10, node, 0x82004CF4, filter);    // L"Filter"
  G(82123A88, node, 0x82004CEC, lv);        // L"LV"
  G(82123B10, node, 0x82004CD0, generate);  // L"GenerateType"
  G(82123A88, node, 0x82004CC0, target);    // L"Target"
  G(82123A88, node, 0x82004CB4, money);     // L"Money"
  G(82123A88, node, 0x82004CAC, exp);       // L"Exp"
  G(82123A88, node, 0x82004C98, max_round); // L"MaxRound"
  if (G(821248D0, node, 0x82004C80, name, 0x28, name_length) == 0) Store16(base, name, 0);  // L"ClientName"

  const uint32_t record = mm + kEvMissionRecords + Load32(base, mm + kEvMissionCount) * kEvMissionSize;
  Store32(base, record + 0x0, Load32(base, id));
  Store32(base, record + 0x8, Load32(base, lv));
  Store32(base, record + 0x4, Load32(base, filter));
  Store32(base, record + 0xC, Load32(base, generate));
  Store32(base, record + 0x10, Load32(base, target));
  Store32(base, record + 0x14, Load32(base, money));
  Store32(base, record + 0x18, Load32(base, exp));
  Store32(base, record + 0x2C, Load32(base, max_round));
  Store16(base, record + 0x38, 0);
  if (Load16(base, name) != 0) CallPure(ctx, base, 0x8220B288, sub_8220B288, record + 0x38, name);
  Store32(base, mm + kEvMissionCount, Load32(base, mm + kEvMissionCount) + 1);

  uint32_t head;
  switch (Load32(base, record + 4)) {
    case 1: head = mm + (Load32(base, record + 8) + 0x1DB2) * 4; break;  // +76C8
    case 2: head = mm + (Load32(base, record + 8) + 0x1DBB) * 4; break;  // +76EC
    case 3: head = mm + (Load32(base, record + 8) + 0x1DC4) * 4; break;  // +7710
    default: head = Load32(base, generate); break;
  }
  uint32_t next = Load32(base, head), before = 0;
  if (next != 0) {
    const int32_t type = S32(Load32(base, record + 0xC));
    while (S32(Load32(base, next + 0xC)) < type) {
      before = next;
      next = Load32(base, next + 0x88);
      if (next == 0) break;
    }
  }
  Store32(base, before != 0 ? before + 0x88 : head, record);
  Store32(base, record + 0x88, next);
  Store32(base, record + 0x28, 0);
  G(821239F0, node, 0x82130FF0, record);  // MissionManager_ReadCampaign for each child
  Store32(base, record + 0x34, EvTableFind(ctx, base, Load32(base, GM(ctx, base) + 0x94), Load32(base, id)));
}
// The new record, the count and the list head or link it changes (the head of a Filter outside
// 1..3 cannot be known here: not watched).
void W_MissionManager_ReadMission(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  const uint32_t mm = c.r3.u32;
  w.push_back({mm + kEvMissionCount, 4});
  const uint32_t n = Load32(base, mm + kEvMissionCount);
  if (n < 200) w.push_back({mm + kEvMissionRecords + n * kEvMissionSize, kEvMissionSize});
  w.push_back({mm + 0x76C8, 0x90});  // LV runs to 9, so the last list reaches past its nine words
  for (uint32_t i = 0; i < std::min<uint32_t>(n, 200); ++i) w.push_back({mm + kEvMissionRecords + i * kEvMissionSize + 0x88, 4});
}

// Missions_LoadFromProgress (82131A30): after a load: the saved mission entries (P+98, count P+93)
// are copied aside, written out afresh (Missions_StoreToProgress), and each entry whose id was saved
// gets its saved 8 bytes back. Then the jobs are rebuilt from their save slots (P+6D8, count P+94):
// the id, the mission of that id, the offer kind of the army; and the current job from P+4 (0 none,
// > 0 job n-1, < 0 the built-in mission with that id).
void Native_Missions_LoadFromProgress(PPCContext& ctx, u8* base) {
  const uint32_t mm = ctx.r3.u32;
  Frame frame(ctx, base, 0x6B0);
  const uint32_t saved = frame.At(0x50);
  const uint32_t entries = Load32(base, mm) + 0x98;
  const int32_t old_count = Load8(base, Load32(base, mm) + 0x93);
  CallPure(ctx, base, 0x8220A910, sub_8220A910, saved, entries, uint32_t(old_count) << 3);
  G(82131060, mm);
  uint32_t entry = entries;
  for (uint32_t n = Load8(base, Load32(base, mm) + 0x93); n != 0; --n, entry += 8) {
    for (int32_t k = 0; k < old_count; ++k)
      if (Load32(base, saved + 8 * k) == Load32(base, entry)) {
        Store32(base, entry, Load32(base, saved + 8 * k));
        Store32(base, entry + 4, Load32(base, saved + 8 * k + 4));
        break;
      }
  }
  CallPure(ctx, base, 0x82209D60, sub_82209D60, mm + 0x7844, 0, 0x30);
  for (uint32_t i = 0; i < Load8(base, Load32(base, mm) + kEvJobCount); ++i) {
    const uint32_t job = mm + kEvJobs + i * kEvJobSize;
    Store32(base, job + 8, Load32(base, mm) + kEvJobSlots + 8 * i);
    const uint32_t id = Load32(base, Load32(base, mm) + kEvJobSlots + 8 * i);
    Store32(base, job, id);
    for (int32_t k = 0; k < S32(Load32(base, mm + kEvMissionCount)); ++k)
      if (Load32(base, mm + kEvMissionRecords + k * kEvMissionSize) == id) {
        Store32(base, job + 4, mm + kEvMissionRecords + k * kEvMissionSize);
        break;
      }
    const uint32_t army = Load32(base, Load32(base, job + 8) + 4);
    const uint32_t offer = mm + kEvArmyOffers + 4 * army;
    Store32(base, offer, Load32(base, Load32(base, job + 4) + 4) == 1 && Load32(base, offer) != 2 ? 1u : 2u);
  }
  const int32_t current = S32(Load32(base, Load32(base, mm) + 4));
  if (current >= 0) {
    Store32(base, mm + 0x7738, current == 0 ? 0u : mm + uint32_t(current) * kEvJobSize + 0x6D60);
  } else {
    const uint32_t id = uint32_t(-current);
    Store32(base, mm + 0x7754, id);
    Store32(base, mm + 0x7738, mm + 0x7748);
    Store32(base, mm + 0x7748, id);
    Store32(base, mm + 0x77E0, id);
  }
}
void W_Missions_LoadFromProgress(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  W_MissionJobs(w, c, base);
  const uint32_t mm = c.r3.u32;
  w.push_back({Load32(base, mm) + 0x93, 1});  // the count Missions_StoreToProgress rewrites
  w.push_back({Load32(base, mm) + 0x98, 8 * 256});
  w.push_back({mm + 0x7738, 0x14});
  w.push_back({mm + 0x7754, 4});
  w.push_back({mm + 0x77E0, 4});
}

// MissionManager_GenerateRandomJobs (82131C08): for a run of missions (`list`, `count`) of
// GenerateType 1: every army 1..10 that may offer jobs offers two different random ones of them.
void Native_MissionManager_GenerateRandomJobs(PPCContext& ctx, u8* base) {
  const uint32_t mm = ctx.r3.u32, list = ctx.r4.u32;
  const int32_t count = S32(ctx.r5.u32);
  Frame frame(ctx, base, 0xB0);
  const uint32_t picks = frame.At(0x50);
  auto random = [&](int32_t below) {  // Random_Float(0, below), truncated
    ctx.f1.f64 = 0.0;
    ctx.f2.f64 = EvFloat(below);
    CallSet(ctx, base, 0x82173948, sub_82173948, 0, kF1 | kF2);
    return Fctiwz(ctx.f1.f64);
  };
  for (uint32_t army = 1; army <= 10; ++army) {
    if (G(821314B0, mm, army) == 0) continue;
    const int32_t first = random(count);
    Store32(base, picks, uint32_t(first));
    int32_t second = random(count - 1);
    Store32(base, picks + 4, uint32_t(second));
    if (second >= first) Store32(base, picks + 4, uint32_t(second + 1));
    for (uint32_t k = 0; k < 2; ++k) {
      const uint32_t mission = Load32(base, list + (Load32(base, picks + 4 * k) << 2));
      EvAddJob(base, mm, mission, army, mm + kEvArmyOffers + 4 * army);
    }
  }
}

// MissionManager_GenerateArmyJobs (82131D68): missions of GenerateType 0xB/0xC (against an army):
// while their Target army is still in, every army of the Target's list in the nation table
// ([GM+E0], 0x28 bytes per army: +0 count, +4 the armies) that may offer jobs offers it.
void Native_MissionManager_GenerateArmyJobs(PPCContext& ctx, u8* base) {
  const uint32_t mm = ctx.r3.u32;
  uint32_t list = ctx.r4.u32;
  int32_t count = S32(ctx.r5.u32);
  Frame frame(ctx, base, 0xA0);
  if (count <= 0) return;
  for (; count != 0; --count, list += 4) {
    const uint32_t mission = Load32(base, list);
    const uint32_t target = Load32(base, mission + 0x10);
    if (G(820CAD88, Load32(base, GM(ctx, base) + 0xC4), target - 1) != 0) continue;
    const uint32_t entry = Load32(base, GM(ctx, base) + 0xE0) + target * 0x28 - 0x28;
    if (S32(Load32(base, entry)) <= 0) continue;
    for (int32_t i = 0; i < S32(Load32(base, entry)); ++i) {
      const uint32_t army = Load32(base, entry + 4 + 4 * i);
      if (G(821314B0, mm, army) != 0) EvAddJob(base, mm, mission, army, mm + kEvArmyOffers + 4 * army);
    }
  }
}

// MissionManager_GenerateStoryJobs (82131E98): missions of GenerateType 0x15 that are offered
// (save state 1) become jobs from army 12.
void Native_MissionManager_GenerateStoryJobs(PPCContext& ctx, u8* base) {
  const uint32_t mm = ctx.r3.u32;
  uint32_t list = ctx.r4.u32;
  for (int32_t count = S32(ctx.r5.u32); count > 0; --count, list += 4) {
    const uint32_t mission = Load32(base, list);
    if (Load8(base, Load32(base, mission + 0x30) + 5) == 1) EvAddJob(base, mm, mission, 0xC, mm + kEvArmyOffers + 4 * 0xC);
  }
}

// MissionManager_GenerateJobsFromList (82132008): walks a Filter/LV list in runs of the same
// GenerateType and hands each run to its generator: 1 random, 0xB/0xC army jobs; with `story`
// only 0x15, the story jobs.
void Native_MissionManager_GenerateJobsFromList(PPCContext& ctx, u8* base) {
  const uint32_t mm = ctx.r3.u32, story = ctx.r5.u32;
  uint32_t mission = ctx.r4.u32;
  Frame frame(ctx, base, 0x390);
  const uint32_t run = frame.At(0x50);
  while (mission != 0) {
    uint32_t n = 0;
    int32_t type;
    do {
      type = S32(Load32(base, mission + 0xC));
      Store32(base, run + 4 * n++, mission);
      mission = Load32(base, mission + 0x88);
    } while (mission != 0 && S32(Load32(base, mission + 0xC)) == type);
    if (story == 0) {
      if (type == 1) G(82131C08, mm, run, n);
      else if (type == 0xB || type == 0xC) G(82131D68, mm, run, n);
    } else if (type == 0x15) {
      G(82131E98, mm, run, n);
    }
  }
}

// The job generation over the switched-on groups: for each LV 1..9 the lists of Filter 1, 2, 3
// (+76CC/+76F0/+7714 + 4 * (LV-1)) whose switch is on in P+78/+81/+8A.
void EvGenerateGroups(PPCContext& ctx, u8* base, uint32_t mm, uint32_t story) {
  for (uint32_t i = 0; i < 9; ++i) {
    const uint32_t heads[3] = {0x76CC, 0x76F0, 0x7714}, on[3] = {0x78, 0x81, 0x8A};
    for (uint32_t f = 0; f < 3; ++f) {
      const uint32_t head = Load32(base, mm + heads[f] + 4 * i);
      if (head != 0 && Load8(base, Load32(base, mm) + i + on[f]) != 0) G(82132008, mm, head, story);
    }
  }
}

// MissionManager_GenerateJobs (821320D0): the month's jobs: the nations updated (820D36C0), the old
// jobs and offer kinds cleared, then the groups' jobs, then the story jobs.
void Native_MissionManager_GenerateJobs(PPCContext& ctx, u8* base) {
  const uint32_t mm = ctx.r3.u32;
  Frame frame(ctx, base, 0x80);
  G(820D36C0, Load32(base, GM(ctx, base) + 0xE0));
  Store8(base, Load32(base, mm) + kEvJobCount, 0);
  CallPure(ctx, base, 0x82209D60, sub_82209D60, mm + 0x7844, 0, 0x30);
  EvGenerateGroups(ctx, base, mm, 0);
  EvGenerateGroups(ctx, base, mm, 1);
}

// MissionManager_RefreshStoryJobs (82132250): the job list cut at its first story job, army 12's
// offer kind reset, and the story jobs added again (after the story has moved on in HQ).
void Native_MissionManager_RefreshStoryJobs(PPCContext& ctx, u8* base) {
  const uint32_t mm = ctx.r3.u32;
  Frame frame(ctx, base, 0x70);
  const uint32_t part = Load32(base, mm);
  const uint32_t jobs = Load8(base, part + kEvJobCount);
  for (uint32_t i = 0; i < jobs; ++i)
    if (Load32(base, Load32(base, mm + kEvJobs + 4 + i * kEvJobSize) + 0xC) == 0x15) {
      Store8(base, part + kEvJobCount, uint8_t(i));
      break;
    }
  Store32(base, mm + kEvArmyOffers + 4 * 0xC, 0);
  EvGenerateGroups(ctx, base, mm, 1);
}

// MissionManager_LoadXml (82131F40): MISSION\MISSION.XML, every <Mission> through
// MissionManager_ReadMission; then the save part (progress block +1E4) and the entries written.
void Native_MissionManager_LoadXml(PPCContext& ctx, u8* base) {
  const uint32_t mm = ctx.r3.u32;
  Frame frame(ctx, base, 0x90);
  const uint32_t root = uint32_t(CallVirtual(ctx, base, Load32(base, kEvFiles), 0x50, 0x82004D14));  // "MISSION\MISSION.XML"
  const uint32_t name = uint32_t(CallPure(ctx, base, 0x82123970, sub_82123970, root));
  const uint32_t children = uint32_t(CallPure(ctx, base, 0x821239A0, sub_821239A0, name));
  for (uint32_t node = uint32_t(CallPure(ctx, base, 0x82123978, sub_82123978, children)); node != 0;
       node = uint32_t(CallPure(ctx, base, 0x82123980, sub_82123980, children))) {
    const uint32_t node_name = uint32_t(CallPure(ctx, base, 0x82123970, sub_82123970, node));
    if (CallPure(ctx, base, 0x8220A690, sub_8220A690, 0x82004D04, node_name) == 0)  // L"Mission"
      G(821317D0, mm, node);
  }
  CallVirtual(ctx, base, Load32(base, kEvFiles), 0x54, root);
  Store32(base, mm, Load32(base, GM(ctx, base) + 0xC4) + 0x1E4);
  G(82131060, mm);
}

// ================================================================================================
// Small world map pieces: the camera controller's apply, the 3D scene's nation models, the 2D map's
// colours, the area indicator, the war's textures
// ================================================================================================

// A 16-byte vector copy (lvx / stvx: both addresses rounded down to 16).
void EvCopy16(u8* base, uint32_t to, uint32_t from) {
  std::memmove(base + (to & ~0xFu), base + (from & ~0xFu), 16);
}

// CameraCtrl_ApplyIfActive (8212FFA8): the look target +20 becomes the applied one +30; while the
// controller is on (+4) the scene camera is set from it (CameraCtrl_ApplyToCamera).
void Native_CameraCtrl_ApplyIfActive(PPCContext& ctx, u8* base) {
  const uint32_t cam = ctx.r3.u32;
  EvCopy16(base, cam + 0x30, cam + 0x20);
  if (Load32(base, cam + 4) == 0) return;
  G(8212FCB0, cam);
}

// CameraCtrl_Activate (8212FFD0): switches the controller on (+4) and applies it the same way.
void Native_CameraCtrl_Activate(PPCContext& ctx, u8* base) {
  const uint32_t cam = ctx.r3.u32;
  Store32(base, cam + 4, 1);
  EvCopy16(base, cam + 0x30, cam + 0x20);
  G(8212FCB0, cam);
}

// WS2DMap_SetAllHighlights (82135BA8): every nation 1..11 gets the same highlight mode, at
// strength 0.
void Native_WS2DMap_SetAllHighlights(PPCContext& ctx, u8* base) {
  const uint32_t map = ctx.r3.u32, mode = ctx.r4.u32;
  Frame frame(ctx, base, 0x60);
  // The original sets r3 and f1 once: WS2DMap_SetNationHighlight leaves them alone.
  for (uint32_t nation = 1; nation <= 11; ++nation) {
    ctx.r3.u64 = map;
    ctx.r4.u64 = nation;
    ctx.r5.u64 = mode;
    ctx.f1.f64 = EvLoadF(base, 0x82000CDC);  // 0.0
    CallSet(ctx, base, 0x82135B28, sub_82135B28, kR3 | kR4 | kR5, kF1);
  }
}

// WorldSceneManager_Constructor (82134F78): the 3D scene base, the camera target +14B0 = the zero
// vector at 825E7F40, no selection effects (+14C0, +14C4) and +14C8 = 0.
void Native_WorldSceneManager_Constructor(PPCContext& ctx, u8* base) {
  const uint32_t scene = ctx.r3.u32;
  Frame frame(ctx, base, 0x60);
  G(820FC360, scene);
  EvCopy16(base, scene + 0x14B0, 0x825E7F40);
  Store32(base, scene + 0x14C0, 0);
  Store32(base, scene + 0x14C4, 0);
  Store32(base, scene + 0x14C8, 0);
  Ret(ctx, scene);
}
void W_WorldSceneManager_Constructor(std::vector<Range>& w, const PPCContext& c, const u8*) {
  w.push_back({c.r3.u32 + 0x14B0, 0x1C});
}

// WorldSceneManager_UpdateSelectionEffects (82134D68): the two selection effects (+14C0, +14C4)
// are moved to the camera controller's look target ([825E2118]+30): slot 0x20 of the effect's
// emitter (+8), with a copy of the vector on the stack.
void Native_WorldSceneManager_UpdateSelectionEffects(PPCContext& ctx, u8* base) {
  const uint32_t scene = ctx.r3.u32;
  Frame frame(ctx, base, 0x90);
  const uint32_t effects[2] = {0x14C0, 0x14C4}, copies[2] = {0x50, 0x60};
  for (int i = 0; i < 2; ++i) {
    const uint32_t effect = Load32(base, scene + effects[i]);
    if (effect == 0) continue;
    const uint32_t emitter = Load32(base, effect + 8);
    EvCopy16(base, frame.At(copies[i]), Load32(base, kEvCamera) + 0x30);
    CallVirtual(ctx, base, emitter, 0x20, frame.At(copies[i]), 0);
  }
}

// NationWar_Init (82132418): phase 0 (+0, +4), the war mode bytes (+8 = progress block +EFC),
// +478 = 0, and the ten armies' entries (+14, 12 bytes: army, alive, can fight), alive while
// the army's "out" flag is clear.
void Native_NationWar_Init(PPCContext& ctx, u8* base) {
  const uint32_t war = ctx.r3.u32;
  Frame frame(ctx, base, 0x80);
  const uint32_t mode = Load32(base, GM(ctx, base) + 0xC4) + 0xEFC;
  Store32(base, war + 4, 0);
  Store32(base, war + 0, 0);
  Store32(base, war + 8, mode);
  Store32(base, war + 0x478, 0);
  for (uint32_t army = 1; army <= 10; ++army) {
    const uint32_t entry = war + 0x14 + (army - 1) * 12;
    Store32(base, entry, army);
    const uint32_t alive = G(820CAD88, Load32(base, GM(ctx, base) + 0xC4), army - 1) != 0 ? 0u : 1u;
    Store32(base, entry + 4, alive);
    Store32(base, entry + 8, alive);
  }
}
void W_NationWar_Init(std::vector<Range>& w, const PPCContext& c, const u8*) {
  w.push_back({c.r3.u32, 0x8C});
  w.push_back({c.r3.u32 + 0x478, 4});
}

// WorldSceneManager_FocusNation (82135468): the nation's model (+143C + 4 * nation; nation 12, the
// player, uses 3) gives its world matrix (slot 8 of the model's node +8); its position row (+30)
// becomes the scene's camera target +14B0 and the camera controller's look target +20; with
// `apply` the controller applies it.
void Native_WorldSceneManager_FocusNation(PPCContext& ctx, u8* base) {
  const uint32_t scene = ctx.r3.u32, apply = ctx.r5.u32;
  const uint32_t nation = S32(ctx.r4.u32) == 12 ? 3u : ctx.r4.u32;
  Frame frame(ctx, base, 0x70);
  const uint32_t model = Load32(base, scene + (nation + 0x50F) * 4);
  if (model == 0) return;
  const uint32_t matrix = uint32_t(CallVirtual(ctx, base, Load32(base, model + 8), 8));
  EvCopy16(base, scene + 0x14B0, matrix + 0x30);
  EvCopy16(base, Load32(base, kEvCamera) + 0x20, matrix + 0x30);
  if (S32(apply) != 0) G(8212FFA8, Load32(base, kEvCamera));
}
void W_WorldSceneManager_FocusNation(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  w.push_back({c.r3.u32 + 0x14B0, 16});
  w.push_back({Load32(base, kEvCamera) + 0x20, 16});
}

// WS2DMap_ApplyColours (821360F0): the nation colours worked out (WS2DMap_UpdateNationColours),
// then each of the 11 nations' colour (+E4 + 32 * n: +0 its region groups, +8 the colour) goes into
// the colour bytes (+40..+43) of every region node of its groups ({+0 nodes, +4 count, +10 next}).
void Native_WS2DMap_ApplyColours(PPCContext& ctx, u8* base) {
  const uint32_t map = ctx.r3.u32;
  Frame frame(ctx, base, 0x70);
  G(82135FC0, map);
  for (uint32_t n = 0; n < 11; ++n) {
    const uint32_t nation = map + 0xE4 + 32 * n;
    const uint32_t colour = Load32(base, nation + 8);
    for (uint32_t group = Load32(base, nation); group != 0; group = Load32(base, group + 0x10))
      for (int32_t i = 0; i < S32(Load32(base, group + 4)); ++i)
        Store32(base, Load32(base, Load32(base, group) + 4 * i) + 0x40, colour);
  }
}
// The region nodes' colours, and the nations' entries (the colour shown, +C, is what
// WS2DMap_UpdateNationColours changes before it is read).
void W_WS2DMap_ApplyColours(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  w.push_back({c.r3.u32 + 0xE0, 11 * 32});
  for (uint32_t n = 0; n < 11; ++n)
    for (uint32_t group = Load32(base, c.r3.u32 + 0xE4 + 32 * n); group != 0; group = Load32(base, group + 0x10))
      for (int32_t i = 0; i < std::min(S32(Load32(base, group + 4)), 256); ++i)
        w.push_back({Load32(base, Load32(base, group) + 4 * i) + 0x40, 4});
}

constexpr uint32_t kEvAttrArea = 0x82004250;       // L"Area"
constexpr uint32_t kEvAttrIndicator = 0x82004B58;  // L"Indicator"

// AreaIndicator_ReadAreas (8212EE40): the <Area ID=...> children of the node: their count (+4) and
// an array of their ids (+8).
void Native_AreaIndicator_ReadAreas(PPCContext& ctx, u8* base) {
  const uint32_t areas = ctx.r3.u32, node = ctx.r4.u32;
  Frame frame(ctx, base, 0x80);
  G(82123BA8, node, kEvAttrArea);
  const uint32_t count = uint32_t(G(82123BA8, node, kEvAttrArea));
  if (S32(count << 2) <= 0) return;
  uint32_t out = uint32_t(G(82175450, count << 2));
  Store32(base, areas + 4, count);
  Store32(base, areas + 8, out);
  const uint32_t children = uint32_t(CallPure(ctx, base, 0x821239A0, sub_821239A0, node));
  for (uint32_t child = uint32_t(CallPure(ctx, base, 0x82123978, sub_82123978, children)); child != 0;
       child = uint32_t(CallPure(ctx, base, 0x82123980, sub_82123980, children))) {
    const uint32_t name = uint32_t(CallPure(ctx, base, 0x82123970, sub_82123970, child));
    if (CallPure(ctx, base, 0x8220A690, sub_8220A690, name, kEvAttrArea) != 0) continue;
    G(82123A88, child, kEvAttrId, out);
    out += 4;
  }
}

// AreaIndicator_Load (8212EF00): the old arrays freed, then the first <Indicator> child's areas;
// 0 when the node has no name, else 1.
void Native_AreaIndicator_Load(PPCContext& ctx, u8* base) {
  const uint32_t areas = ctx.r3.u32, node = ctx.r4.u32;
  Frame frame(ctx, base, 0x80);
  G(8212EDE0, areas);
  const uint32_t name = uint32_t(CallPure(ctx, base, 0x82123970, sub_82123970, node));
  if (name == 0) {
    Ret(ctx, 0);
    return;
  }
  const uint32_t children = uint32_t(CallPure(ctx, base, 0x821239A0, sub_821239A0, name));
  for (uint32_t child = uint32_t(CallPure(ctx, base, 0x82123978, sub_82123978, children)); child != 0;
       child = uint32_t(CallPure(ctx, base, 0x82123980, sub_82123980, children))) {
    const uint32_t child_name = uint32_t(CallPure(ctx, base, 0x82123970, sub_82123970, child));
    if (CallPure(ctx, base, 0x8220A690, sub_8220A690, child_name, kEvAttrIndicator) == 0) {
      G(8212EE40, areas, child);
      break;
    }
  }
  Ret(ctx, 1);
}

// AreaIndicator_PreloadMarkers (8212EF88): the tiles of every area (at most 256 in all, collected
// into a stack buffer), a pointer slot per tile (+10, count +C), and the marker effect 0xA328C
// preloaded once per tile.
void Native_AreaIndicator_PreloadMarkers(PPCContext& ctx, u8* base) {
  const uint32_t areas = ctx.r3.u32;
  Frame frame(ctx, base, 0x290);
  const uint32_t count = frame.At(0x50), tiles = frame.At(0x60);
  Store32(base, count, 0);
  const uint32_t effects = Load32(base, kEvEffects);
  CallPure(ctx, base, 0x82209D60, sub_82209D60, tiles, 0, 0x200);
  for (int32_t i = 0; i < S32(Load32(base, areas + 4)); ++i)
    G(82128C50, 256, count, tiles, Load32(base, Load32(base, areas + 8) + 4 * i));
  Store32(base, areas + 0x10, uint32_t(G(82175450, Load32(base, count) << 2)));
  Store32(base, areas + 0xC, Load32(base, count));
  for (int32_t i = 0; i < S32(Load32(base, count)); ++i) G(820CD160, effects, 0xA328C, 0);
}

// WorldSceneManager_DrawModels (821353A8): depth test and writes on, blend 6/7 (source alpha,
// inverse source alpha), the scene root +1430 and the 13 nation models +143C drawn (slot 0x10),
// then the stage objects ([GM+DC]).
void Native_WorldSceneManager_DrawModels(PPCContext& ctx, u8* base) {
  const uint32_t scene = ctx.r3.u32;
  Frame frame(ctx, base, 0x70);
  G(82187588, Load32(base, kEvD3DDevice), 1);
  G(821875C8, Load32(base, kEvD3DDevice), 1);
  G(82187018, Load32(base, kEvD3DDevice), 6);
  G(821870A8, Load32(base, kEvD3DDevice), 7);
  CallVirtual(ctx, base, Load32(base, scene + 0x1430), 0x10, 0);
  for (uint32_t i = 0; i < 13; ++i) {
    const uint32_t model = Load32(base, scene + 0x143C + 4 * i);
    if (model != 0) CallVirtual(ctx, base, model, 0x10, 0);
  }
  G(820D4328, Load32(base, GM(ctx, base) + 0xDC));
}

// NationWar_ReleaseTextures (82132348): the four war word textures (+4CC..+4D8) and the six
// warning icons (+4DC..) handed back to the file system (slot 0x44).
void Native_NationWar_ReleaseTextures(PPCContext& ctx, u8* base) {
  const uint32_t war = ctx.r3.u32;
  Frame frame(ctx, base, 0x70);
  for (uint32_t i = 0; i < 10; ++i) {
    const uint32_t texture = Load32(base, war + 0x4CC + 4 * i);
    if (texture != 0) CallVirtual(ctx, base, Load32(base, kEvFiles), 0x44, texture);
  }
}

// CameraCtrl_Create (8212FAF8): the camera controller ([825E2118], 0xA0 bytes, CameraCtrl.cpp line
// 0x42) if there is none: off, distance 335.4 (+8), angle 0 (+C), height 32.7 (+10), +40/+44 0.0,
// +48 0, the look target +20 the zero vector, and +0 the scene camera ([[825E2484]+134]).
void Native_CameraCtrl_Create(PPCContext& ctx, u8* base) {
  Frame frame(ctx, base, 0x60);
  if (Load32(base, kEvCamera) != 0) return;
  const uint32_t cam = EvAlloc(ctx, base, 0xA0, 0x82004B7C, 0x42);  // "CameraCtrl.cpp"
  if (cam == 0) {
    Store32(base, kEvCamera, 0);
    return;
  }
  const uint32_t zero = Load32(base, 0x82000CDC);
  Store32(base, cam + 0, 0);
  Store32(base, cam + 4, 0);
  Store32(base, cam + 0x48, 0);
  Store32(base, cam + 0x40, zero);
  Store32(base, cam + 0x44, zero);
  Store32(base, cam + 0x8, Load32(base, 0x82004B78));   // 335.4
  Store32(base, cam + 0x10, Load32(base, 0x82004B74));  // 32.7
  Store32(base, cam + 0xC, zero);
  EvCopy16(base, cam + 0x20, 0x825E7F40);
  Store32(base, cam + 0, Load32(base, Load32(base, kEvSceneCamera) + 0x134));
  Store32(base, kEvCamera, cam);
}
// The new controller (its address is known only after the allocation: the whole of it is checked
// through the pointer) and the pointer.
void W_CameraCtrl_Create(std::vector<Range>& w, const PPCContext&, const u8* base) {
  w.push_back({kEvCamera, 4});
  if (const uint32_t cam = Load32(base, kEvCamera)) w.push_back({cam, 0xA0});
}

// ================================================================================================
// WS2DMap ([825E2134]): the 2D map of the nations (Map2D.uia)
// ================================================================================================
// +0 the 11 regions (20 bytes, +10 the next region of the same owner), +E0 the 11 nations (32
// bytes: +0 highlight mode, +4 its regions, +8 base colour, +C colour shown, +10 overlay time,
// +18 the overlay), +244 the layout, +2E8/+2EC/+2F0 the overlays of modes 1/2/3, +2F4/+2F8 the label
// nodes.

// WS2DMap_UpdateNationColours (82135FC0): for each nation with an overlay, its time moves on by
// `dt` (wrapping at the overlay's length +164), the overlay is posed at it and the colour shown is the
// base colour scaled by the overlay's alpha (x * a / 128, at most 255; alpha FF); without one the
// base colour.
void Native_WS2DMap_UpdateNationColours(PPCContext& ctx, u8* base) {
  const uint32_t map = ctx.r3.u32;
  const double dt = ctx.f1.f64;
  Frame frame(ctx, base, 0x80);
  for (uint32_t n = 0; n < 11; ++n) {
    const uint32_t nation = map + 0xE0 + 32 * n;
    const uint32_t overlay = Load32(base, nation + 0x18);
    if (overlay == 0) {
      Store32(base, nation + 0xC, Load32(base, nation + 8));
      continue;
    }
    double time = Fadds(dt, EvLoadF(base, nation + 0x10));
    const double length = EvLoadF(base, overlay + 0x164);
    EvStoreF(base, nation + 0x10, time);
    if (!(time < length)) EvStoreF(base, nation + 0x10, Fsubs(time, length));
    ctx.r3.u64 = overlay;
    ctx.f1.f64 = EvLoadF(base, nation + 0x10);
    CallSet(ctx, base, 0x821FF238, sub_821FF238, kR3, kF1);
    const int32_t alpha = Load8(base, overlay + 0x30);
    auto scale = [&](uint32_t at) { return std::min<uint32_t>(uint32_t(Load8(base, nation + at) * alpha) >> 7, 255); };
    Store32(base, nation + 0xC, 0xFF000000u | scale(9) << 16 | scale(10) << 8 | scale(11));
  }
}
// The nations' entries, and each overlay's alpha (+30), which posing the overlay changes before
// it is read.
void W_WS2DMap_Nations(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  w.push_back({c.r3.u32 + 0xE0, 11 * 32});
  for (uint32_t n = 0; n < 11; ++n)
    if (const uint32_t overlay = Load32(base, c.r3.u32 + 0xE0 + 32 * n + 0x18)) w.push_back({overlay + 0x30, 4});
}

// WS2DMap_Draw (82135C28): the layout; for a nation > 0 its name as a label centred in the label
// node (+2F8: x +1C + width +44 / 2, y +20), with the label's backing (+2F4, +25C) on while it is
// drawn.
void Native_WS2DMap_Draw(PPCContext& ctx, u8* base) {
  const uint32_t map = ctx.r3.u32;
  const int32_t nation = S32(ctx.r4.u32);
  Frame frame(ctx, base, 0xA0);
  G(821FE0D8, Load32(base, map + 0x244));
  if (nation <= 0) return;
  Store32(base, Load32(base, map + 0x2F4) + 0x25C, 1);
  const uint32_t label = Load32(base, map + 0x2F8);
  const double width = EvLoadF(base, label + 0x44), x = EvLoadF(base, label + 0x1C), y = EvLoadF(base, label + 0x20);
  const uint32_t name = uint32_t(G(820C9700, Load32(base, GM(ctx, base) + 0xC0), uint32_t(nation)));
  ctx.r3.u64 = Load32(base, GM(ctx, base) + 4);
  ctx.r6.u64 = name;
  ctx.r7.u64 = 1;
  ctx.r8.u64 = 0xFFFFFFFF;
  ctx.f1.f64 = EvFmadds(width, EvLoadF(base, 0x82000E0C), x);  // x + width * 0.5
  ctx.f2.f64 = y;
  ctx.f3.f64 = ctx.f4.f64 = EvLoadF(base, 0x82000CEC);  // scale 1
  ctx.f5.f64 = ctx.f6.f64 = EvLoadF(base, 0x82001834);  // 5000
  ctx.f7.f64 = ctx.f8.f64 = EvLoadF(base, 0x82000CDC);  // 0
  CallSet(ctx, base, 0x821788B8, sub_821788B8, kR3 | kR6 | kR7 | kR8, 0xFF);
  Store32(base, Load32(base, map + 0x2F4) + 0x25C, 0);
}
void W_WS2DMap_Draw(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  if (S32(c.r4.u32) > 0) w.push_back({Load32(base, c.r3.u32 + 0x2F4) + 0x25C, 4});
}

// WS2DMap_AssignRegions (82135A38): every nation reset (mode 0, no regions, no overlay, time 0,
// colour from the nation table [GM+C0] entry +8), then each region linked into its owner's list:
// regions 0..9 by the owner byte of the progress (owner - 1), region 10 always to nation 10.
void Native_WS2DMap_AssignRegions(PPCContext& ctx, u8* base) {
  const uint32_t map = ctx.r3.u32;
  Frame frame(ctx, base, 0xB0);
  const uint32_t owners = frame.At(0x50);
  const uint32_t zero = Load32(base, 0x82000CDC);
  for (uint32_t n = 0; n < 11; ++n) {
    const uint32_t entry = uint32_t(G(820C9CB8, Load32(base, GM(ctx, base) + 0xC0), n));
    const uint32_t nation = map + 0xE0 + 32 * n;
    Store32(base, nation + 0x0, 0);
    Store32(base, nation + 0x8, Load32(base, entry + 8));
    Store32(base, nation + 0x10, zero);
    Store32(base, nation + 0xC, Load32(base, entry + 8));
    Store32(base, nation + 0x4, 0);
    Store32(base, nation + 0x18, 0);
  }
  for (uint32_t region = 0; region < 10; ++region) {
    const uint32_t owner = uint32_t(G(820CAA90, Load32(base, GM(ctx, base) + 0xC4), region));
    Store32(base, owners + 4 * region, uint32_t(int32_t(int8_t(Load8(base, owner))) - 1));
  }
  Store32(base, owners + 40, 10);
  for (uint32_t region = 0; region < 11; ++region) {
    const uint32_t head = map + 0xE4 + 32 * Load32(base, owners + 4 * region);
    Store32(base, map + 20 * region + 0x10, Load32(base, head));
    Store32(base, head, map + 20 * region);
  }
}
void W_WS2DMap_AssignRegions(std::vector<Range>& w, const PPCContext& c, const u8*) {
  w.push_back({c.r3.u32, 11 * 32 + 0xE0});
}

// WS2DMap_Open (82135E38): the 2D map's regions assigned, then the list of nations to pick from
// (+54, count +50): the armies 1..10 still in, then 11; the cursor (+40) on `index` (0 when out of
// range) and that nation highlighted in mode 1 (the inlined WS2DMap_SetNationHighlight).
void Native_WS2DMap_Open(PPCContext& ctx, u8* base) {
  const uint32_t screen = ctx.r3.u32;
  int32_t index = S32(ctx.r4.u32);
  Frame frame(ctx, base, 0x80);
  G(82135A38, Load32(base, kEvMap2D));
  Store32(base, screen + 0x50, 0);
  auto add = [&](uint32_t nation) {
    Store32(base, screen + 0x54 + 4 * Load32(base, screen + 0x50), nation);
    Store32(base, screen + 0x50, Load32(base, screen + 0x50) + 1);
  };
  for (uint32_t army = 0; army < 10; ++army)
    if (G(820CAD88, Load32(base, GM(ctx, base) + 0xC4), army) == 0) add(army + 1);
  add(11);
  if (index < 0 || index >= S32(Load32(base, screen + 0x50))) index = 0;
  G(8212F320, screen + 0x40, Load32(base, screen + 0x50), uint32_t(index));
  const uint32_t map = Load32(base, kEvMap2D);
  const uint32_t nation = map + 0xE0 + 32 * (Load32(base, screen + 0x54 + 4 * Load32(base, screen + 0x44)) - 1);
  const double zero = EvLoadF(base, 0x82000CDC);
  Store32(base, nation, 1);
  EvStoreF(base, nation + 0x10, zero);
  const uint32_t overlay = Load32(base, map + 0x2E8);
  if (overlay != 0) EvStoreF(base, nation + 0x10, Fmuls(EvLoadF(base, overlay + 0x164), zero));
  Store32(base, nation + 0x18, overlay);
}
void W_WS2DMap_Open(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  w.push_back({c.r3.u32 + 0x40, 0x14 + 4 * 11});  // the cursor (ListCursor_Init sets it) and the list
  w.push_back({Load32(base, kEvMap2D), 0xE0 + 11 * 32});
}

// WorldSceneManager_ReleaseModels (82134C50): the 13 nation models (+143C), their 13 second models
// (+1470) and the extra one (+14A4) released (slot 0x18) and handed back to the file system (slot
// 0x34); then the camera controller's part (823D4C30) and the scene root (+1434, slot 0x18; +1430
// cleared).
void Native_WorldSceneManager_ReleaseModels(PPCContext& ctx, u8* base) {
  const uint32_t scene = ctx.r3.u32;
  Frame frame(ctx, base, 0x80);
  auto release = [&](uint32_t slot) {
    const uint32_t model = Load32(base, slot);
    if (model == 0) return;
    CallVirtual(ctx, base, model, 0x18);
    CallVirtual(ctx, base, Load32(base, kEvFiles), 0x34, Load32(base, slot));
    Store32(base, slot, 0);
  };
  for (uint32_t i = 0; i < 13; ++i) release(scene + 0x143C + 4 * i);
  for (uint32_t i = 0; i < 13; ++i) release(scene + 0x1470 + 4 * i);
  release(scene + 0x14A4);
  G(823D4C30, Load32(base, kEvCamera));
  CallVirtual(ctx, base, Load32(base, scene + 0x1434), 0x18);
  Store32(base, scene + 0x1430, 0);
}
void W_WorldSceneManager_ReleaseModels(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  w.push_back({c.r3.u32 + 0x1430, 0x78});
  for (uint32_t at = 0x1434; at < 0x14A8; at += 4)
    if (at != 0x1438) WatchTable(w, Load32(base, c.r3.u32 + at));
}

// AreaIndicator_SpawnMarkers (8212F1C0): the tiles of every area (into a stack buffer, at most
// the slots made by AreaIndicator_PreloadMarkers, +C), and on each a looping marker effect 0xA328C
// at its world position (Terrain_TileToWorld on [[825E1FC4]+10]), kept at +10[i].
void Native_AreaIndicator_SpawnMarkers(PPCContext& ctx, u8* base) {
  const uint32_t areas = ctx.r3.u32;
  Frame frame(ctx, base, 0x2A0);
  const uint32_t count = frame.At(0x50), position = frame.At(0x60), tiles = frame.At(0x70);
  const uint32_t terrain = Load32(base, Load32(base, kEvBattle) + 0x10);
  Store32(base, count, 0);
  CallPure(ctx, base, 0x82209D60, sub_82209D60, tiles, 0, 0x200);
  int32_t n = 0;
  if (S32(Load32(base, areas + 4)) > 0) {
    for (int32_t i = 0; i < S32(Load32(base, areas + 4)); ++i)
      G(82128C50, 256, count, tiles, Load32(base, Load32(base, areas + 8) + 4 * i));
    n = S32(Load32(base, count));
  }
  if (n >= S32(Load32(base, areas + 0xC))) {
    n = S32(Load32(base, areas + 0xC));
    Store32(base, count, uint32_t(n));
  }
  if (n <= 0) return;
  for (int32_t i = 0; i < S32(Load32(base, count)); ++i) {
    const uint32_t tile = tiles + 2 * i;
    G(820F2530, terrain, uint32_t(int32_t(int8_t(Load8(base, tile)))), uint32_t(int32_t(int8_t(Load8(base, tile + 1)))), position);
    const uint32_t marker = uint32_t(G(821762E8, 0xA328C));
    Store32(base, Load32(base, areas + 0x10) + 4 * i, marker);
    G(82176720, Load32(base, Load32(base, areas + 0x10) + 4 * i), position, 1);
  }
}
void W_AreaIndicator_SpawnMarkers(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  const int32_t n = std::min(S32(Load32(base, c.r3.u32 + 0xC)), 256);
  if (n > 0) w.push_back({Load32(base, c.r3.u32 + 0x10), uint32_t(4 * n)});
}

// ================================================================================================
// Effects of the area indicator and the conquest
// ================================================================================================
// An effect (EffectManager, [825E1804]): +8 its emitter node (slot 0x20 moves it), +148 one-shot
// flag, +164 running; slot 0x28 starts it (loop, ?), slot 0x30 stops it.

// The flash effect `id` started once at the position of the effect node `node` (82176368 gives
// the position; the 16 bytes are copied to a second stack buffer for the start).
void EvFlashAt(PPCContext& ctx, u8* base, uint32_t node, uint32_t id, const Frame& frame) {
  const uint32_t from = uint32_t(G(82176368, frame.At(0x60), node));
  std::memmove(base + frame.At(0x50), base + from, 16);
  G(82176720, uint32_t(G(821762E8, id)), frame.At(0x50), 0);
}

// AreaIndicator_RefreshMarkers (8212F048): while the indicator is hidden (+0 bits set) every
// marker effect (+10, count +C) is stopped (with `flash` a flash 0xA2670 where it was); when shown,
// the stopped ones start again looping (with `flash` a flash 0xA25A8).
void Native_AreaIndicator_RefreshMarkers(PPCContext& ctx, u8* base) {
  const uint32_t areas = ctx.r3.u32, flash = ctx.r4.u32;
  Frame frame(ctx, base, 0xB0);
  const bool hidden = Load32(base, areas) != 0;
  for (int32_t i = 0; i < S32(Load32(base, areas + 0xC)); ++i) {
    const uint32_t marker = Load32(base, Load32(base, areas + 0x10) + 4 * i);
    if (marker == 0) continue;
    if (hidden) {
      if (S32(flash) != 0) EvFlashAt(ctx, base, Load32(base, marker + 8), 0xA2670, frame);
      Store32(base, marker + 0x164, 0);
      CallVirtual(ctx, base, marker, 0x30);
    } else if (Load32(base, marker + 0x164) == 0) {
      if (S32(flash) != 0) EvFlashAt(ctx, base, Load32(base, marker + 8), 0xA25A8, frame);
      Store32(base, marker + 0x148, 1);
      Store32(base, marker + 0x164, 1);
      CallVirtual(ctx, base, marker, 0x28, 1, 0);
    }
  }
}
void W_AreaIndicator_RefreshMarkers(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  const uint32_t areas = c.r3.u32;
  for (int32_t i = 0; i < std::min(S32(Load32(base, areas + 0xC)), 256); ++i)
    if (const uint32_t marker = Load32(base, Load32(base, areas + 0x10) + 4 * i)) {
      w.push_back({marker + 0x148, 4});
      w.push_back({marker + 0x164, 4});
    }
}

// WorldSceneManager_PlayConquest (82135500): when the nation has a model, the conquest effects
// 0xA31C4 (once) and 0xA3228 (looping) start at its position; then its two model slots (+143C,
// +1470) swap, so the fallen variant shows.
void Native_WorldSceneManager_PlayConquest(PPCContext& ctx, u8* base) {
  const uint32_t scene = ctx.r3.u32, nation = ctx.r4.u32;
  Frame frame(ctx, base, 0x90);
  const uint32_t slot = scene + (nation + 0x50F) * 4, other = scene + (nation + 0x51C) * 4;
  if (Load32(base, slot) != 0) {
    const uint32_t effects[2] = {uint32_t(G(820CCFA8, Load32(base, kEvEffects), 0xA31C4)),
                                 uint32_t(G(820CCFA8, Load32(base, kEvEffects), 0xA3228))};
    const uint32_t matrix = uint32_t(CallVirtual(ctx, base, Load32(base, Load32(base, slot) + 8), 8));
    EvCopy16(base, frame.At(0x50), matrix + 0x30);
    for (uint32_t k = 0; k < 2; ++k) {
      if (effects[k] == 0) continue;
      CallVirtual(ctx, base, Load32(base, effects[k] + 8), 0x20, frame.At(0x50), 0);
      Store32(base, effects[k] + 0x148, k);
      CallVirtual(ctx, base, effects[k], 0x28, 1, 1);
    }
  }
  const uint32_t model = Load32(base, slot);
  Store32(base, slot, Load32(base, other));
  Store32(base, other, model);
}
void W_WorldSceneManager_PlayConquest(std::vector<Range>& w, const PPCContext& c, const u8*) {
  w.push_back({c.r3.u32 + (c.r4.u32 + 0x50F) * 4, 4});
  w.push_back({c.r3.u32 + (c.r4.u32 + 0x51C) * 4, 4});
}

// ================================================================================================
// NationWar ([825E2124]): the month's wars between the armies
// ================================================================================================
// +0 phase, +4 next phase, +8 the war mode bytes (progress +EFC: +0 on, +1 attacks left, +2 months
// left), +C, +14 the ten armies (12 bytes: army, alive, can fight), +8C the battle shown, +90
// battle count, +98 the battles (20 bytes: winner, loser, winner won, falls, ?; at most 21), +474
// the player's client army, +478.

// A random number in [low, high) (Random_Float).
double EvRandom(PPCContext& ctx, u8* base, double low, double high) {
  ctx.f1.f64 = low;
  ctx.f2.f64 = high;
  CallSet(ctx, base, 0x82173948, sub_82173948, 0, kF1 | kF2);
  return ctx.f1.f64;
}

// NationWar_PickWeightedArmy (821324A0): (war, armies, count): one of the armies at random, the
// weaker ones (ArmyValueA) more likely: weight (max + min - value) / (count * (max + min) - sum).
// Returns its index (0 when none was hit).
void Native_NationWar_PickWeightedArmy(PPCContext& ctx, u8* base) {
  const uint32_t armies = ctx.r4.u32;
  const int32_t count = S32(ctx.r5.u32);
  Frame frame(ctx, base, 0x100);
  const uint32_t values = frame.At(0x60), weights = frame.At(0x90);
  int32_t high = 0, low = 9999999, sum = 0;
  for (int32_t i = 0; i < count; ++i) {
    const int32_t v = int16_t(G(820CADE0, Load32(base, GM(ctx, base) + 0xC4), Load32(base, armies + 4 * i)));
    if (high < v) high = v;
    if (low > v) low = v;
    Store32(base, values + 4 * i, uint32_t(v));
    sum = int32_t(uint32_t(sum) + uint32_t(v));
  }
  const int32_t span = int32_t(uint32_t(low) + uint32_t(high));
  if (count > 0) {
    const double total = EvFloat(int32_t(uint32_t(span) * uint32_t(count) - uint32_t(sum)));
    for (int32_t i = 0; i < count; ++i)
      EvStoreF(base, weights + 4 * i,
               Fdivs(EvFloat(int32_t(uint32_t(span) - Load32(base, values + 4 * i))), total));
  }
  const double hit = EvRandom(ctx, base, EvLoadF(base, 0x82000CDC), EvLoadF(base, 0x82000CEC));  // [0, 1)
  double sum_weights = EvLoadF(base, 0x82000CDC);
  for (int32_t i = 0; i < count; ++i) {
    sum_weights = Fadds(EvLoadF(base, weights + 4 * i), sum_weights);
    if (!(sum_weights < hit)) {
      Ret(ctx, uint32_t(i));
      return;
    }
  }
  Ret(ctx, 0);
}

// NationWar_AttackRandomNation (82132730): an attacker picked (NationWar_PickWeightedArmy) among
// the armies that can fight and whose tier is within the war's limit (mode byte +0); after the
// nations are updated, a random one of its neighbours ([GM+E0], 40 bytes per army: count, list) is
// defeated: the battle is added (the defender falls), the territory changes hands, and the loser's
// ArmyValueA goes up by 3.
void Native_NationWar_AttackRandomNation(PPCContext& ctx, u8* base) {
  const uint32_t war = ctx.r3.u32;
  Frame frame(ctx, base, 0xC0);
  const uint32_t candidates = frame.At(0x60);
  uint32_t n = 0;
  for (uint32_t i = 0; i < 10; ++i) {
    const int32_t tier = S32(uint32_t(G(820D38C0, Load32(base, GM(ctx, base) + 0xE0), i + 1)));
    if (Load32(base, war + 0x1C + 12 * i) == 1 && tier <= int8_t(Load8(base, Load32(base, war + 8))))
      Store32(base, candidates + 4 * n++, i);
  }
  const uint32_t pick = uint32_t(G(821324A0, war, candidates, n));
  G(820D36C0, Load32(base, GM(ctx, base) + 0xE0));
  const uint32_t nations = Load32(base, GM(ctx, base) + 0xE0);
  const uint32_t attacker = Load32(base, candidates + 4 * pick);
  const double r = EvRandom(ctx, base, EvLoadF(base, 0x82000CDC), EvFloat(S32(Load32(base, nations + attacker * 40))));
  const uint32_t defender = Load32(base, nations + attacker * 40 + 4 + 4 * uint32_t(Fctiwz(r)));
  G(821325E0, war, defender, attacker + 1, 1, 0, 1);
  G(820D3840, Load32(base, GM(ctx, base) + 0xE0), defender, attacker + 1);
  G(820CAE08, Load32(base, GM(ctx, base) + 0xC4), defender - 1, 3);
}

// NationWar_RandomSkirmishes (82132868): each army that can fight, other than the player's client
// (+474), has a 1 in 10 chance to fight a random neighbour; a coin toss decides who wins; the
// battle is recorded (no fall; the whole pass stops once 21 are recorded) and the loser's
// ArmyValueA drops by 1 (the winner's is passed 0: only kept within 1..100).
void Native_NationWar_RandomSkirmishes(PPCContext& ctx, u8* base) {
  const uint32_t war = ctx.r3.u32;
  Frame frame(ctx, base, 0xD0);
  const uint32_t progress = Load32(base, GM(ctx, base) + 0xC4);
  G(820D36C0, Load32(base, GM(ctx, base) + 0xE0));
  const uint32_t nations = Load32(base, GM(ctx, base) + 0xE0);
  const double half = EvLoadF(base, 0x82000E0C), chance = EvLoadF(base, 0x82001120);
  const double one = EvLoadF(base, 0x82000CEC), zero = EvLoadF(base, 0x82000CDC);
  for (uint32_t i = 0; i < 10; ++i) {
    const uint32_t entry = war + 0x14 + 12 * i, neighbours = nations + 40 * i;
    if (Load32(base, entry + 8) == 0 || Load32(base, war + 0x474) == Load32(base, entry)) continue;
    if (!(EvRandom(ctx, base, zero, one) < chance)) continue;
    if (S32(Load32(base, neighbours)) <= 0) continue;
    const int32_t k = Fctiwz(EvRandom(ctx, base, zero, EvFloat(S32(Load32(base, neighbours)))));
    const uint32_t enemy = Load32(base, neighbours + 4 + 4 * uint32_t(k));
    const uint32_t won = EvRandom(ctx, base, zero, one) > half ? 1u : 0u;
    const int32_t count = S32(Load32(base, war + 0x90));
    if (count >= 21) return;
    const uint32_t battle = war + 0x98 + 20 * uint32_t(count);
    Store32(base, war + 0x90, uint32_t(count + 1));
    Store32(base, battle + 0x0, i + 1);
    Store32(base, battle + 0x4, enemy);
    Store32(base, battle + 0x8, won);
    Store32(base, battle + 0xC, 0);
    Store32(base, battle + 0x10, 0);
    const uint32_t winner = won ? i : enemy - 1, loser = won ? enemy - 1 : i;
    G(820CAE08, progress, winner, 0);
    G(820CAE08, progress, loser, uint32_t(-1));
  }
}
// The nation table ([GM+E0], 40 bytes per army), which Nations_Update changes before the
// neighbours are read.
void W_EvNations(std::vector<Range>& w, const u8* base) {
  if (const uint32_t nations = Load32(base, kEvGlobalManager + 0xE0)) w.push_back({nations, 40 * 11});
}
void W_NationWar_AttackRandomNation(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  w.push_back({c.r3.u32 + 0x14, 10 * 12});  // the armies: the loser can be out after this
  W_EvNations(w, base);
}
void W_NationWar_Battles(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  w.push_back({c.r3.u32 + 0x90, 8 + 21 * 20});
  W_EvNations(w, base);
}

// NationWar_SimulateMonth (821329F8): (war, with the player): the battles cleared, the player's
// mission result added; while war mode is on (+0; switched off when the counters are out of
// range), attacks left / (months left + 1) attacks (the fraction rounded up at random), then both
// counters go down (mode off when no attacks are left); after story stage 1 the skirmishes.
void Native_NationWar_SimulateMonth(PPCContext& ctx, u8* base) {
  const uint32_t war = ctx.r3.u32, with_player = ctx.r4.u32;
  Frame frame(ctx, base, 0x90);
  Store32(base, war + 0x90, 0);
  Store32(base, war + 0x474, 0);
  Store32(base, war + 0xC, 0);
  if (S32(with_player) != 0) G(82132648, war);
  uint32_t mode = Load32(base, war + 8);
  const int32_t months = int8_t(Load8(base, mode + 2));
  if (Load8(base, mode + 1) >= 128 || months < 0) Store8(base, mode, 0);
  int32_t attacks = 0;
  if (int8_t(Load8(base, Load32(base, war + 8))) > 0) {
    mode = Load32(base, war + 8);
    const double share = Fdivs(EvFloat(int8_t(Load8(base, mode + 1))), EvFloat(months + 1));
    attacks = Fctiwz(share);
    const double fraction = Fsubs(share, EvFloat(attacks));
    if (fraction > EvRandom(ctx, base, EvLoadF(base, 0x82000CDC), EvLoadF(base, 0x82000CEC))) ++attacks;
    for (int32_t i = 0; i < attacks; ++i) G(82132730, war);
  }
  mode = Load32(base, war + 8);
  if (int8_t(Load8(base, mode)) > 0) {
    Store8(base, mode + 1, uint8_t(Load8(base, mode + 1) - uint32_t(attacks)));
    Store8(base, Load32(base, war + 8) + 2, uint8_t(Load8(base, Load32(base, war + 8) + 2) - 1));
    if (Load8(base, Load32(base, war + 8) + 1) == 0) Store8(base, Load32(base, war + 8), 0);
  }
  if (int16_t(Load16(base, Load32(base, GM(ctx, base) + 0xC4) + 8)) > 1) G(82132868, war);
}
void W_NationWar_SimulateMonth(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  w.push_back({c.r3.u32 + 0xC, 4});
  w.push_back({c.r3.u32 + 0x90, 4});
  w.push_back({c.r3.u32 + 0x474, 4});
  w.push_back({Load32(base, c.r3.u32 + 8), 3});
}

// ================================================================================================
// WSArrange: the character list of the arrange screen
// ================================================================================================

// WSArrange_BuildCharList (82136310): the player's army name (+B8, nation 12) and the player's
// characters (nation 12 in the status byte +1, low 7 bits) as 0x50-byte entries from +210 (count
// +2970): +0 class name, +4 level, +8 max HP, +C max SP, +10 exp (+4 of the status), +14 the six
// attributes, +2C the six resistances, +44 id, +48 order (s16), +4C name. Then the pointers to them
// (+2790, 120 slots) sorted by order (qsort with CharEntry_CompareByOrder).
void Native_WSArrange_BuildCharList(PPCContext& ctx, u8* base) {
  const uint32_t screen = ctx.r3.u32;
  Frame frame(ctx, base, 0x90);
  const uint32_t table = Load32(base, GM(ctx, base) + 0xC0);
  Store32(base, screen + 0xB8, uint32_t(G(820C9700, table, 12)));
  const int32_t characters = S32(uint32_t(G(820C8F70, table)));
  Store32(base, screen + 0x2970, 0);
  auto entry = [&] { return screen + 0x210 + 80 * Load32(base, screen + 0x2970); };
  for (int32_t i = 0; i < characters; ++i) {
    const uint32_t status = uint32_t(G(820C8FE0, table, uint32_t(i)));
    if ((Load8(base, Load32(base, status) + 1) & 0x7F) != 12) continue;
    Store16(base, entry() + 0x48, uint16_t(G(820D1A60, status)));
    Store32(base, entry() + 0x44, Load32(base, Load32(base, status) + 0x38));
    const int32_t id = int16_t(G(820D1A40, status));
    Store32(base, entry() + 0x4C, uint32_t(G(820C9368, table, uint32_t(id))));
    const int32_t job = int8_t(G(820D1AA0, status));
    Store32(base, entry() + 0x0, uint32_t(G(820C93F8, table, uint32_t(job))));
    Store32(base, entry() + 0x4, uint32_t(int32_t(int8_t(Load8(base, Load32(base, status))))));
    Store32(base, entry() + 0x8, uint32_t(G(820D2AA0, status)));
    Store32(base, entry() + 0xC, uint32_t(G(820D2B10, status)));
    Store32(base, entry() + 0x10, Load32(base, Load32(base, status) + 4));
    for (uint32_t k = 0; k < 6; ++k) {
      Store32(base, entry() + 0x14 + 4 * k, uint32_t(G(820D20D8, status, k)));
      Store32(base, entry() + 0x2C + 4 * k, uint32_t(G(820D1FD8, status, k)));
    }
    Store32(base, screen + 0x2970, Load32(base, screen + 0x2970) + 1);
  }
  const uint32_t sorted = screen + 0x2790;
  CallPure(ctx, base, 0x82209D60, sub_82209D60, sorted, 0, 480);
  for (int32_t i = 0; i < S32(Load32(base, screen + 0x2970)); ++i) Store32(base, sorted + 4 * i, screen + 0x210 + 80 * i);
  CallPure(ctx, base, 0x8220AE40, sub_8220AE40, sorted, Load32(base, screen + 0x2970), 4, 0x821362C8);
}
void W_WSArrange_BuildCharList(std::vector<Range>& w, const PPCContext& c, const u8*) {
  w.push_back({c.r3.u32 + 0xB8, 4});
  w.push_back({c.r3.u32 + 0x210, 0x2970 - 0x210 + 4});
}

// ================================================================================================
// ScrollList and the war's layouts
// ================================================================================================

constexpr uint32_t kEvCuePage = 0x82001A9C, kEvCueEnd = 0x82002990;

// ScrollList_HandleInput (8212F618): a list's input: LT / RT (buttons 8, 9, first match wins over
// 12, 13) page by the page size (+20), d-pad up / down (12, 13) step by one (ScrollList_Prev /
// Next, wrapping). List: +0 the previous cursor, +4 cursor, +8 count, +14 top row, +18 the cursor's
// row on screen, +1C the previous one. Cues: cursor, page, or "at the end" when nothing moved.
// Returns the button, or 0x7FFFFFFF.
void Native_ScrollList_HandleInput(PPCContext& ctx, u8* base) {
  const uint32_t list = ctx.r3.u32;
  Frame frame(ctx, base, 0x90);
  int32_t step = 0, page = 0;
  uint32_t button = 0x7FFFFFFF;
  const uint32_t input = Input(ctx, base);
  if (G(820C70E0, input, 8, 3) != 0) page = -1, button = 8;
  else if (G(820C70E0, input, 9, 3) != 0) page = 1, button = 9;
  else if (G(820C70E0, input, 12, 3) != 0) step = -1, button = 12;
  else if (G(820C70E0, input, 13, 3) != 0) step = 1, button = 13;
  const int32_t cursor = S32(Load32(base, list + 4)), row = S32(Load32(base, list + 0x18));
  Store32(base, list + 0, uint32_t(cursor));
  Store32(base, list + 0x1C, uint32_t(row));
  auto field = [&](uint32_t at) { return S32(Load32(base, list + at)); };
  auto set = [&](uint32_t at, int32_t v) { Store32(base, list + at, uint32_t(v)); };
  auto keep_row = [&] {  // the cursor stays on the same row of the new page
    set(4, row + field(0x14));
    PlayCue(ctx, base, kEvCuePage);
  };
  if (step != 0) {
    if (step > 0) G(8212F4E0, list, 1);
    else G(8212F558, list, 1);
    PlayCue(ctx, base, field(0) == field(4) ? kEvCueEnd : kCueCursor);
  } else if (page < 0) {
    if (field(0x14) > 0) {
      set(0x14, field(0x14) - field(0x20));
      if (field(0x14) < 0) set(0x14, 0);
      keep_row();
    } else if (cursor > 0) {
      set(4, 0);
      PlayCue(ctx, base, kEvCuePage);
    } else {
      PlayCue(ctx, base, kEvCueEnd);
    }
  } else if (page > 0) {
    const int32_t size = field(0x20), top = size + field(0x14), count = field(8);
    if (top < count) {
      set(0x14, top);
      if (top + size > count) set(0x14, count - size);
      keep_row();
    } else if (cursor < count - 1) {
      set(4, count - 1);
      PlayCue(ctx, base, kEvCuePage);
    } else {
      PlayCue(ctx, base, kEvCueEnd);
    }
  }
  set(0x18, field(4) - field(0x14));
  Ret(ctx, button);
}

// NationWar_LoadUi (82133998): the War.uia (+47C, node "10") and Ruin.uia (+4F8, node "12")
// layouts of the World layer, the four war word textures ICON\WORD\war00..03 (+4CC..+4D8), the
// nodes bound (NationWar_BindUiNodes), and the six warning icons ICON\ETC\waring1..6 (+4DC..).
void Native_NationWar_LoadUi(PPCContext& ctx, u8* base) {
  const uint32_t war = ctx.r3.u32;
  Frame frame(ctx, base, 0xC0);
  const uint32_t path = frame.At(0x50);
  auto layout = [&](uint32_t node) {  // "World" layer
    const uint32_t layer = uint32_t(G(821F5B20, Load32(base, GM(ctx, base) + 0xE8), 0x82004E50));
    return uint32_t(G(821F64F0, layer, node));
  };
  Store32(base, war + 0x47C, layout(0x82004E4C));  // "10"
  Store32(base, war + 0x4F8, layout(0x8200347C));  // "12"
  CallVirtual(ctx, base, Load32(base, war + 0x4F8), 0x24, 0x82004E40);  // loads "Ruin.uia"
  CallVirtual(ctx, base, Load32(base, war + 0x47C), 0x24, 0x82004E38);  // loads "War.uia"
  static constexpr uint32_t kWords[4] = {0x82004E28, 0x82004E18, 0x82004E08, 0x82004DF8};  // ICON\WORD\war00..03
  for (uint32_t i = 0; i < 4; ++i)
    Store32(base, war + 0x4CC + 4 * i, uint32_t(CallVirtual(ctx, base, Load32(base, kEvFiles), 0x40, kWords[i], 0)));
  G(82132BA0, war);
  for (uint32_t i = 1; i <= 6; ++i) {
    CallPure(ctx, base, 0x82209E00, sub_82209E00, path, 0x82004DF0, 0x82004DE0, i);  // "%s%d", "ICON\ETC\waring"
    Store32(base, war + 0x4DC + 4 * (i - 1), uint32_t(CallVirtual(ctx, base, Load32(base, kEvFiles), 0x40, path, 0)));
  }
}
void W_NationWar_LoadUi(std::vector<Range>& w, const PPCContext& c, const u8*) {
  w.push_back({c.r3.u32 + 0x47C, 4});
  w.push_back({c.r3.u32 + 0x4CC, 0x30});
}

// ================================================================================================
// NationWar_UpdatePhase: the war screen's phases
// ================================================================================================
// Phases (+0; the next one goes to +4, NationWar_Update switches): 1 the attack text (Ruin's word
// +4F4 animated), 2 War.uia plays in, 3 the three attack arrows (+4C0) animated, 4 the winner shown,
// 5 War.uia plays out, 6 the attacker highlighted, 7 regions handed over, 8 the ruin textures, 9 the
// 3D map, 10 the conquest effect, 11 Ruin.uia plays in, 12 the 3D map off, 13 the next battle,
// 14 done.

// One step of a looping node animation (+168 time, +164 length) by dt, then the node posed.
void EvLoopNode(PPCContext& ctx, u8* base, uint32_t node, double dt) {
  double time = Fadds(EvLoadF(base, node + 0x168), dt);
  const double length = EvLoadF(base, node + 0x164);
  if (time > length) time = Fsubs(time, length);
  EvStoreF(base, node + 0x168, time);
  ctx.r3.u64 = node;
  ctx.r5.u64 = 0;
  ctx.f1.f64 = EvLoadF(base, 0x82000CDC);  // 0
  CallSet(ctx, base, 0x821FF158, sub_821FF158, kR3 | kR5, kF1);
}

// A scene's play-in / play-out step: nonzero while it moves.
bool EvSceneStep(PPCContext& ctx, u8* base, uint32_t address, GuestFn fn, uint32_t scene, double dt) {
  ctx.r3.u64 = scene;
  ctx.f1.f64 = dt;
  return CallSet(ctx, base, address, fn, kR3, kF1) != 0;
}

// NationWar_UpdatePhase (82133B60): (war, f1 dt): the 2D map's colours, the phase's animation and
// its end (into +4), the phase timer (+51C): phases 1, 3 and 10 move on after 2.5 s, 6 and 8 after
// 1 s, or any of these earlier, and the waiting ones (4, 12) at once, with A.
void Native_NationWar_UpdatePhase(PPCContext& ctx, u8* base) {
  const uint32_t war = ctx.r3.u32;
  const double dt = ctx.f1.f64;
  Frame frame(ctx, base, 0x80);
  G(821360F0, Load32(base, kEvMap2D));
  auto next = [&](uint32_t phase) { Store32(base, war + 4, phase); };
  auto next_battle = [&] {  // +8C the battle shown, of +90
    Store32(base, war + 0x8C, Load32(base, war + 0x8C) + 1);
    next(Load32(base, war + 0x8C) == Load32(base, war + 0x90) ? 14 : 1);
  };
  switch (S32(Load32(base, war))) {
    case 1: EvLoopNode(ctx, base, Load32(base, war + 0x4F4), dt); break;
    case 2:
      if (!EvSceneStep(ctx, base, 0x82201DF8, sub_82201DF8, Load32(base, war + 0x47C), dt)) next(3);
      break;
    case 3:
      for (uint32_t i = 0; i < 3; ++i) EvLoopNode(ctx, base, Load32(base, war + 0x4C0 + 4 * i), dt);
      break;
    case 5:
      if (EvSceneStep(ctx, base, 0x82201E18, sub_82201E18, Load32(base, war + 0x47C), dt)) break;
      if (Load32(base, Load32(base, war + 0x94) + 0x10) != 0) next(6);  // the battle shown (+94) ends in a fall
      else next_battle();
      break;
    case 7: next(8); break;
    case 9: next(10); break;
    case 11:
      if (!EvSceneStep(ctx, base, 0x82201DF8, sub_82201DF8, Load32(base, war + 0x4F8), dt)) next(12);
      break;
    case 13: next_battle(); break;
    default: break;
  }
  const double time = Fadds(EvLoadF(base, war + 0x51C), dt);
  EvStoreF(base, war + 0x51C, time);
  const int32_t phase = S32(Load32(base, war));
  bool skip;
  if (phase == 1 || phase == 3 || phase == 10) skip = !(time < EvLoadF(base, 0x82004E58));  // 2.5
  else if (phase == 6 || phase == 8) skip = !(time < EvLoadF(base, 0x82000CEC));              // 1
  else skip = false;
  if (!skip && G(820C70E0, Input(ctx, base), kButtonA, 0) == 0) return;
  static constexpr struct { int32_t from, to; } kSkips[] = {{1, 2}, {3, 4}, {4, 5}, {6, 7}, {8, 9}, {10, 11}, {12, 13}};
  for (const auto& s : kSkips)
    if (phase == s.from) next(uint32_t(s.to));
}
void W_NationWar_UpdatePhase(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  const uint32_t war = c.r3.u32;
  w.push_back({war + 4, 4});
  w.push_back({war + 0x8C, 4});
  w.push_back({war + 0x51C, 4});
  for (const uint32_t at : {0x4F4u, 0x4C0u, 0x4C4u, 0x4C8u})
    if (const uint32_t node = Load32(base, war + at)) w.push_back({node + 0x168, 4});
}

// ================================================================================================
// WS2DMap_Load
// ================================================================================================

// WS2DMap_Load (82135758): the Map2D layout of the World layer (+244, node "00"): its label nodes
// Group3 (+2F4, off) and 0_DUMMY21 (+2F8), the 40 region nodes map_NN1 (+248), the 11 regions
// (+0, 20 bytes: +0 their nodes, +4 count, +8/+C the centre of the nodes' bounding box, rounded
// down) from a fixed table of node ranges, the layout file Map2D.uia, and the three highlight
// overlays (+2E8..+2F0: materials 1..3 of the layout's list +770).
void Native_WS2DMap_Load(PPCContext& ctx, u8* base) {
  const uint32_t map = ctx.r3.u32;
  Frame frame(ctx, base, 0x140);
  // The regions' first node and node count, as the original puts them on its stack.
  static constexpr uint32_t kCounts[11] = {6, 8, 1, 2, 1, 3, 5, 3, 6, 4, 1};
  static constexpr uint32_t kFirst[11] = {1, 21, 31, 29, 20, 37, 32, 17, 11, 7, 0};
  const uint32_t counts = frame.At(0x60), firsts = frame.At(0x90), name = frame.At(0xD0);
  for (uint32_t k = 0; k < 11; ++k) {
    Store32(base, counts + 4 * k, kCounts[k]);
    Store32(base, firsts + 4 * k, kFirst[k]);
  }
  const uint32_t layer = uint32_t(G(821F5B20, Load32(base, GM(ctx, base) + 0xE8), 0x82004E50));  // "World"
  const uint32_t layout = uint32_t(G(821F64F0, layer, 0x82004F78));                             // "00"
  Store32(base, map + 0x244, layout);
  Store32(base, map + 0x2F4, FindChild(ctx, base, layout, 0x82002604));                    // "Group3"
  Store32(base, map + 0x2F8, FindChild(ctx, base, Load32(base, map + 0x244), 0x8200263C)); // "0_DUMMY21"
  Store32(base, Load32(base, map + 0x2F4) + 0x25C, 0);
  for (uint32_t i = 0; i < 40; ++i) {
    CallPure(ctx, base, 0x82209E00, sub_82209E00, name, 0x82004F6C, i);  // "map_%02d1"
    Store32(base, map + 0x248 + 4 * i, FindChild(ctx, base, Load32(base, map + 0x244), name));
  }
  const double half = std::bit_cast<double>(Load64(base, 0x82001680)), low = EvLoadF(base, 0x82000CE0), high = EvLoadF(base, 0x82004F68);
  for (uint32_t k = 0; k < 11; ++k) {
    const uint32_t region = map + 20 * k;
    const uint32_t nodes = map + 0x248 + 4 * kFirst[k];
    Store32(base, region + 4, kCounts[k]);
    Store32(base, region + 0, nodes);
    double left = high, right = low, top = high, bottom = low;  // starts at 9999 / -1
    for (uint32_t i = 0; i < kCounts[k]; ++i) {
      const uint32_t node = Load32(base, nodes + 4 * i);
      const double x = EvLoadF(base, node + 0x1C), y = EvLoadF(base, node + 0x20);
      const double r = Fadds(EvLoadF(base, node + 0x44), x), b = Fadds(EvLoadF(base, node + 0x48), y);
      if (x < left) left = x;
      if (r > right) right = r;
      if (y < top) top = y;
      if (b > bottom) bottom = b;
    }
    const int32_t cy = Fctiwz(Fadds(bottom, top) * half), cx = Fctiwz(Fadds(right, left) * half);
    EvStoreF(base, region + 8, EvFloat(cx));
    EvStoreF(base, region + 0xC, EvFloat(cy));
  }
  CallVirtual(ctx, base, Load32(base, map + 0x244), 0x24, 0x82004F5C);  // loads "Map2D.uia"
  const uint32_t materials = Load32(base, Load32(base, map + 0x244) + 0x770);
  for (uint32_t i = 0; i < 3; ++i) Store32(base, map + 0x2E8 + 4 * i, uint32_t(G(821F66C8, materials, i + 1)));
}
void W_WS2DMap_Load(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  w.push_back({c.r3.u32, 11 * 20});
  w.push_back({c.r3.u32 + 0x244, 0xA4});
  w.push_back({c.r3.u32 + 0x2E8, 0x14});
  // the layout's material list, set by loading Map2D.uia (known here only on a reload)
  if (const uint32_t layout = Load32(base, c.r3.u32 + 0x244)) w.push_back({layout + 0x770, 4});
}

// ================================================================================================
// NationWar_BindUiNodes
// ================================================================================================

// NationWar_BindUiNodes (82132BA0): the War.uia nodes by name (+480..+4BC), mapa and mapa_l off,
// the layout's +510 cleared, the war word textures 3 and 2 (+4D0, +4CC) set on 0_DUMMY1 and
// 0_DUMMY (+498, +494) through a texture binding on the stack; the Ruin.uia nodes (+4FC..+508),
// the counters +50C..+518 cleared, the three arrow materials 6..8 (+4C0) and the word material 9
// (+4F4) of War.uia.
void Native_NationWar_BindUiNodes(PPCContext& ctx, u8* base) {
  const uint32_t war = ctx.r3.u32;
  Frame frame(ctx, base, 0x4D0);
  const uint32_t binding = frame.At(0x50);
  G(821FDF08, binding);
  static constexpr struct { uint32_t name, at; } kWarNodes[] = {
      {0x82004D40, 0x49C},  // Group311
      {0x82004D38, 0x4A0},  // Group31
      {0x82002604, 0x4A4},  // Group3
      {0x8200274C, 0x4A8},  // Group1
      {0x8200260C, 0x4AC},  // Group2
      {0x82001F28, 0x4B0},  // Group
      {0x8200263C, 0x480},  // 0_DUMMY21
      {0x820023F8, 0x484},  // 0_DUMMY2
      {0x82002630, 0x488},  // 0_DUMMY211
      {0x82002290, 0x48C},  // 0_DUMMY11
      {0x82002284, 0x490},  // 0_DUMMY111
      {0x8200229C, 0x498},  // 0_DUMMY1
      {0x82002270, 0x494},  // 0_DUMMY
      {0x82002404, 0x4B4},  // 0_README
      {0x82004D30, 0x4B8},  // mapa
      {0x82004D28, 0x4BC},  // mapa_l
  };
  for (const auto& n : kWarNodes) Store32(base, war + n.at, FindChild(ctx, base, Load32(base, war + 0x47C), n.name));
  Store32(base, Load32(base, war + 0x4B8) + 0x25C, 0);
  Store32(base, Load32(base, war + 0x4BC) + 0x25C, 0);
  Store32(base, Load32(base, war + 0x47C) + 0x510, 0);
  G(821FDE20, binding, Load32(base, war + 0x4D0));
  G(821FE270, Load32(base, war + 0x498), binding);
  G(821FDE20, binding, Load32(base, war + 0x4CC));
  G(821FE270, Load32(base, war + 0x494), binding);
  static constexpr struct { uint32_t name, at; } kRuinNodes[] = {
      {0x82002290, 0x4FC},  // 0_DUMMY11
      {0x82002270, 0x500},  // 0_DUMMY
      {0x8200229C, 0x504},  // 0_DUMMY1
      {0x820023F8, 0x508},  // 0_DUMMY2
  };
  for (const auto& n : kRuinNodes) Store32(base, war + n.at, FindChild(ctx, base, Load32(base, war + 0x4F8), n.name));
  for (const uint32_t at : {0x50Cu, 0x510u, 0x514u, 0x518u}) Store32(base, war + at, 0);
  for (uint32_t i = 0; i < 3; ++i)
    Store32(base, war + 0x4C0 + 4 * i, uint32_t(G(821F66C8, Load32(base, Load32(base, war + 0x47C) + 0x770), i + 6)));
  Store32(base, war + 0x4F4, uint32_t(G(821F66C8, Load32(base, Load32(base, war + 0x47C) + 0x770), 9)));
  G(821FDB18, binding);
}
void W_NationWar_BindUiNodes(std::vector<Range>& w, const PPCContext& c, const u8*) {
  w.push_back({c.r3.u32 + 0x480, 0x4C});
  w.push_back({c.r3.u32 + 0x4F4, 4});
  w.push_back({c.r3.u32 + 0x4FC, 0x20});
}

// ================================================================================================
// NationWar_Update
// ================================================================================================

// WS2DMap_SetNationHighlight (82135B28) on the 2D map: (nation, mode 0 off / 1..3, f1 strength).
void EvHighlight(PPCContext& ctx, u8* base, uint32_t map, uint32_t nation, uint32_t mode, double strength) {
  ctx.r3.u64 = map;
  ctx.r4.u64 = nation;
  ctx.r5.u64 = mode;
  ctx.f1.f64 = strength;
  CallSet(ctx, base, 0x82135B28, sub_82135B28, kR3 | kR4 | kR5, kF1);
}

// NationWar_Update (82133F08): (war, f1 dt): 1 while the war screen runs, 0 when it is done.
// On a new phase (+4 differs from +0): the timer +51C reset; leaving phase 7, 10 or 13 starts a
// fade (kind 4, +478 waits for it; 10 also turns the 3D map off, 13 releases the ruin textures);
// then the new phase's entry action, for the battle shown (+94: +0 attacker, +4 defender):
//   1 the 3D map off, the battle's text, highlights cleared but the two armies (mode 2, the
//     defender at 0.5), the word animation from 0;  2 both highlights off;  3 the arrows from 0;
//   4 the winner shown;  6 the attacker off, the defender mode 3;  7 the regions handed over and
//   the attacker off;  8 the ruin textures;  9 the 3D map on, focused on the defender;
//   10 the conquest effect;  11 the 3D map off, Ruin.uia reset and started;  14 the fade unless
//   one runs, the ruin textures released, and 0 is returned without taking the phase.
// Same phase: while the fade runs (+478) nothing else; else the phase 1 cue at its start and
// NationWar_UpdatePhase; at phase 14 returns 0.
void Native_NationWar_Update(PPCContext& ctx, u8* base) {
  const uint32_t war = ctx.r3.u32;
  const double dt = ctx.f1.f64;
  Frame frame(ctx, base, 0x4D0);
  const uint32_t binding = frame.At(0x50);
  const uint32_t map = Load32(base, kEvMap2D);
  G(821FDF08, binding);
  auto finish = [&](uint32_t result) {
    G(821FDB18, binding);
    Ret(ctx, result);
  };
  const int32_t phase = S32(Load32(base, war));
  if (S32(Load32(base, war + 4)) == phase) {
    if (Load32(base, war + 0x478) != 0) {
      if (Load32(base, Load32(base, kEvUiFade) + 0x1CE84) == 0) Store32(base, war + 0x478, 0);
      finish(1);
      return;
    }
    if (phase == 1 && EvLoadF(base, war + 0x51C) == EvLoadF(base, 0x82000CDC))
      PlayCue(ctx, base, 0x82004E70);
    if (phase == 14) {
      finish(0);
      return;
    }
    ctx.r3.u64 = war;
    ctx.f1.f64 = dt;
    CallSet(ctx, base, 0x82133B60, sub_82133B60, kR3, kF1);
    finish(1);
    return;
  }
  const double zero = EvLoadF(base, 0x82000CDC);
  EvStoreF(base, war + 0x51C, zero);
  if (phase == 7 || phase == 10 || phase == 13) {
    G(820DD580, Load32(base, kEvUiFade), 4);
    Store32(base, war + 0x478, 1);
    if (phase == 10) Store32(base, Load32(base, kEvStage) + 8, 0);
    if (phase == 13) G(82133478, war);
  }
  auto battle = [&](uint32_t at) { return Load32(base, Load32(base, war + 0x94) + at); };
  auto pose_from_start = [&](uint32_t node) {
    EvStoreF(base, node + 0x168, zero);
    ctx.r3.u64 = node;
    ctx.r5.u64 = 0;
    ctx.f1.f64 = zero;
    CallSet(ctx, base, 0x821FF158, sub_821FF158, kR3 | kR5, kF1);
  };
  switch (S32(Load32(base, war + 4))) {
    case 1:
      Store32(base, Load32(base, kEvStage) + 8, 0);
      G(82132F28, war);
      G(82135BA8, map, 0);
      EvHighlight(ctx, base, map, battle(0), 2, zero);
      EvHighlight(ctx, base, map, battle(4), 2, EvLoadF(base, 0x82000E0C));  // 0.5
      pose_from_start(Load32(base, war + 0x4F4));
      break;
    case 2:
      EvHighlight(ctx, base, map, battle(0), 0, zero);
      EvHighlight(ctx, base, map, battle(4), 0, zero);
      break;
    case 3:
      for (uint32_t i = 0; i < 3; ++i) pose_from_start(Load32(base, war + 0x4C0 + 4 * i));
      break;
    case 4: G(821331D8, war); break;
    case 6:
      EvHighlight(ctx, base, map, battle(0), 0, zero);
      EvHighlight(ctx, base, map, battle(4), 3, zero);
      break;
    case 7:
      G(82135BE8, map, battle(0), battle(4));
      EvHighlight(ctx, base, map, battle(0), 0, zero);
      break;
    case 8: G(821332B8, war, battle(4)); break;
    case 9:
      Store32(base, Load32(base, kEvStage) + 8, 1);
      G(82135468, Load32(base, kEvScene), battle(4), 1);
      break;
    case 10: G(82135500, Load32(base, kEvScene), battle(4)); break;
    case 11:
      Store32(base, Load32(base, kEvStage) + 8, 0);
      ctx.r3.u64 = Load32(base, war + 0x4F8);
      ctx.f1.f64 = zero;
      CallSet(ctx, base, 0x82201E30, sub_82201E30, kR3, kF1);
      EvSceneStep(ctx, base, 0x82201DF8, sub_82201DF8, Load32(base, war + 0x4F8), zero);
      break;
    case 14:
      if (Load32(base, war + 0x478) == 0) G(820DD580, Load32(base, kEvUiFade), 4);
      G(82133478, war);
      finish(0);
      return;
    default: break;
  }
  Store32(base, war, Load32(base, war + 4));
  finish(1);
}
void W_NationWar_Update(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  const uint32_t war = c.r3.u32;
  w.push_back({war, 8});  // the phase and the next one, which NationWar_UpdatePhase picks
  w.push_back({war + 0x8C, 0xC});
  w.push_back({war + 0x50C, 0x10});
  w.push_back({war + 0x478, 4});
  w.push_back({war + 0x51C, 4});
  w.push_back({Load32(base, kEvStage) + 8, 4});
  for (const uint32_t at : {0x4F4u, 0x4C0u, 0x4C4u, 0x4C8u})
    if (const uint32_t node = Load32(base, war + at)) w.push_back({node + 0x168, 4});
}

// ================================================================================================
// WorldSceneManager_LoadScene
// ================================================================================================

// WorldSceneManager_LoadScene (82134FD0): the 3D world map: SCENE\04161\0416100.XXM as the scene
// root (+1430, file system slot 0x28, added to the loaded scenes [825E2344]); for the 13 nation
// slots the model of their state (SCENE\04161\0<id>.XXM, slot 0x30, attached to the root by slot
// 0x14): +143C the one shown now, +1470 the other one when an army's alive and can-fight flags
// (NationWar entry +4, +8) differ (the fallen model after a conquest); the war effects preloaded
// (0xA31C4 / 0xA3228 per battle, the two selection effects 0xA3354 / 0xA33B8); the World UI
// node "11" (+14CC), the scene camera (+1434), and the camera controller switched on at distance
// 335.15, angle -28.56, height 42.58, +40 90, looking at the scene's target +14B0.
void Native_WorldSceneManager_LoadScene(PPCContext& ctx, u8* base) {
  const uint32_t scene = ctx.r3.u32;
  Frame frame(ctx, base, 0x240);
  // Model ids per nation slot, alive and fallen (0: none), as the original puts them on its stack.
  static constexpr uint32_t kAlive[13] = {416165, 416155, 416162, 416167, 416161, 416158, 416163,
                                          416160, 416159, 416157, 416156, 0, 416166};
  static constexpr uint32_t kFallen[13] = {0, 416168, 416175, 416177, 416174, 416171, 416176,
                                           416173, 416172, 416170, 416169, 0, 0};
  const uint32_t alive = frame.At(0x50), fallen = frame.At(0x90), path = frame.At(0xD0);
  constexpr uint32_t kDir = 0x82004EEC;  // "SCENE\04161\"
  const uint32_t camera_source = Load32(base, kEvSceneCamera);
  CallPure(ctx, base, 0x82209E00, sub_82209E00, path, 0x82004EDC, kDir);  // "%s0416100.XXM"
  const uint32_t root = uint32_t(CallVirtual(ctx, base, Load32(base, kEvFiles), 0x28, path, 0));
  Store32(base, scene + 0x1430, root);
  G(82174C40, Load32(base, kEvLoadedScene), root);
  for (uint32_t k = 0; k < 13; ++k) {
    Store32(base, alive + 4 * k, kAlive[k]);
    Store32(base, fallen + 4 * k, kFallen[k]);
  }
  auto load = [&](uint32_t slot, uint32_t id) {
    if (id == 0) {
      Store32(base, slot, 0);
      return;
    }
    CallPure(ctx, base, 0x82209E00, sub_82209E00, path, 0x82004ED0, kDir, id);  // "%s0%d.XXM"
    const uint32_t model = uint32_t(CallVirtual(ctx, base, Load32(base, kEvFiles), 0x30, path, 0));
    Store32(base, slot, model);
    CallVirtual(ctx, base, model, 0x14, Load32(base, scene + 0x1430));
  };
  for (uint32_t k = 0; k < 13; ++k) {
    uint32_t now = Load32(base, alive + 4 * k), other = 0;
    if (k >= 1 && k <= 10) {
      const uint32_t army = uint32_t(G(82132B60, Load32(base, kEvNationWar), k));
      now = Load32(base, (Load32(base, army + 4) != 0 ? alive : fallen) + 4 * k);
      other = Load32(base, (Load32(base, army + 8) != 0 ? alive : fallen) + 4 * k);
      if (other == now) other = 0;
    }
    load(scene + 0x143C + 4 * k, now);
    load(scene + 0x1470 + 4 * k, other);
  }
  for (int32_t i = 0; i < S32(Load32(base, Load32(base, kEvNationWar) + 0xC)); ++i) {
    G(820CD160, Load32(base, kEvEffects), 0xA31C4, 0);
    G(820CD160, Load32(base, kEvEffects), 0xA3228, 0);
  }
  G(820CD160, Load32(base, kEvEffects), 0xA3354, 0);
  G(820CD160, Load32(base, kEvEffects), 0xA33B8, 0);
  const uint32_t layer = uint32_t(G(821F5B20, Load32(base, GM(ctx, base) + 0xE8), 0x82004E50));  // "World"
  Store32(base, scene + 0x14CC, uint32_t(G(821F64F0, layer, 0x82004ECC)));                       // "11"
  Store32(base, scene + 0x1434, Load32(base, camera_source + 0x134));
  G(8212FFD0, Load32(base, kEvCamera));
  const uint32_t cam = Load32(base, kEvCamera);
  Store32(base, cam + 0x8, Load32(base, 0x82004EC4));   // 335.15
  Store32(base, cam + 0x10, Load32(base, 0x82004EC8));  // 42.58
  Store32(base, cam + 0xC, Load32(base, 0x82004EC0));   // -28.56
  Store32(base, cam + 0x48, 0);
  Store32(base, cam + 0x40, Load32(base, 0x82001624));  // 90
  EvCopy16(base, Load32(base, kEvCamera) + 0x20, scene + 0x14B0);
  G(8212FFA8, Load32(base, kEvCamera));
}
void W_WorldSceneManager_LoadScene(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  w.push_back({c.r3.u32 + 0x1430, 0x78});
  w.push_back({c.r3.u32 + 0x14CC, 4});
  if (const uint32_t cam = Load32(base, kEvCamera)) w.push_back({cam, 0x50});
}

// ================================================================================================
// NationWar_Draw
// ================================================================================================

// NationWar_Draw (82133548): phases 11..13 draw Ruin.uia only (12 with the button help, text
// 1007). Otherwise the 2D map and War.uia; at phase 1 (no fade) the warning icon matching the word
// animation's alpha (+4F4 +30 / 10, at most 5) drawn on every region of the defender (align 17);
// at phase 3 the map markers mapa / mapa_l drawn three more times, 24 apart, with the three arrows'
// alphas; from phase 3 (but not 6, 7) the texts in the README box (+4B4: x +1C, y +20, line
// height +48 / 4): the battle's line (+23C), "fallen" (text 10131) when the battle has one (+C);
// from phase 4 the loser's line (+3E0) unless the attacker lost (+8), and the result (+2C8); at
// phase 4 the button help.
void Native_NationWar_Draw(PPCContext& ctx, u8* base) {
  const uint32_t war = ctx.r3.u32;
  Frame frame(ctx, base, 0x580);
  const uint32_t count = frame.At(0x70), help = frame.At(0x78), ys = frame.At(0x80), xs = frame.At(0xB0),
                 binding = frame.At(0xE0);
  const uint32_t drawer = Load32(base, GM(ctx, base) + 4);
  auto help_bar = [&] {  // one pair: button 0, text 1007
    Store32(base, help, 0);
    Store32(base, help + 4, Text(ctx, base, Load32(base, GM(ctx, base) + 0xC0), 1007));
    G(820DE2B0, Load32(base, kEvUiHelp), help, 1);
  };
  const int32_t phase = S32(Load32(base, war));
  if (phase == 11 || phase == 12 || phase == 13) {
    G(821FE0D8, Load32(base, war + 0x4F8));
    if (S32(Load32(base, war)) == 12) help_bar();
    return;
  }
  G(82135C28, Load32(base, kEvMap2D), 0);
  G(821FE0D8, Load32(base, war + 0x47C));
  G(821FDF08, binding);
  if (S32(Load32(base, war)) == 1 && Load32(base, war + 0x478) == 0) {
    const int32_t icon = std::min(DivW(Load8(base, Load32(base, war + 0x4F4) + 0x30), 10), 5);
    G(821FDE20, binding, Load32(base, war + 0x4DC + 4 * uint32_t(icon)));
    G(82135700, Load32(base, kEvMap2D), Load32(base, Load32(base, war + 0x94) + 4), xs, ys, count);
    for (int32_t i = 0; i < S32(Load32(base, count)); ++i) {
      ctx.r5.u64 = binding;
      ctx.r6.u64 = 0xFFFFFFFF;
      ctx.r7.u64 = 17;
      ctx.f1.f64 = EvLoadF(base, xs + 4 * i);
      ctx.f2.f64 = EvLoadF(base, ys + 4 * i);
      ctx.f3.f64 = ctx.f4.f64 = EvLoadF(base, 0x82000CE0);  // -1: the sprite's own size
      CallSet(ctx, base, 0x820DBB68, sub_820DBB68, kR5 | kR6 | kR7, kF1 | kF2 | kF3 | kF4);
    }
  }
  const int32_t now = S32(Load32(base, war));
  if (now != 1 && !(now > 5 && now <= 7)) {
    const double zero = EvLoadF(base, 0x82000CDC);
    if (now == 3) {
      const uint32_t mapa = Load32(base, war + 0x4B8), mapa_l = Load32(base, war + 0x4BC);
      const double x_l = EvLoadF(base, mapa_l + 0x1C), x = EvLoadF(base, mapa + 0x1C);
      const double step = EvLoadF(base, 0x820039C0);  // 24
      Store32(base, mapa + 0x25C, 1);
      Store32(base, Load32(base, war + 0x4BC) + 0x25C, 1);
      double offset = zero;
      for (uint32_t k = 0; k < 3; ++k) {
        const uint8_t alpha = Load8(base, Load32(base, war + 0x4C0 + 4 * k) + 0x30);
        Store8(base, Load32(base, war + 0x4B8) + 0x40, alpha);
        Store8(base, Load32(base, war + 0x4BC) + 0x40, alpha);
        EvStoreF(base, Load32(base, war + 0x4B8) + 0x1C, Fadds(x, offset));
        EvStoreF(base, Load32(base, war + 0x4BC) + 0x1C, Fadds(x_l, offset));
        G(821FE0D8, Load32(base, war + 0x4BC));
        G(821FE0D8, Load32(base, war + 0x4B8));
        offset = Fadds(offset, step);
      }
      Store8(base, Load32(base, war + 0x4B8) + 0x40, 0xFF);
      Store8(base, Load32(base, war + 0x4BC) + 0x40, 0xFF);
      EvStoreF(base, Load32(base, war + 0x4B8) + 0x1C, x);
      EvStoreF(base, Load32(base, war + 0x4BC) + 0x1C, x_l);
      Store32(base, Load32(base, war + 0x4B8) + 0x25C, 0);
      Store32(base, Load32(base, war + 0x4BC) + 0x25C, 0);
    }
    const uint32_t box = Load32(base, war + 0x4B4);
    const double line = Fmuls(EvLoadF(base, box + 0x48), EvLoadF(base, 0x82001648));  // height / 4
    const double x = EvLoadF(base, box + 0x1C);
    double y = EvLoadF(base, box + 0x20);
    auto text = [&](uint32_t s, double at) {
      ctx.r3.u64 = drawer;
      ctx.r6.u64 = s;
      ctx.r7.u64 = 0;
      ctx.r8.u64 = 0xFFFFFFFF;
      ctx.f1.f64 = x;
      ctx.f2.f64 = at;
      ctx.f3.f64 = ctx.f4.f64 = EvLoadF(base, 0x82000CEC);  // scale 1
      ctx.f5.f64 = ctx.f6.f64 = EvLoadF(base, 0x82001834);  // 5000
      ctx.f7.f64 = ctx.f8.f64 = zero;
      CallSet(ctx, base, 0x821788B8, sub_821788B8, kR3 | kR6 | kR7 | kR8, 0xFF);
    };
    const int32_t shown = S32(Load32(base, war));
    if (shown >= 3) {
      text(war + 0x23C, y);
      if (Load32(base, Load32(base, war + 0x94) + 0xC) != 0) {
        y = Fadds(line, y);
        text(Text(ctx, base, Load32(base, GM(ctx, base) + 0xC0), 10131), y);
      }
    }
    if (S32(Load32(base, war)) >= 4) {
      if (Load32(base, Load32(base, war + 0x94) + 8) == 0) {
        y = Fadds(line, y);
        text(war + 0x3E0, y);
      }
      text(war + 0x2C8, Fadds(line, y));
    }
    if (S32(Load32(base, war)) == 4) help_bar();
  }
  G(821FDB18, binding);
}
void W_NationWar_Draw(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  for (const uint32_t at : {0x4B8u, 0x4BCu})
    if (const uint32_t node = Load32(base, c.r3.u32 + at)) {
      w.push_back({node + 0x1C, 4});
      w.push_back({node + 0x40, 1});
      w.push_back({node + 0x25C, 4});
    }
}

// ================================================================================================
// WorldMapStage_Load
// ================================================================================================

constexpr uint32_t kEvFlowStart = 0x825E2194;  // WSWorldMapFlow ([825E2194])

// WorldMapStage_Load (821345B0): (stage): the world map's loading, after the loader is idle:
// the file system's owner (+228, +224 "owned") taken by this stage if free; the "All" UI layers,
// the 41 nation banners, the 2D map, the war's layouts, the archive 04161.xaf, the flow, the 3D
// scene (stage +C), the month's scene file SCENE 0416100 + (month - 1) % 12 .SCN; the loader's
// groups 4 and 3 released, the effects finished, the owner given back; the sound effects 5020010,
// 5020011, 5030068, and for story stage / 100 in 1..5 its BGM ([GM+C0] +37CC + 4 * n, "%07i").
void Native_WorldMapStage_Load(PPCContext& ctx, u8* base) {
  const uint32_t stage = ctx.r3.u32;
  Frame frame(ctx, base, 0x250);
  const uint32_t banners = frame.At(0x50), bgm = frame.At(0x100), archive_path = frame.At(0x110);
  G(82179A48, Load32(base, GM(ctx, base) + 0xFC));
  while (G(8217A780, Load32(base, kEvLoader)) == 0) {}
  {
    const uint32_t files = Load32(base, kEvFiles);
    const uint32_t owner = Load32(base, files + 0x228);
    if (owner != 0 && owner != stage) {
      Store32(base, files + 0x224, 0);
    } else {
      Store32(base, files + 0x228, stage);
      Store32(base, files + 0x224, 1);
    }
  }
  G(821815B8);
  G(821F5E80, Load32(base, GM(ctx, base) + 0xE8), 0x82004E98);  // "All"
  G(821815B8);
  auto release_group = [&](uint32_t kind) {
    const uint32_t files = Load32(base, kEvFiles);
    G(820C6300, files, uint32_t(G(8217A7B8, Load32(base, kEvLoader), kind)));
  };
  release_group(4);
  static constexpr uint32_t kBanners[41] = {1,   5,   6,   15,  16,  41,  42,  43,  60,  61,  63,
                                            74,  75,  113, 152, 231, 232, 233, 234, 235, 236, 237,
                                            239, 240, 241, 242, 243, 244, 245, 246, 247, 248, 249,
                                            250, 251, 253, 254, 255, 256, 257, 258};
  for (uint32_t i = 0; i < 41; ++i) Store32(base, banners + 4 * i, kBanners[i]);
  G(820DCC40, Load32(base, GM(ctx, base) + 0x114), banners, 41);
  G(820DD098, Load32(base, GM(ctx, base) + 0x114));
  G(82135758, Load32(base, kEvMap2D));
  G(82133998, Load32(base, kEvNationWar));
  CallPure(ctx, base, 0x82209E00, sub_82209E00, archive_path, 0x820020BC, 4161);  // "%05d.xaf"
  const uint32_t archive = uint32_t(G(8217AC00, Load32(base, kEvLoader), archive_path));
  G(820C6300, Load32(base, kEvFiles), archive);
  G(82158F50, Load32(base, kEvFlowStart));
  G(82134FD0, Load32(base, stage + 0xC));
  const int32_t month = S32(uint32_t(G(820C8B18, Load32(base, GM(ctx, base) + 0xC0)))) - 1;
  const int32_t scene_id = month - DivW(month, 12) * 12 + 416100;
  const uint32_t files = Load32(base, kEvFiles);
  const uint32_t name = uint32_t(G(82173CF8, uint32_t(scene_id), 0x82001E90));  // ".SCN"
  const uint32_t scn = uint32_t(CallVirtual(ctx, base, files, 0x50, name));
  if (scn != 0) {
    G(82173C48, scn);
    G(820FC2F8, Load32(base, stage + 0xC), scn);
    G(820C7D68, Load32(base, GM(ctx, base) + 0x18), scn);
    release_group(4);
    G(820C8708, Load32(base, GM(ctx, base) + 0x1C), scn);
  }
  G(8217A6B0, Load32(base, kEvLoader), archive);
  release_group(3);
  G(820CD1C8, Load32(base, kEvEffects));
  if (Load32(base, Load32(base, kEvFiles) + 0x228) == stage) {
    Store32(base, Load32(base, kEvFiles) + 0x228, 0);
    Store32(base, Load32(base, kEvFiles) + 0x224, 0);
  }
  G(82179AD8, Load32(base, GM(ctx, base) + 0xFC));
  G(820FBDF0, Load32(base, stage + 0xC));
  G(82173D78);
  for (const uint32_t sound : {0x820020E4u, 0x82004E90u, 0x82004E70u})  // 5020010, 5020011, 5030068
    G(8217CF60, Load32(base, kAudio), sound);
  G(8217D098, Load32(base, kAudio));
  const int32_t part = DivW(int16_t(Load16(base, Load32(base, GM(ctx, base) + 0xC4) + 6)), 100);
  if (part >= 1 && part <= 5) {
    const uint32_t id = Load32(base, Load32(base, GM(ctx, base) + 0xC0) + (uint32_t(part) + 3571) * 4);
    CallPure(ctx, base, 0x82209E00, sub_82209E00, bgm, 0x82003400, id);  // "%07i"
    G(8217D410, Load32(base, kAudio), bgm);
  }
  G(821815B8);
}
void W_WorldMapStage_Load(std::vector<Range>& w, const PPCContext&, const u8* base) {
  w.push_back({Load32(base, kEvFiles) + 0x224, 8});
}

// NationWar_LoadRuinTextures (821332B8): (war, nation): the pictures of a nation's fall, each loaded
// once and put on its node: the ruler's portrait "%s%s%07d" (+50C, number (nation + 25001) * 100),
// the two damage pictures (+510, +514) and the name of the attacker, army [+94]+4 (+518).
void Native_NationWar_LoadRuinTextures(PPCContext& ctx, u8* base) {
  const uint32_t war = ctx.r3.u32, nation = ctx.r4.u32;
  Frame frame(ctx, base, 0x5B0);
  const uint32_t path = frame.At(0x50), binding = frame.At(0x150);
  G(821FDF08, binding);
  CallPure(ctx, base, 0x82209E00, sub_82209E00, path, 0x82004DB4, Load32(base, Load32(base, 0x825E2840) + 0x40),
           0x8200196C, (nation + 0x61A9) * 100);
  const auto load = [&](uint32_t handle_at, uint32_t node_at, uint32_t name) {
    const uint32_t handle = uint32_t(CallVirtual(ctx, base, Load32(base, kResources), 0x40, name, 0));
    Store32(base, war + handle_at, handle);
    if (handle == 0) return;
    G(821FDE20, binding, handle);
    G(821FE270, Load32(base, war + node_at), binding);
  };
  if (Load32(base, war + 0x50C) == 0) load(0x50C, 0x4FC, path);
  if (Load32(base, war + 0x510) == 0) load(0x510, 0x500, 0x82004DA0);  // "ICON\WORD\damp01"
  if (Load32(base, war + 0x514) == 0) load(0x514, 0x504, 0x82004D8C);  // "ICON\WORD\damp02"
  if (Load32(base, war + 0x518) == 0) {
    CallPure(ctx, base, 0x82209E00, sub_82209E00, path, 0x82004D74, 0x82004D7C, Load32(base, Load32(base, war + 0x94) + 4));
    load(0x518, 0x508, path);  // "ICON\CNAME\name%02d"
  }
  G(821FDB18, binding);
}
void W_NationWar_LoadRuinTextures(std::vector<Range>& w, const PPCContext& c, const u8*) {
  w.push_back({c.r3.u32 + 0x50C, 0x10});
}
