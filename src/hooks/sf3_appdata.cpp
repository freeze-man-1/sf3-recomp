// sf3 - the game's application, resource, sound call, save and settings code, native (retail
// build). See src/sites/retail/appdata_sites.h for the list.
//
// These follow the originals exactly, including what they do with odd input. Float arithmetic is
// done as the recompiled code does it: single precision results are rounded to float after each
// operation, fmadds is one fused multiply-add on doubles rounded to float.
//
// SF3_NATIVE_APPDATA=off runs the recompiled originals. =check runs, for every call the game makes
// to a Compare function, the native version and then the original on the same memory (the native
// run's writes are undone first) and compares r3 or f1, r1 and the memory each function may write.
// A Journal function has effects that must not happen twice (it allocates, draws, plays sounds,
// reads files): its original runs once with every call it makes recorded, then the native version
// runs with those calls compared and answered from the record (sf3_journal.h).

#ifdef SF3_RETAIL

#include <algorithm>
#include <atomic>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <format>
#include <map>
#include <mutex>
#include <string>
#include <string_view>
#include <vector>

#include <rex/logging/log_category.h>
#include <rex/ppc/hook.h>

#include "sf3_guest.h"
#include "sf3_journal.h"

#define SF3_APPDATA(name, symbol, result, check)                \
  extern "C" void __imp__##symbol(PPCContext& __restrict, u8*); \
  extern "C" void symbol(PPCContext& __restrict, u8*);
#include "sites/retail/appdata_sites.h"
#undef SF3_APPDATA

// Guest functions the native code calls, declared from their bare addresses (tools/leafgen takes a
// function written "sub_" plus its address in src/ as written by hand and would leave it out).
#define SF3_GUEST(address) extern "C" void sub_##address(PPCContext& __restrict, u8*);
#define G(address) GuestRef{0x##address, sub_##address}
struct GuestRef {
  uint32_t address;
  sf3::GuestFn fn;
};
SF3_GUEST(8220A650)  // rand
SF3_GUEST(8220BCD0)  // malloc
SF3_GUEST(8220BF38)  // free
SF3_GUEST(82209D60)  // memset
SF3_GUEST(8220A690)  // wcscmp
SF3_GUEST(82123970)  // SkillXml_Name(node): the element's name
SF3_GUEST(82123A40)  // SkillXml_ReadFloat(node, attribute, float*)
SF3_GUEST(82123A88)  // SkillXml_ReadInt(node, attribute, int*)
SF3_GUEST(82123AD0)  // (node, attribute, float[3]*)
SF3_GUEST(82123B50)  // (node, attribute, colour*)
SF3_GUEST(82174E70)  // (environment, on): fog on
SF3_GUEST(82174E78)  // (environment, b0, b1, b2, b3): fog colour
SF3_GUEST(82174E90)  // (environment, f1): fog distance
SF3_GUEST(82174D48)  // (environment, 0xAARRGGBB): the ambient light's colour, in floats
SF3_GUEST(8217ADF0)  // PostEffect_Get: the post process settings
SF3_GUEST(8217AE10)  // (post process, on, f1, f2): haze
SF3_GUEST(8217AE30)  // (post process, r, g, b, a): bloom
SF3_GUEST(8217AF30)  // (post process, r, g, b, a): saturation
SF3_GUEST(8220A910)  // memcpy
SF3_GUEST(8220CAD0)  // getptd: the C runtime's per-thread data (+14 the rand seed)
SF3_GUEST(82176170)  // Random_Below (native here)
SF3_GUEST(822004C0)  // List_Remove(list {head, tail}, node): unlinks the node if it is in the list
SF3_GUEST(82200538)  // List_InsertAfter(list {head, tail}, node, after): links node after `after`
SF3_GUEST(820D89C0)  // AGList_Reset(list): empties the used list and puts every pool node on the free list
SF3_GUEST(82175890)  // Widget_UpdatePosition(widget): recomputes +20 when dirty bit 1 is set; 1 if it moved
SF3_GUEST(82175928)  // Widget_UpdateColor(widget): recomputes +34 when dirty bit 2 is set; 1 if it changed
SF3_GUEST(82175E70)  // WidgetGroup_RemoveChild(group, child)
SF3_GUEST(82175B00)  // AGList_Erase (native here)
SF3_GUEST(8217C250)  // TileHighlight_Compact (native here)
SF3_GUEST(8220C460)  // strcspn
SF3_GUEST(8220BAA0)  // wcsncmp
SF3_GUEST(82181D28)  // XUserSetContext(user, context, value)
SF3_GUEST(821815C8)  // swprintf (varargs; a double goes in f1 and in r5 as its bits)
SF3_GUEST(8220A7E0)  // wcsncpy
SF3_GUEST(8220C820)  // i64tow_s(value, buffer, count, radix)
SF3_GUEST(8220C6A0)  // ultow_s(value, buffer, count, radix)

SF3_GUEST(82123978)  // SkillXml_FirstChild(children)
SF3_GUEST(82123980)  // SkillXml_NextChild(children)
SF3_GUEST(821239A0)  // SkillXml_Children(node)
SF3_GUEST(820C8758)  // swprintf (the game's own wrapper of vswprintf)
SF3_GUEST(8220A840)  // wcslen
SF3_GUEST(820C9550)  // Tables_SkillName(tables, id)
SF3_GUEST(820C9770)  // Tables_UiString(tables, id): a UISTRING.DSP text
SF3_GUEST(820C9A28)  // Tables_FindChar(tables, id)
SF3_GUEST(821149D8)  // (level): clamp((level - 1) / 8 + 2, 2, 8) * 100
SF3_GUEST(82114A10)  // (level): clamp((level - 10) / 10, 1, 5)
SF3_GUEST(820C9DD8)  // Params_ReadAudioVolumes (native here)
SF3_GUEST(820CAF80)  // Progress_MarkScaleCell(progress)
SF3_GUEST(820C9CB8)  // Tables_LegionAt(tables, index)
SF3_GUEST(820C9D90)  // Tables_DomainAt(tables, index)
SF3_GUEST(820C0038)  // GlobalManager_Get (not recorded: CallPure)
SF3_GUEST(82175498)  // App_Free (native here)
SF3_GUEST(820CA940)  // Progress_CopyFrom(saved, block): memcpy of 0x3798 bytes
SF3_GUEST(820CA738)  // Progress_ApplyLoaded()
SF3_GUEST(820DD580)  // UITransition_Start(manager [825E1FB8], kind)
SF3_GUEST(820E1778)  // BattleStage_Get(): makes the battle stage [825E1FC4] once
SF3_GUEST(82134A88)  // WorldMapStage_Get()
SF3_GUEST(821594B0)  // LogoStage_Get()
SF3_GUEST(82159D00)  // TitleStage_Get()
SF3_GUEST(8215B8E0)  // MarshalingStage_Get()
SF3_GUEST(82173268)  // GameClearStage_Get()
SF3_GUEST(8215FF90)  // stage 7's getter
SF3_GUEST(821DE270)  // (platform timer [[825E7EB8]+4]): restarts the frame timer
SF3_GUEST(82176160)  // Random_Seed(seed)
SF3_GUEST(820C75D0)  // Input update (input [GlobalManager+0], f1 dt)
SF3_GUEST(821740E8)  // AppFlowBase_UpdateStage(flow)
SF3_GUEST(822078F0)  // ReturnZero (the retail build's stubbed font loader)
SF3_GUEST(82174280)  // AppFlow_Constructor(memory)
SF3_GUEST(821E0B70)  // makes the scene light (0)
SF3_GUEST(820DF280)  // frees an array object's storage
SF3_GUEST(82175188)  // State_Destructor(state)
SF3_GUEST(82173FB0)  // Task_UpdateIfActive(task, f1 dt)
SF3_GUEST(82173FD0)  // Task_DrawIfVisible(task)
SF3_GUEST(82144310)  // Sf3_ReleaseAndFree(object)
SF3_GUEST(82178860)  // AGList_FreeStorage(list)
SF3_GUEST(82173FA0)  // Task_Destructor(task)
SF3_GUEST(821815B8)  // the millisecond clock (labelled GetProcessHeap)
SF3_GUEST(821E3018)  // the pads' states (0x60 bytes each)
SF3_GUEST(8217E160)  // the profile/user manager [825E2838] (labelled Sf3Audio_GetManager)
SF3_GUEST(820DD938)  // UITransition_Update(manager)
SF3_GUEST(8217D6B8)  // sound manager update (manager, f1 dt)
SF3_GUEST(8217CB60)  // Sf3MoviePtr_CloseIfFinished(movie)
SF3_GUEST(8217CB28)  // Sf3MoviePtr_IsOpen(movie)
SF3_GUEST(8217CAF8)  // Sf3MoviePtr_Close(movie)
SF3_GUEST(82180CD0)  // profile manager update(manager): flags (1 users changed, 0x80 ...)
SF3_GUEST(8217F808)  // (manager, user): the user's gamer name
SF3_GUEST(82174418)  // AppFlow_SetNextStage(flow, n)
SF3_GUEST(8217DBE0)  // (sound manager)
SF3_GUEST(82176B40)  // AGApp_ReadPad (native here)
SF3_GUEST(82174FB0)  // MainScene_CopyCameraVectors (native here)
SF3_GUEST(8217B5E0)  // post process update (object, f1 dt)
SF3_GUEST(82174A98)  // MainScene_Update(scene, f1 dt)
SF3_GUEST(820CB220)  // TableRecords_At(records, index)
SF3_GUEST(8211F538)  // (unit record): a float the shadow test needs >= -1
SF3_GUEST(82177090)  // Model_DrawShadow(object)
SF3_GUEST(82120E90)  // Motion_FrameValue(motion)
SF3_GUEST(82174E98)  // MainScene_Release(scene)
SF3_GUEST(8217DC28)  // Sf3Audio_Destroy(manager)
SF3_GUEST(8217CBB8)  // Sf3Media_Destroy(movie)
SF3_GUEST(821E7E28)  // releases a shader
SF3_GUEST(8217B590)  // PostEffect_Release(object)
SF3_GUEST(820C1C60)  // PlainObject_Destroy(object)
SF3_GUEST(821E6948)  // destructor of the [825E2480] object
SF3_GUEST(821E88B8)  // operator_delete
SF3_GUEST(820DDA80)  // UI transition shutdown
SF3_GUEST(821E0CB0)  // releases the camera / light
SF3_GUEST(8254EDA8)  // releases a font
SF3_GUEST(82180888)  // Platform_Shutdown(profile manager)
SF3_GUEST(82177EE8)  // GridMesh_BuildCells (native here)
SF3_GUEST(821DD698)  // operator_new
SF3_GUEST(821786E0)  // GridMesh_InitTransform (native here)
SF3_GUEST(82209E00)  // sprintf
SF3_GUEST(8217F268)  // Storage_EnumerateDlc(manager, pad, 8, 1)
SF3_GUEST(8217F3D0)  // Storage_FindDlc(manager, id): its index or -1
SF3_GUEST(821E0AE0)  // camera constructor (width, height, 1)
SF3_GUEST(823A73A8)  // EmptyFunction
SF3_GUEST(821814B0)  // Sf3VideoSettings_Init
SF3_GUEST(82181530)  // Sf3VideoSettings_Update(settings)
SF3_GUEST(820C6950)  // AppResMgr_Constructor(memory)
SF3_GUEST(820C6368)  // AppResMgr_AllocReadBuffer(manager, size)
SF3_GUEST(821E0A40)  // font constructor (ttf path, size)
SF3_GUEST(82175448)  // App_Malloc (native here)
SF3_GUEST(82174928)  // MainScene_Construct(memory)
SF3_GUEST(82174C10)  // Object_SetName(object, name)
SF3_GUEST(82174988)  // MainScene_Init (native here)
SF3_GUEST(8217CDD8)  // Sf3Audio_LoadVoiceBank(manager, bank)
SF3_GUEST(823E3C60)  // ReturnOne
SF3_GUEST(8217C8D0)  // Sf3Media_Create(memory)
SF3_GUEST(821E2F28)  // the pads' set-up (0, 0, 0)
SF3_GUEST(82180688)  // Platform_Init(manager)
SF3_GUEST(8217E2A0)  // Storage_SetMaxSaveCount(manager, n)
SF3_GUEST(8217FC58)  // Platform_SetAchievementQueueSize(manager, n)
SF3_GUEST(82181128)  // Sf3_LoadTileTexture(manager, 0, path)
SF3_GUEST(82177158)  // AsyncWorker_CreateInstance
SF3_GUEST(820DD618)  // UI transition manager set-up
SF3_GUEST(821E7E70)  // shader load (path, 0)
SF3_GUEST(8217B3D8)  // PostEffect_Init(memory)
SF3_GUEST(8217B448)  // PostEffect_Create(object)
SF3_GUEST(821E6918)  // constructor of the [825E2480] object
SF3_GUEST(82186E60)  // D3DDevice_Set2948Bits0to2(device, 0)
SF3_GUEST(821E0C48)  // (0)
SF3_GUEST(820C76D0)  // Vec3_Normalize(out, in)
SF3_GUEST(8220BA98)  // acos (not recorded: CallPure)
SF3_GUEST(821764A0)  // Actor_RotateAboutSelf(actor, axis, f1 degrees)
SF3_GUEST(821765B0)  // Matrix_OrientTowards(matrix, point)
SF3_GUEST(82176368)  // Model_GetPosition(out, model)
SF3_GUEST(82181708)  // CloseHandle(handle)
SF3_GUEST(82181760)  // CreateEventA(attributes, manual reset, initial state, name)
SF3_GUEST(82181800)  // GetLastError
SF3_GUEST(82181BA0)  // XContentClose(root, overlapped)
SF3_GUEST(82181BA8)  // XContentSetThumbnail(user, content data, image, size, overlapped)
SF3_GUEST(82181BB0)  // XContentGetCreator(user, content data, is creator*, xuid*, overlapped)
SF3_GUEST(82181BB8)  // XContentCreateEnumerator(user, device, type, flags, count, size*, handle*)
SF3_GUEST(82181BD0)  // XContentCreate(user, root, content data, flags, disposition*, license*, overlapped)
SF3_GUEST(82181C10)  // XEnumerate(handle, buffer, size, count*, overlapped)
SF3_GUEST(82181C28)  // XUserWriteAchievements(count, achievements, overlapped)
SF3_GUEST(82181D30)  // XUserGetName(user, buffer, size)
SF3_GUEST(82181D38)  // XUserGetSigninState(user)
SF3_GUEST(82181D40)  // XGetOverlappedResult(overlapped, result*, wait)
SF3_GUEST(82181DD8)  // ReadFile(handle, buffer, size, read*, overlapped)
SF3_GUEST(82181F60)  // CreateFileA(name, access, share, security, disposition, flags, template)
SF3_GUEST(82182200)  // WriteFile(handle, buffer, size, written*, overlapped)
SF3_GUEST(82182328)  // GetFileSize(handle, high*)
SF3_GUEST(8217E4F0)  // Storage_EnumerateSaves(platform, user, wait)
SF3_GUEST(8217F1E8)  // Storage_SetMaxDlcCount(platform, count)
SF3_GUEST(8217F828)  // Platform_IsAchievementNew (native here)
SF3_GUEST(82182390)  // XGetOverlappedExtendedError(overlapped)
SF3_GUEST(821DD760)  // XUserReadProfileSettings(title, user, count, ids, size*, results, overlapped)
SF3_GUEST(8217F878)  // Platform_AwardAchievement (native here)
SF3_GUEST(821DD7C8)  // XUserWriteProfileSettings(user, count, settings, overlapped)
SF3_GUEST(821DD898)  // (): the XUI canvas registration, its HRESULT
SF3_GUEST(821823B8)  // XNotifyCreateListener(areas)
SF3_GUEST(8217E170)  // Platform_UpdatePads(platform)
SF3_GUEST(8217F700)  // Platform_UpdateSignin (native here)
SF3_GUEST(82194B68)  // D3DResource_Release(resource)
SF3_GUEST(821823C0)  // lstrcpyW(to, from)
SF3_GUEST(82181B98)  // XContentDelete(user, content data, overlapped)
SF3_GUEST(8217EE08)  // Storage_SetThumbnail (native here)
SF3_GUEST(822082F8)  // Sf3Movie_OpenFile(player, path): an HRESULT
SF3_GUEST(8217C9D0)  // Sf3Media_LoadSubtitle(media, name)
SF3_GUEST(82206C88)  // Sf3Movie_StopPlayer(player, rectangle)
SF3_GUEST(82206DE0)  // Sf3Audio_Initialize: an HRESULT
SF3_GUEST(82206E60)  // Sf3Bgm_Constructor(memory)
SF3_GUEST(822074C0)  // Sf3Voice_Constructor(memory)
SF3_GUEST(82207FF8)  // Sf3Wave_Constructor(memory)
SF3_GUEST(821818C0)  // XPhysicalAlloc(size, highest address, alignment, protection)
SF3_GUEST(82208F78)  // Sf3WaveBank_Constructor(memory)
SF3_GUEST(822096B8)  // Sf3WaveBank_Open(bank, path): an HRESULT
SF3_GUEST(822089D8)  // Sf3WaveBank_Play(bank, cue, voice*)
SF3_GUEST(822074E0)  // Sf3Voice_SetName(voice, name, source voice)
SF3_GUEST(82207580)  // Sf3Voice_SetVolume(voice, f1)
SF3_GUEST(822075C8)  // Sf3Voice_Play(voice)
SF3_GUEST(82207638)  // Sf3Voice_Stop(voice)
SF3_GUEST(822076A8)  // Sf3Voice_Update(voice)
SF3_GUEST(82208228)  // Sf3Voice_Destroy(voice)
SF3_GUEST(82207A40)  // Sf3WaveBank_GetEntryCount(bank)
SF3_GUEST(82207BA0)  // Sf3WaveBank_GetEntryName(bank, index, name*)
SF3_GUEST(82208AA8)  // Sf3WaveBank_Restart(bank, voice, entry): an HRESULT
SF3_GUEST(82208418)  // Sf3WaveBank_Destructor(bank)
SF3_GUEST(82207758)  // Sf3SourceVoice_SetVolume(voice, f1)
SF3_GUEST(82207718)  // Sf3SourceVoice_Release(voice)
SF3_GUEST(822095C8)  // Sf3WaveBankVoice_Start(voice)
SF3_GUEST(82208938)  // Sf3WaveBankVoice_Finish(voice)
SF3_GUEST(8220B288)  // wcscpy
SF3_GUEST(82206E70)  // Sf3Bgm_CreatePlaylist(bgm, name, songs, count)
SF3_GUEST(82206FA0)  // Sf3Bgm_SetPlaybackBehavior(bgm, mode, repeat)
SF3_GUEST(82207020)  // Sf3Bgm_SetVolume(bgm, f1)
SF3_GUEST(82207E50)  // Sf3Bgm_Play(bgm)
SF3_GUEST(82207EC0)  // Sf3Bgm_Pause(bgm)
SF3_GUEST(8217D5D8)  // (manager): the BGM fade's end
SF3_GUEST(8217D410)  // Sf3Audio_PlayBgmWma (native here)
SF3_GUEST(821819C0)  // XPhysicalFree(memory)
SF3_GUEST(82181618)  // XInputGetState(pad, state*)
SF3_GUEST(820C2778)  // DirectTable_Destructor(table)
SF3_GUEST(820CB6A0)  // TableRecords_Free(records)
SF3_GUEST(8217A7B8)  // XafManager_GetPack(packs, index)
SF3_GUEST(820C6300)  // AppResMgr_UseArchive(resmgr, pack)
SF3_GUEST(820CB750)  // TableRecords_ResetIdRange(records)
SF3_GUEST(820C7018)  // Input_Reset(input)
SF3_GUEST(820C7428)  // Input_Update(input, pad state r5, dt f1)
SF3_GUEST(820C6178)  // AppResMgr_TextureDirOf(resmgr, out, model path)
SF3_GUEST(820C60D0)  // AppResMgr_MakePath(resmgr, name): resmgr+104
SF3_GUEST(820C6128)  // AppResMgr_OpenFile(resmgr, name): the file object or 0
SF3_GUEST(820C6000)  // AppResMgr_AddDefaultExtension(resmgr, name)
SF3_GUEST(821E0028)  // the engine's SetRootDirectory(path)
SF3_GUEST(821E0748)  // the engine's SetRootDirectory(path) (the target of 821E0028)
SF3_GUEST(821E0778)  // the engine's LoadTexture(name, texture*)
SF3_GUEST(821E1688)  // XafPack_Find(pack, name): the entry's size, 0 if not in the pack
SF3_GUEST(821E0CD0)  // the engine's LoadModelNode(source): a new 0x38-byte node (821F06E8)
SF3_GUEST(821E0C00)  // the engine's LoadModel(source): a new model (821EDDF8)
SF3_GUEST(821E18C0)  // File_Open(path, 1, handle*, 0, 0): 0 on success
SF3_GUEST(821E1BF0)  // File_Size(handle)
SF3_GUEST(821E1AE0)  // File_Read(handle, buffer, size): 0 on success
SF3_GUEST(821E19D0)  // File_Close(handle)
SF3_GUEST(821DA9D8)  // the UTF-16 byte swap (buffer, buffer, 0x20001, 2, characters)
SF3_GUEST(820C9EF0)  // Params_ReadGameSettings(params+37AC, xml)
SF3_GUEST(8212CC90)  // BattleDialogueTable_Load(table, path)
SF3_GUEST(820D99C8)  // LevelUpTableSet_Add(set, path, id)
SF3_GUEST(820CE488)  // CharTable_LoadCP1(table, path)
SF3_GUEST(820CE710)  // CharTable_LoadCP2(table, path)
SF3_GUEST(820CEB00)  // CharTable_LoadCP3(table, path)
SF3_GUEST(820CECC8)  // CharTable_LoadCP4(table, path)
SF3_GUEST(820CED30)  // CharTable_LoadCP5(table, path)
SF3_GUEST(820CEDD8)  // CharTable_LoadCP6(table, path)
SF3_GUEST(820CF008)  // CharTable_LoadCP7(table, path)
SF3_GUEST(820CDFF0)  // AbilityTable_Load(table, path)
SF3_GUEST(820CFBF8)  // SkillTable_Load(table, path)
SF3_GUEST(820CFCE0)  // ThingTable_Load(table, path)
SF3_GUEST(820CF4A8)  // ItemTable_Load(table, path)
SF3_GUEST(820CF328)  // ItemTable_LoadEquip1(table, path)
SF3_GUEST(820CF3A8)  // ItemTable_LoadEquip2(table, path)
SF3_GUEST(820CF5B8)  // LegionTable_Load(table, path)
SF3_GUEST(820CF090)  // DomainTable_Load(table, path)
SF3_GUEST(82130C80)  // GlobalManager+B8 load (object)
SF3_GUEST(820D9FD0)  // MissionTextTable_Load(table, path)
SF3_GUEST(82131F40)  // GlobalManager+BC load (object)
SF3_GUEST(820D9380)  // GlobalManager+F4 load (object)
SF3_GUEST(820DE038)  // GlobalManager+E4 load (object)
SF3_GUEST(820D3030)  // Roster_Load(roster)
SF3_GUEST(820C99A8)  // Params_ActorRecords(params): the first 0x118-byte actor record
SF3_GUEST(820C97D8)  // Params_ActorCount(params)
SF3_GUEST(82174870)  // Array_AddUnique(value, capacity, count*, size, array)
SF3_GUEST(82174908)  // Array_SortInt32(count, size, array)
SF3_GUEST(820D4820)  // MotionTableSet_Add(set, path, id)
SF3_GUEST(82122A58)  // StateTableSet_Add(set, path, id)
SF3_GUEST(8212E8E0)  // StateTraitTableSet_Add(set, path, id)
SF3_GUEST(820C6D58)  // ResourceCache_Reserve(cache, count)
SF3_GUEST(820C6E70)  // ResourceCache_Acquire(cache, id)
SF3_GUEST(820C0ED0)  // GlobalManager_InitUi()
SF3_GUEST(8217AC00)  // XafManager_OpenExtraPack(packs, name)
SF3_GUEST(8217A6B0)  // XafManager_CloseExtraPack(packs, pack)
SF3_GUEST(820C0358)  // GlobalManager_LoadParams()
SF3_GUEST(820C03D8)  // GlobalManager_LoadTables()
SF3_GUEST(820C1020)  // GlobalManager_LoadMissionData()
SF3_GUEST(820C10C0)  // GlobalManager_LoadActorFiles()
SF3_GUEST(8212D0B8)  // Fade_Stop(fade)
SF3_GUEST(820DCE10)  // GlobalManager+114 reset (object)
SF3_GUEST(820D8E58)  // GlobalManager+F8 reset (object, 1)
SF3_GUEST(821290D8)  // GlobalManager+B4 reset (object)
SF3_GUEST(820CCF28)  // FxManager_Clear(fx)
SF3_GUEST(820C7C50)  // SkyBox_Free(sky)
SF3_GUEST(820C8450)  // LensFlare_Free(flare)
SF3_GUEST(8212E628)  // GlobalManager+20 reset (object)
SF3_GUEST(82123498)  // Memset1400(object)
SF3_GUEST(820D7410)  // MemsetA00(object)
SF3_GUEST(820CB710)  // IdIndex_Release(records)
SF3_GUEST(8217D650)  // Sf3Audio_StopAllSounds(audio)
SF3_GUEST(8217D7C8)  // Sf3Audio_UnloadAllSfx(audio)
SF3_GUEST(8217AE00)  // PostEffect_Clear(post)
SF3_GUEST(820DDF88)  // GlobalManager+E4 reset (object)
SF3_GUEST(820D5358)  // GlobalManager+F0 reset (object)
SF3_GUEST(821F5BC0)  // GlobalManager+E8 reset (object)
SF3_GUEST(821F49B0)  // engine reset ([825E89E4])
SF3_GUEST(820C5DC0)  // CameraView_Apply(view, eye, target)
SF3_GUEST(8220A460)  // sin (f1)
SF3_GUEST(820C8AC0)  // Params_ShakeEnded(params)
SF3_GUEST(820C70A0)  // Input_Init(p)
SF3_GUEST(820C0A18)  // GlobalManager_CreateSingleton17FC()
SF3_GUEST(820C3020)  // CDescriptionManager_ConstructSorted(p, 1)
SF3_GUEST(820C3110)  // CDescriptionManager_ConstructDense(p, 1)
SF3_GUEST(820C4628)  // CharTable_Constructor(p, 1)
SF3_GUEST(820C4088)  // AbilityTable_Constructor(p, 1)
SF3_GUEST(820C4128)  // SkillTable_Constructor(p, 1)
SF3_GUEST(820C41B0)  // ThingTable_Constructor(p, 1)
SF3_GUEST(820C4248)  // ItemTable_Constructor(p, 1)
SF3_GUEST(820C42E0)  // EquipTable_Constructor(p, 1)
SF3_GUEST(820C4378)  // LegionTable_Constructor(p, 1)
SF3_GUEST(820C4408)  // DomainTable_Constructor(p, 1)
SF3_GUEST(820C3800)  // MissionTextTable_Constructor(p, 1)
SF3_GUEST(820C1F98)  // Roster_Constructor(p, 1)
SF3_GUEST(821F4B50)  // the engine's set-up ()
SF3_GUEST(821F5B98)  // UiModule_Constructor(p)
SF3_GUEST(820C7A08)  // EaseCurveSet_Constructor(p)
SF3_GUEST(820CA848)  // Progress_Ctor(p)
SF3_GUEST(820C2808)  // ModelCache_Constructor(p, 1)
SF3_GUEST(820C28B0)  // AnimCache_Constructor(p, 1)
SF3_GUEST(820C2958)  // WeaponCurveCache_Constructor(p, 1)
SF3_GUEST(820D4B28)  // MotionTableSet_Constructor(p, 1)
SF3_GUEST(82122E80)  // StateTableSet_Constructor(p, 1)
SF3_GUEST(8212ECC8)  // StateTraitTableSet_Constructor(p, 1)
SF3_GUEST(820D9D48)  // LevelUpTableSet_Constructor(p, 1)
SF3_GUEST(820C31E8)  // BattleDialogueTable_Constructor(p, 1)
SF3_GUEST(820C8098)  // LensFlare_Init(p + 10)
SF3_GUEST(8212D368)  // Fade_Init(p)
SF3_GUEST(82130688)  // the 825E211C singleton's create ()
SF3_GUEST(82131750)  // the 825E2120 singleton's create ()
SF3_GUEST(820CD738)  // FxManager_Create() (825E1804)
SF3_GUEST(820D3F40)  // StageObjects_Construct(p)
SF3_GUEST(820DDFE0)  // SceneLights_Constructor(p)
SF3_GUEST(820D58C8)  // DialogManager_Constructor(p)
SF3_GUEST(820D92D8)  // DialogGlobalTable_Constructor(p)
SF3_GUEST(820D8CA8)  // MessageBoxManager_Constructor(p)
SF3_GUEST(820C0A88)  // GlobalManager_CreateLoaderThread()
SF3_GUEST(820DA0A0)  // GlobalManager+104 constructor (p)
SF3_GUEST(820DCAD8)  // IconManager_Constructor(p)
SF3_GUEST(82160308)  // the 825E21FC singleton's create ()
SF3_GUEST(82181450)  // RichPresenceManager_Create()
SF3_GUEST(8212FAF8)  // CreateAll's late set-up ()
SF3_GUEST(820C5BE8)  // CameraView_Init(view)
SF3_GUEST(8212E5E0)  // GlobalManager+20 init (p)
SF3_GUEST(820DEF68)  // the 825E1FC0 singleton's create ()
SF3_GUEST(82174808)  // Weights_Normalize(count, weights)
SF3_GUEST(8212FE48)  // DestroyAll's first teardown ()
SF3_GUEST(820DE3E8)  // DestroyAll's second teardown ()
SF3_GUEST(820DEFD8)  // DestroyAll's third teardown ()
SF3_GUEST(820C18F8)  // IconManager_Destroy(p)
SF3_GUEST(82160458)  // GlobalManager+10C destroy (p)
SF3_GUEST(821812F8)  // RichPresenceManager_Destroy(p)
SF3_GUEST(820C2610)  // GlobalBlock100_Destroy(p)
SF3_GUEST(820C1940)  // MessageBoxManager_Destroy(p)
SF3_GUEST(820C1988)  // DialogGlobalTable_Destroy(p)
SF3_GUEST(820C19D0)  // DialogManager_Destroy(p)
SF3_GUEST(820C1A18)  // StageObjects_Destroy(p)
SF3_GUEST(820CD800)  // FxManager_Destroy() (825E1804)
SF3_GUEST(820C1A60)  // SceneLights_Destroy(p)
SF3_GUEST(820C1AA8)  // SkyBox_Destroy(p)
SF3_GUEST(820C1AF0)  // LensFlare_Destroy(p)
SF3_GUEST(820C1B40)  // OverlayPair_Destroy(p)
SF3_GUEST(820C4580)  // Table_Destroy(p)
SF3_GUEST(820C3FD0)  // StateTableSet_Destroy(p)
SF3_GUEST(820C5530)  // StateTraitTableSet_Destroy(p)
SF3_GUEST(820C4700)  // LevelUpTableSet_Destroy(p)
SF3_GUEST(820C4538)  // MotionTableSet_Destroy(p)
SF3_GUEST(820C1B88)  // UiModule_Destroy(p)
SF3_GUEST(821F5858)  // the engine's teardown ()
SF3_GUEST(820C2658)  // CDescriptionManager_Destroy(p)
SF3_GUEST(820C1BD0)  // MissionTextTable_Destroy(p)
SF3_GUEST(820C4748)  // CharTable_Destroy(p)
SF3_GUEST(820C1C18)  // BattleMapData_Destroy(p)
SF3_GUEST(820C26A0)  // Roster_Destroy(p)
SF3_GUEST(820C2EF0)  // ModelCache_Destroy(p)
SF3_GUEST(820C26E8)  // AnimCache_Destroy(p)
SF3_GUEST(820C2730)  // WeaponCurveCache_Destroy(p)
SF3_GUEST(821788B8)  // Text_Draw (native here)
SF3_GUEST(821E08F8)  // (texture): releases a texture
SF3_GUEST(821DFFE8)  // (texture, stage): sets the 2D texture
SF3_GUEST(821E0128)  // UIRenderer_DrawIndexedUP(primitive, count, vertices, vertex count, indices, index count)
SF3_GUEST(82178D18)  // Draw2D_SetTexture (native here)
SF3_GUEST(82178E08)  // Draw2D_DrawSprite (native here)
SF3_GUEST(82178F28)  // Draw2D_DrawSpriteTinted (native here)
SF3_GUEST(820CD020)  // (state, value*): reads a render state
SF3_GUEST(82187588)  // D3DDevice_SetRenderState_ZEnable(device, value)
SF3_GUEST(821875C8)  // D3DDevice_SetRenderState_ZWriteEnable(device, value)
SF3_GUEST(82187018)  // D3DDevice_SetRenderState_SrcBlend(device, value)
SF3_GUEST(821870A8)  // D3DDevice_SetRenderState_DestBlend(device, value)
SF3_GUEST(82186EF8)  // D3DDevice_Set2E4CBit31(device, value)
SF3_GUEST(821E0300)  // (a, b): the 2D renderer's vertex shader / declaration
SF3_GUEST(82188910)  // D3DDevice_SetSamplerFilterB(device, sampler, filter)
SF3_GUEST(82188768)  // D3DDevice_SetSamplerFilterA(device, sampler, filter)
SF3_GUEST(821E0030)  // (primitive, count, vertices, stride): draws user-pointer primitives
SF3_GUEST(821DE438)  // (timer): advances it
SF3_GUEST(821F5B20)  // (scene, name): a UI scene by name
SF3_GUEST(821F64F0)  // (scene, name): a node of it by name
SF3_GUEST(82179C40)  // LoadingScreen_AnimateIcon(screen, f1 seconds)
SF3_GUEST(821FE0D8)  // UINode_GetRootAndDispatch(node)
SF3_GUEST(821E3600)  // (): the game's render target
SF3_GUEST(821E39E8)  // GameRenderTarget_BeginFrame(target)
SF3_GUEST(821E3A60)  // (target): ends the frame's drawing
SF3_GUEST(821E3B60)  // (target): presents it
SF3_GUEST(82179E20)  // LoadingScreen_DrawGlobalLayer (native here)
SF3_GUEST(821DE2D8)  // (timer): constructor
SF3_GUEST(821DE2F8)  // (timer): starts it
SF3_GUEST(821FE3F8)  // (node): a UI image node's constructor
SF3_GUEST(820DF230)  // (node): a UI group node's constructor
SF3_GUEST(82181750)  // CreateThread(attributes, stack, start, parameter, flags, id*)
SF3_GUEST(821FDF08)  // (image description): constructor
SF3_GUEST(821FDE20)  // (image description, texture): sets its texture
SF3_GUEST(821FE270)  // (node, image description): sets the node's image
SF3_GUEST(821FE138)  // UINode_LinkParentChild(parent, child)
SF3_GUEST(821FDB18)  // (image description): destructor
SF3_GUEST(82181700)  // WaitForSingleObject(handle, milliseconds)
SF3_GUEST(82181678)  // GetCurrentThreadId
SF3_GUEST(821E10E8)  // (stream, owned, data, size): sets an XafStream's memory
SF3_GUEST(821E17D8)  // (memory): an XAF archive's constructor
SF3_GUEST(821E13C8)  // (archive, stream): opens the archive; 0 on failure
SF3_GUEST(821E5750)  // (post effect, model, height, width): its constructor
SF3_GUEST(82187B20)  // D3DDevice_SetRenderState_ColorWriteEnable(device, mask)
SF3_GUEST(821F66C8)  // (shader table, index): a shader
SF3_GUEST(821FF238)  // (shader, f1 value): sets its fade
SF3_GUEST(821E0528)  // (primitive, count, vertices, indices count, indices, -): draws indexed UP
SF3_GUEST(82181688)  // SetEvent(handle)
SF3_GUEST(82208360)  // Sf3Movie_OpenMemory(player)
SF3_GUEST(8217B0D8)  // PostEffect_DrawFogLightDebug (native here)
SF3_GUEST(820C7DF8)  // SkyBox_Update
SF3_GUEST(82174DE0)  // Color_ToArgb
SF3_GUEST(8217DE40)  // Camera_WorldToScreen
SF3_GUEST(821795C0)  // LensFlare_Draw
SF3_GUEST(820C80D0)  // LensFlareSpots_Free
SF3_GUEST(82175438)  // AppPlatform_Get
SF3_GUEST(820C81F0)  // LensFlareSpots_Draw
SF3_GUEST(82123BA8)  // SkillXml_CountChildren
SF3_GUEST(82175450)  // App_AllocZeroed
SF3_GUEST(82123C10)  // SkillXml_CountDescendants
SF3_GUEST(820C8120)  // LensFlareSpots_Alloc
SF3_GUEST(821239F0)  // engine function
SF3_GUEST(82173D50)  // Float_ClampUnit
SF3_GUEST(820CABB0)  // Progress_UpdateRecords
SF3_GUEST(820CA888)  // Progress_ClearKeepRecords
SF3_GUEST(820CA8E0)  // Progress_ClearAll
SF3_GUEST(820CB090)  // Progress_InitArmies
SF3_GUEST(820D3168)  // Roster_ResetAll
SF3_GUEST(820D44F8)  // Roster_UpdateNations
SF3_GUEST(820D4538)  // Roster_ApplyLevelUpTable
SF3_GUEST(82131060)  // Missions_StoreToProgress
SF3_GUEST(8212FFF0)  // Events_StoreToProgress
SF3_GUEST(820CB250)  // SortedIdIndex_Free
SF3_GUEST(8220AE40)  // qsort
SF3_GUEST(821FAFE0)  // engine function
SF3_GUEST(820CCB30)  // FxSlot_Advance
SF3_GUEST(820CCBA8)  // FxSlot_CopyFrom
SF3_GUEST(821F87C0)  // engine function
SF3_GUEST(821FABB0)  // engine function
SF3_GUEST(820CCA80)  // FxSlot_SetActive
SF3_GUEST(821F7C40)  // engine function
SF3_GUEST(821F85C8)  // engine function
SF3_GUEST(821E06E0)  // engine function
SF3_GUEST(820CCCB0)  // FxManager_SortPending
SF3_GUEST(820CC9A8)  // FxSlot_Construct
SF3_GUEST(820C9108)  // Tables_GeneralCount
SF3_GUEST(820C99E0)  // Tables_CharAt
SF3_GUEST(820CA958)  // Progress_CharRecordAt
SF3_GUEST(820D1300)  // CharStatus_Attach
SF3_GUEST(820D1338)  // CharStatus_Reset
SF3_GUEST(820CB620)  // IdIndex_ComputeRange
SF3_GUEST(821FBF70)  // engine function
SF3_GUEST(821FB480)  // engine function
SF3_GUEST(821FC340)  // engine function
SF3_GUEST(821FCE10)  // engine function
SF3_GUEST(820CD3F0)  // FxManager_LoadTemporary
SF3_GUEST(821FB278)  // engine function
SF3_GUEST(821FC470)  // engine function
SF3_GUEST(821FB330)  // engine function
SF3_GUEST(821FC090)  // engine function
SF3_GUEST(821FC118)  // engine function
SF3_GUEST(820CCD40)  // FxManager_FreeTemporary
SF3_GUEST(820D3F88)  // StageObjects_Unload
SF3_GUEST(820D3B20)  // StageObjects_SetLoaders
SF3_GUEST(821FB1B0)  // engine function
SF3_GUEST(820D3BA0)  // StageObjects_LoadStep
SF3_GUEST(821FB3A8)  // engine function
SF3_GUEST(821FC018)  // engine function
SF3_GUEST(821FB3C0)  // engine function
SF3_GUEST(821FB3E8)  // engine function
SF3_GUEST(82179158)  // Draw2D_FillRectGradientV
SF3_GUEST(820CB9E8)  // TableDirect_BuildSlots
SF3_GUEST(820D4728)  // MotionSet_LoadXml
SF3_GUEST(820D4930)  // MotionSetList_InitBase
SF3_GUEST(820D4A20)  // MotionSet_Construct
#undef SF3_GUEST

namespace {

using namespace sf3;

int32_t S32(uint64_t v) { return int32_t(uint32_t(v)); }
int32_t LoadS32(const u8* base, uint32_t a) { return int32_t(Load32(base, a)); }
void Ret(PPCContext& ctx, uint32_t v) { ctx.r3.u64 = v; }
void RetF(PPCContext& ctx, double v) { ctx.f1.f64 = v; }

// Calls to guest functions. In a journal check these compare the call with the recorded one: the
// integer arguments given here, and the float registers in `floats` (1 = f1, 2 = f2, 4 = f3 ...),
// which the caller sets in ctx first.
template <typename... A>
uint64_t CallF(GuestRef fn, PPCContext& ctx, u8* base, uint32_t floats, A... args) {
  const uint64_t v[] = {0, uint64_t(args)...};
  PPCRegister* regs[] = {&ctx.r3, &ctx.r4, &ctx.r5, &ctx.r6, &ctx.r7, &ctx.r8, &ctx.r9, &ctx.r10};
  for (size_t i = 0; i < sizeof...(A); ++i) regs[i]->u64 = v[i + 1];
  return GuestCall(fn.address, fn.fn, ctx, base, (1u << sizeof...(A)) - 1, floats);
}
template <typename... A>
uint64_t Call(GuestRef fn, PPCContext& ctx, u8* base, A... args) {
  return CallF(fn, ctx, base, 0, args...);
}
// A C runtime function without effects outside its arguments (sprintf, wcscmp, memcpy ...).
template <typename... A>
uint64_t CallPure(GuestRef fn, PPCContext& ctx, u8* base, A... args) {
  const uint64_t v[] = {0, uint64_t(args)...};
  PPCRegister* regs[] = {&ctx.r3, &ctx.r4, &ctx.r5, &ctx.r6, &ctx.r7, &ctx.r8, &ctx.r9, &ctx.r10};
  for (size_t i = 0; i < sizeof...(A); ++i) regs[i]->u64 = v[i + 1];
  return GuestCall(fn.address, fn.fn, ctx, base, (1u << sizeof...(A)) - 1, 0, true);
}
// A recorded call whose work the replay needs as well (qsort of a block the check compares).
template <typename... A>
void CallAgain(GuestRef fn, PPCContext& ctx, u8* base, A... args) {
  Call(fn, ctx, base, args...);
  if (!Replaying()) return;
  CallJournal* const journal = std::exchange(t_journal, nullptr);
  Call(fn, ctx, base, args...);
  t_journal = journal;
}
// Through a pointer, and through slot `offset` of an object's virtual table (object in r3).
template <typename... A>
uint64_t CallPtr(PPCContext& ctx, u8* base, uint32_t target, A... args) {
  ctx.ctr.u64 = target;
  return CallF({target, rex::ppc::ResolveFunction(target)}, ctx, base, 0, args...);
}
template <typename... A>
uint64_t CallVirtual(PPCContext& ctx, u8* base, uint32_t object, uint32_t offset, A... args) {
  return CallPtr(ctx, base, Load32(base, Load32(base, object) + offset), object, args...);
}
template <typename... A>
uint64_t CallVirtualF(PPCContext& ctx, u8* base, uint32_t object, uint32_t offset, uint32_t floats, A... args) {
  const uint32_t target = Load32(base, Load32(base, object) + offset);
  ctx.ctr.u64 = target;
  return CallF({target, rex::ppc::ResolveFunction(target)}, ctx, base, floats, object, args...);
}

// A float constant of the game's, as a double (lfs).
double K(const u8* base, uint32_t a) { return double(LoadF32(base, a)); }
double F32(double v) { return double(float(v)); }

// --- Application and main loop --------------------------------------------------------------------

constexpr uint32_t kRandom = 0x825E2360;  // 55 words, +DC and +E0 the two indexes

// (low f1, high f2): low + rand() * (1/32768) * (high - low), in floats.
void Native_Random_FloatBetween(PPCContext& ctx, u8* base) {
  const double low = ctx.f1.f64, high = ctx.f2.f64;
  Frame f(ctx, base, 0x70);
  const int32_t r = S32(Call(G(8220A650), ctx, base));
  const double span = F32(high - low);
  const double scaled = F32(F32(double(int64_t(r))) * K(base, 0x82006640));
  RetF(ctx, F32(std::fma(scaled, span, low)));
}

// The game's subtractive generator: both indexes step round 55 words, the first word becomes
// itself minus the second; the result is that word modulo n (0 for n = 0).
void Native_Random_Below(PPCContext& ctx, u8* base) {
  const uint32_t n = ctx.r3.u32;
  if (n == 0) return Ret(ctx, 0);
  const uint32_t i = (Load32(base, kRandom + 0xDC) + 1) % 55;
  const uint32_t j = (Load32(base, kRandom + 0xE0) + 1) % 55;
  Store32(base, kRandom + 0xDC, i);
  Store32(base, kRandom + 0xE0, j);
  const uint32_t v = Load32(base, kRandom + i * 4) - Load32(base, kRandom + j * 4);
  Store32(base, kRandom + i * 4, v);
  Ret(ctx, Load32(base, kRandom + Load32(base, kRandom + 0xDC) * 4) % n);
}

// (count, stride, weights): picks an index with chance in proportion to its weight (an int at the
// start of each entry; those <= 0 never); -1 if the weights add up to <= 0.
void Native_Weights_PickRandom(PPCContext& ctx, u8* base) {
  const int32_t count = S32(ctx.r3.u64);
  const uint32_t stride = ctx.r4.u32, weights = ctx.r5.u32;
  if (count == 0) return Ret(ctx, uint32_t(-1));
  uint32_t total = 0;
  uint32_t at = weights;
  for (uint32_t left = uint32_t(count); left != 0; --left, at += stride) total += Load32(base, at);
  if (int32_t(total) <= 0) return Ret(ctx, uint32_t(-1));
  Frame f(ctx, base, 0x70);
  uint32_t r = uint32_t(Call(G(82176170), ctx, base, total));
  at = weights;
  for (int32_t i = 0; i != count; ++i, at += stride) {
    const int32_t w = LoadS32(base, at);
    if (w <= 0) continue;
    r -= uint32_t(w);
    if (int32_t(r) < 0) return Ret(ctx, uint32_t(i));
  }
  Ret(ctx, uint32_t(-1));
}

// (f1): f1 if it is in [0, 1] (k1 at 82000CEC, k0 at 82000CDC), k1 above, k0 below or NaN.
void Native_Float_ClampUnit(PPCContext& ctx, u8* base) {
  const double v = ctx.f1.f64, high = K(base, 0x82000CEC);
  if (v > high) return RetF(ctx, high);
  RetF(ctx, v >= 0.0 ? v : K(base, 0x82000CDC));
}

// (x1, y1, x2, y2): (x2 - x1)^2 + (y2 - y1)^2 in floats.
void Native_Vec2_DistanceSquared(PPCContext& ctx, u8* base) {
  const double dx = F32(ctx.f3.f64 - ctx.f1.f64), dy = F32(ctx.f4.f64 - ctx.f2.f64);
  RetF(ctx, F32(std::fma(dy, dy, F32(dx * dx))));
}

// (count, floats): divides the positive ones by the sum of the positive ones (if that is > 0).
void Native_Weights_Normalize(PPCContext& ctx, u8* base) {
  const uint32_t count = ctx.r3.u32, values = ctx.r4.u32;
  const double zero = K(base, 0x82000CDC);
  if (count == 0) return;
  double sum = zero;
  for (uint32_t i = 0; i != count; ++i) {
    const double v = LoadF32(base, values + i * 4);
    if (v > zero) sum = F32(v + sum);
  }
  if (!(sum > zero)) return;
  for (uint32_t i = 0; i != count; ++i) {
    const double v = LoadF32(base, values + i * 4);
    if (v > zero) StoreF32(base, values + i * 4, float(v / sum));
  }
}

// (value, capacity, count*, stride, array): the index of value in the array, else appended (its
// index returned and the count raised); -1 if the array is full.
void Native_Array_AddUnique(PPCContext& ctx, u8* base) {
  const uint32_t value = ctx.r3.u32, count = ctx.r5.u32, stride = ctx.r6.u32, array = ctx.r7.u32;
  const int32_t n = LoadS32(base, count);
  if (!(n < S32(ctx.r4.u64))) return Ret(ctx, uint32_t(-1));
  if (n != 0) {
    uint32_t at = array;
    int32_t i = 0;
    do {
      if (Load32(base, at) == value) return Ret(ctx, uint32_t(i));
      ++i;
      at += stride;
    } while (i != LoadS32(base, count));
  }
  Store32(base, uint32_t(n) * stride + array, value);
  const uint32_t old = Load32(base, count);
  Store32(base, count, old + 1);
  Ret(ctx, old);
}

// (object, text): copies the text with its end into the object's name at +14.
void Native_Object_SetName(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32, text = ctx.r4.u32;
  uint32_t end = text;
  while (Load8(base, end++) != 0) {
  }
  ctx.r3.u64 = self + 0x14;
  ctx.r5.u64 = end - text;
  CallPure(G(8220A910), ctx, base, ctx.r3.u64, ctx.r4.u64, ctx.r5.u64);
}

// fctidz as the recompiled code does it: toward zero; NaN and below the range INT64_MIN, above
// INT64_MAX.
int64_t ToInt64TowardZero(double v) {
  if (std::isnan(v) || v < -0x1p63) return INT64_MIN;
  if (v >= 0x1p63) return INT64_MAX;
  return int64_t(v);
}
// (object): its colour (+8: red, green, blue, alpha floats at +20..+2C) as 0xAARRGGBB, each
// times 255 (82001998) and cut to a byte; 0 with no colour.
void Native_Color_ToArgb(PPCContext& ctx, u8* base) {
  const uint32_t c = Load32(base, ctx.r3.u32 + 8);
  if (c == 0) return Ret(ctx, 0);
  const double k = K(base, 0x82001998);
  auto byte = [&](uint32_t at) { return uint32_t(uint8_t(ToInt64TowardZero(F32(LoadF32(base, c + at) * k)))); };
  const uint32_t r = byte(0x20), g = byte(0x24), b = byte(0x28), a = byte(0x2C);
  Ret(ctx, (((a << 8 | r) << 8) | g) << 8 | b);
}

// (count, pairs, key): 1 if one of the count two-byte pairs equals the key's two bytes.
void Native_BytePairs_Contains(PPCContext& ctx, u8* base) {
  const uint32_t pairs = ctx.r4.u32, key = ctx.r5.u32;
  const uint32_t end = (ctx.r3.u32 << 1) + pairs;
  for (uint32_t at = pairs; at < end; at += 2)
    if (Load8(base, at) == Load8(base, key) && Load8(base, at + 1) == Load8(base, key + 1)) return Ret(ctx, 1);
  Ret(ctx, 0);
}
// (key, count, pairs): the same with the arguments in another order (a count <= 0 finds nothing).
void Native_BytePairs_Find(PPCContext& ctx, u8* base) {
  const uint32_t key = ctx.r3.u32, pairs = ctx.r5.u32;
  const int32_t count = S32(ctx.r4.u64);
  for (int32_t i = 0; i < count; ++i)
    if (Load8(base, pairs + uint32_t(i) * 2) == Load8(base, key) &&
        Load8(base, pairs + uint32_t(i) * 2 + 1) == Load8(base, key + 1))
      return Ret(ctx, 1);
  Ret(ctx, 0);
}

// (a f1, b f2, t f3): a + (b - a) * t with t held to [0, 1] (NaN counts as 0).
void Native_Float_LerpClamped(PPCContext& ctx, u8* base) {
  double t = ctx.f3.f64;
  const double zero = K(base, 0x82000CDC), one = K(base, 0x82000CEC);
  if (!(t > zero)) t = zero;
  if (!(t < one)) t = one;
  RetF(ctx, F32(std::fma(F32(ctx.f2.f64 - ctx.f1.f64), t, ctx.f1.f64)));
}

// --- Scene files: the SceneData, ScenePostProcess and World elements ------------------------------

constexpr uint32_t kSceneEnv = 0x825E2344;     // the scene's environment: +160 fog on, +164 fog colour,
                                               // +168 fog distance, +170 the world's ambient colour,
                                               // +8 the light whose colour is the ambient one
constexpr uint32_t kPostProcess = 0x825E27D8;  // the post process settings (8217ADF0 returns it)

uint32_t Wcscmp(PPCContext& ctx, u8* base, uint32_t a, uint32_t b) { return uint32_t(CallPure(G(8220A690), ctx, base, a, b)); }
// 0xAABBGGRR from the file as 0xAARRGGBB: red and blue swapped.
uint32_t SwapRedBlue(uint32_t c) { return ((c >> 16) & 0xFF) | ((c << 16) & 0xFF0000) | (c & 0xFF00FF00); }

// (node): one element of a scene file. Attributes missing from the file keep the defaults set
// here; the ScenePostProcess ones have none (the stack's old contents), as in the original.
void Native_SceneData_ReadElement(PPCContext& ctx, u8* base) {
  const uint32_t node = ctx.r3.u32;
  Frame f(ctx, base, 0xD0);
  const uint32_t name = uint32_t(Call(G(82123970), ctx, base, node));
  if (Wcscmp(ctx, base, name, 0x82001E58) == 0) {  // L"SceneData"
    Store32(base, f.At(0x50), 0);
    Call(G(82123A88), ctx, base, node, 0x820066B8, f.At(0x50));  // L"FogOn"
    Call(G(82174E70), ctx, base, Load32(base, kSceneEnv), Load32(base, f.At(0x50)));
    Store32(base, f.At(0x54), Load32(base, 0x82000CDC));
    Call(G(82123A40), ctx, base, node, 0x820066A8, f.At(0x54));  // L"FogDist"
    ctx.f1.f64 = LoadF32(base, f.At(0x54));
    CallF(G(82174E90), ctx, base, 1, Load32(base, kSceneEnv));
    Store32(base, f.At(0x58), ~0u);
    Call(G(82123B50), ctx, base, node, 0x82006694, f.At(0x58));  // L"FogColor"
    const uint32_t fog = Load32(base, f.At(0x58));
    Call(G(82174E78), ctx, base, Load32(base, kSceneEnv), fog & 0xFF, (fog >> 8) & 0xFF, (fog >> 16) & 0xFF, fog >> 24);
    Store32(base, f.At(0x5C), ~0u);
    Call(G(82123B50), ctx, base, node, 0x82001E6C, f.At(0x5C));  // L"Ambient"
    Call(G(82174D48), ctx, base, Load32(base, kSceneEnv), SwapRedBlue(Load32(base, f.At(0x5C))));
  } else if (Wcscmp(ctx, base, name, 0x82006670) == 0) {  // L"ScenePostProcess"
    Call(G(82123B50), ctx, base, node, 0x82003FD8, f.At(0x5C));  // L"Bloom"
    Call(G(82123B50), ctx, base, node, 0x8200665C, f.At(0x58));  // L"Saturate"
    const uint32_t bloom = Load32(base, f.At(0x5C)), saturate = Load32(base, f.At(0x58));
    Call(G(82123AD0), ctx, base, node, 0x82006650, f.At(0x60));  // L"Haze": on, then two values
    auto post = [&] { return uint32_t(Call(G(8217ADF0), ctx, base)); };
    if (LoadF32(base, f.At(0x60)) == LoadF32(base, 0x82000CEC)) {
      const double x = LoadF32(base, f.At(0x64)), y = LoadF32(base, f.At(0x68));
      const uint32_t pp = post();
      ctx.f1.f64 = x;
      ctx.f2.f64 = y;
      CallF(G(8217AE10), ctx, base, 1 | 2, pp, 1);
    }
    Call(G(8217AE30), ctx, base, post(), bloom & 0xFF, (bloom >> 8) & 0xFF, (bloom >> 16) & 0xFF, bloom >> 24);
    Call(G(8217AF30), ctx, base, post(), saturate & 0xFF, (saturate >> 8) & 0xFF, (saturate >> 16) & 0xFF,
         saturate >> 24);
  } else if (Wcscmp(ctx, base, name, 0x82006644) == 0) {  // L"World"
    Store32(base, f.At(0x5C), ~0u);
    Call(G(82123B50), ctx, base, node, 0x82001E6C, f.At(0x5C));  // L"Ambient"
    Store32(base, Load32(base, kSceneEnv) + 0x170, SwapRedBlue(Load32(base, f.At(0x5C))));
  }
}

void Native_App_Malloc(PPCContext& ctx, u8* base) { Call(G(8220BCD0), ctx, base, ctx.r3.u64); }
// (size): malloc, then memset to 0 (also when malloc failed, as the original does).
void Native_App_AllocZeroed(PPCContext& ctx, u8* base) {
  Frame f(ctx, base, 0x70);
  const uint32_t size = ctx.r3.u32;
  const uint32_t p = uint32_t(Call(G(8220BCD0), ctx, base, size));
  Call(G(82209D60), ctx, base, p, 0, size);
  Ret(ctx, p);
}
// (p): free; returns p.
void Native_App_Free(PPCContext& ctx, u8* base) {
  Frame f(ctx, base, 0x60);
  const uint32_t p = ctx.r3.u32;
  Call(G(8220BF38), ctx, base, p);
  Ret(ctx, p);
}

// --- 2D widgets -------------------------------------------------------------------------------------
//
// A widget (vtable 8200679C, base Task 820066F4: +4 updated, +8 drawn): +C the parent widget,
// +10 dirty bits (1 position, 2 colour), +14 anchor flags, +18 position, +20 position on screen,
// +28 size, +30 own colour, +34 colour on screen (multiplied by the parent's). A widget group
// (vtable 820067C8) keeps its children in an AGList at +38: +40 the node pool, +44 the first used
// node, +54 the count, +58 the pool's size; each node's value (+8) is a child widget.

constexpr uint32_t kWidgetDirtyPos = 1, kWidgetDirtyColor = 2;

// (out, widget, parent, pos, size, flags): the screen position of a box at pos with that size.
// flags & 0xF: 0 pos is the left edge, 1 the centre, 2 the right edge; flags & 0xF0: 0 the top,
// 10 the middle, 20 the bottom; anything else leaves that coordinate as it was in the stack slot
// the original uses below r1 (kept: the slot is read uninitialised). The parent's +20 is added.
void Native_Widget_ComputeAnchoredPos(PPCContext& ctx, u8* base) {
  const uint32_t out = ctx.r3.u32, parent = ctx.r5.u32, pos = ctx.r6.u32, size = ctx.r7.u32;
  const uint32_t flags = ctx.r8.u32;
  const uint32_t slot = ctx.r1.u32 - 0x10;  // x at -10, y at -C
  const double half = K(base, 0x82000E0C);  // 0.5
  // pos - size * 0.5 with one rounding (fnmsubs)
  auto centre = [&](uint32_t at) { return F32(-std::fma(double(LoadF32(base, size + at)), half, -double(LoadF32(base, pos + at)))); };
  auto edge = [&](uint32_t at) { return F32(double(LoadF32(base, pos + at)) - double(LoadF32(base, size + at))); };
  switch (flags & 0xF) {
    case 0: StoreF32(base, slot, float(double(LoadF32(base, pos)))); break;
    case 1: StoreF32(base, slot, float(centre(0))); break;
    case 2: StoreF32(base, slot, float(edge(0))); break;
    default: break;
  }
  switch (flags & 0xF0) {
    case 0x00: StoreF32(base, slot + 4, float(double(LoadF32(base, pos + 4)))); break;
    case 0x10: StoreF32(base, slot + 4, float(centre(4))); break;
    case 0x20: StoreF32(base, slot + 4, float(edge(4))); break;
    default: break;
  }
  if (parent != 0) {
    const double x = F32(double(LoadF32(base, parent + 0x20)) + double(LoadF32(base, slot)));
    const double y = F32(double(LoadF32(base, parent + 0x24)) + double(LoadF32(base, slot + 4)));
    StoreF32(base, slot, float(x));
    StoreF32(base, slot + 4, float(y));
  }
  Store64(base, out, Load64(base, slot));
}

// The children of a group: calls fn(node, child) for each used node of the list at +38.
template <typename Fn>
void WidgetGroup_ForEach(u8* base, uint32_t group, Fn fn) {
  for (uint32_t node = Load32(base, group + 0x44); node != 0; node = Load32(base, node))
    fn(node, Load32(base, node + 8));
}

// (group): every child loses its parent (and, if it had one, is marked to recompute its position
// and colour), then the list is emptied (820D89C0, a tail call in the original).
void Native_WidgetGroup_DetachAll(PPCContext& ctx, u8* base) {
  const uint32_t group = ctx.r3.u32;
  WidgetGroup_ForEach(base, group, [&](uint32_t, uint32_t child) {
    if (Load32(base, child + 0xC) == 0) return;
    Store32(base, child + 0xC, 0);
    uint32_t dirty = Load32(base, child + 0x10);
    if ((dirty & kWidgetDirtyPos) == 0) Store32(base, child + 0x10, dirty | kWidgetDirtyPos);
    dirty = Load32(base, child + 0x10);
    // The original tests (dirty & 2) == 1, never true: the colour bit is always stored.
    Store32(base, child + 0x10, dirty | kWidgetDirtyColor);
  });
  Call(G(820D89C0), ctx, base, group + 0x38);
}

// (group): Widget_UpdatePosition on the group; if it moved, each child is marked to recompute its
// position. Returns whether it moved.
void Native_WidgetGroup_UpdatePosition(PPCContext& ctx, u8* base) {
  const uint32_t group = ctx.r3.u32;
  Frame f(ctx, base, 0x60);
  const uint32_t moved = uint32_t(Call(G(82175890), ctx, base, group));
  WidgetGroup_ForEach(base, group, [&](uint32_t, uint32_t child) {
    if (moved == 0) return;
    const uint32_t dirty = Load32(base, child + 0x10);
    if ((dirty & kWidgetDirtyPos) == 0) Store32(base, child + 0x10, dirty | kWidgetDirtyPos);
  });
  Ret(ctx, moved);
}

// (group): Widget_UpdateColor on the group; if it changed, each child is marked to recompute its
// colour (the bit is stored even when set, as the original's test can never match). Returns
// whether it changed.
void Native_WidgetGroup_UpdateColor(PPCContext& ctx, u8* base) {
  const uint32_t group = ctx.r3.u32;
  Frame f(ctx, base, 0x60);
  const uint32_t changed = uint32_t(Call(G(82175928), ctx, base, group));
  WidgetGroup_ForEach(base, group, [&](uint32_t, uint32_t child) {
    if (changed == 0) return;
    Store32(base, child + 0x10, Load32(base, child + 0x10) | kWidgetDirtyColor);
  });
  Ret(ctx, changed);
}

// (group): removes (WidgetGroup_RemoveChild) every child whose +4 (updated) is 0. The next node
// is read before the removal.
void Native_WidgetGroup_RemoveInactive(PPCContext& ctx, u8* base) {
  const uint32_t group = ctx.r3.u32;
  Frame f(ctx, base, 0x70);
  uint32_t node = Load32(base, group + 0x44);
  while (node != 0) {
    const uint32_t child = Load32(base, node + 8);
    node = Load32(base, node);
    if (Load32(base, child + 4) == 0) Call(G(82175E70), ctx, base, group, child);
  }
}

// --- AGList -------------------------------------------------------------------------------------
//
// An AGList: +8 the pool of nodes (12 bytes: +0 next, +4 previous, +8 the value), +C/+10 the used
// list's first and last node, +14/+18 the free list's, +1C the number used, +20 the pool's size.

// (list {first, last}, node, at): links node in before `at`; before the first node if `at` is 0 or
// not in the list.
void Native_AGList_InsertBefore(PPCContext& ctx, u8* base) {
  const uint32_t list = ctx.r3.u32, node = ctx.r4.u32;
  uint32_t at = ctx.r5.u32;
  bool found = false;
  if (at != 0)
    for (uint32_t n = Load32(base, list); n != 0; n = Load32(base, n))
      if (n == at) {
        found = true;
        break;
      }
  if (!found) at = Load32(base, list);
  const uint32_t prev = at != 0 ? Load32(base, at + 4) : 0;
  Store32(base, prev != 0 ? prev : list, node);
  Store32(base, node + 4, prev);
  Store32(base, node, at);
  Store32(base, at != 0 ? at + 4 : list + 4, node);
}

// (out, list, iterator*): if the iterator's node is in the used list, it is unlinked, put at the
// end of the free list and the count lowered; *out is the node after it (else the node itself).
// Returns out.
void Native_AGList_Erase(PPCContext& ctx, u8* base) {
  const uint32_t out = ctx.r3.u32, list = ctx.r4.u32, it = ctx.r5.u32;
  Frame f(ctx, base, 0x70);
  const uint32_t node = Load32(base, it);
  Store32(base, out, node);
  if (node != 0) {
    bool found = false;
    for (uint32_t n = Load32(base, list + 0xC); n != 0; n = Load32(base, n))
      if (n == node) {
        found = true;
        break;
      }
    if (found) {
      Store32(base, out, Load32(base, node));
      Call(G(822004C0), ctx, base, list + 0xC, node);
      Call(G(82200538), ctx, base, list + 0x14, Load32(base, it), Load32(base, list + 0x18));
      Store32(base, list + 0x1C, Load32(base, list + 0x1C) - 1);
    }
  }
  Ret(ctx, out);
}

// (list, value*): erases the first used node whose value is *value; 1 if there was one. The
// iterator lives in the original's stack slot +50, the erase's result in +54.
void Native_AGList_RemoveValue(PPCContext& ctx, u8* base) {
  const uint32_t list = ctx.r3.u32, value = ctx.r4.u32;
  Frame f(ctx, base, 0x60);
  uint32_t node = Load32(base, list + 0xC);
  Store32(base, f.At(0x50), node);
  while (node != 0) {
    if (Load32(base, node + 8) == Load32(base, value)) {
      Call(G(82175B00), ctx, base, f.At(0x54), list, f.At(0x50));
      return Ret(ctx, 1);
    }
    node = Load32(base, node);
    Store32(base, f.At(0x50), node);
  }
  Ret(ctx, 0);
}

// --- Random numbers -------------------------------------------------------------------------------

// (state, seed): Knuth's subtractive generator (Numerical Recipes ran3) with its 55 words at
// state+0..+D8: word 54 is the seed, the others filled in the order 21*i mod 55, then four
// rounds of word[k] -= word[(k + 31) mod 55]; the indexes +DC = 0 and +E0 = 31.
void Native_RandomState_Seed(PPCContext& ctx, u8* base) {
  const uint32_t state = ctx.r3.u32;
  uint32_t mj = ctx.r4.u32, mk = 1;
  Store32(base, state + 0xD8, mj);
  for (uint32_t i = 21; i < 0x483; i += 21) {  // i = 21 * 1 .. 21 * 54
    const uint32_t at = state + (i % 55 - 1) * 4;
    Store32(base, at, mk);
    mk = mj - mk;
    mj = Load32(base, at);
  }
  for (int round = 0; round < 4; ++round)
    for (uint32_t k = 0; k < 55; ++k)
      Store32(base, state + k * 4, Load32(base, state + k * 4) - Load32(base, state + (k + 31) % 55 * 4));
  Store32(base, state + 0xE0, 31);
  Store32(base, state + 0xDC, 0);
}

// --- The battle map's grid mesh -------------------------------------------------------------------
//
// The grid: +0 rows, +4 columns, +8 a cell's width (x), +C its depth (z), +10 the height step,
// +14 the first cell's x, +18 its z, +24 the cells: 2 bytes each (bit 7 of the first: drawn;
// the second: the height, signed), 0x50 bytes per row.

constexpr uint32_t kGridMeshVertex = 0x30;  // x y z at +0, u v at +10
constexpr uint32_t kGridMeshCellVertices = 4 * kGridMeshVertex, kGridMeshCellIndices = 8 * 4;

// Counts the drawn cells as GridMesh_BuildCells walks them.
uint32_t GridMesh_CountCells(const u8* base, uint32_t grid) {
  uint32_t n = 0;
  for (int32_t row = 0; row < LoadS32(base, grid) && row < 0x1000; ++row)
    for (int32_t col = 0; col < LoadS32(base, grid + 4) && col < 0x1000; ++col)
      if (Load8(base, grid + 0x24 + uint32_t(row) * 0x50 + uint32_t(col) * 2) & 0x80) ++n;
  return n;
}

// (grid, -, -, vertices, indices, vertex count*, triangle count*): for each drawn cell four
// vertices (corners at the cell's height, u v 0/1) and two triangles as eight index words
// {2, 3, 0, 0} {0, 3, 1, 0} after the cell's first vertex (the fourth of each is 0). The writing
// of one cell is 82177E50 in the original. The counts are read again on every pass of the loops.
void Native_GridMesh_BuildCells(PPCContext& ctx, u8* base) {
  const uint32_t grid = ctx.r3.u32;
  uint32_t vertices = ctx.r6.u32, indices = ctx.r7.u32;
  const uint32_t vertex_count = ctx.r8.u32, triangle_count = ctx.r9.u32;
  const double lift = K(base, 0x82000E88);  // 0.2, added to every height
  const float zero = LoadF32(base, 0x82000CDC), one = LoadF32(base, 0x82000CEC);
  double x = LoadF32(base, grid + 0x14);
  const double z_start = LoadF32(base, grid + 0x18);
  uint32_t first = 0, triangles = 0;
  for (int32_t row = 0; row < LoadS32(base, grid); ++row) {
    double z = z_start;
    uint32_t cell = grid + 0x24 + uint32_t(row) * 0x50;
    for (int32_t col = 0; col < LoadS32(base, grid + 4); ++col, cell += 2) {
      if (Load8(base, cell) & 0x80) {
        const double z1 = F32(double(LoadF32(base, grid + 0xC)) + z);
        const double x1 = F32(double(LoadF32(base, grid + 8)) + x);
        const double h = double(float(double(int8_t(Load8(base, cell + 1)))));
        const double y = F32(std::fma(h, double(LoadF32(base, grid + 0x10)), lift));
        auto vertex = [&](uint32_t i, double vx, double vz, float u, float v) {
          const uint32_t at = vertices + i * kGridMeshVertex;
          StoreF32(base, at, float(vx));
          StoreF32(base, at + 4, float(y));
          StoreF32(base, at + 8, float(vz));
          StoreF32(base, at + 0x10, u);
          StoreF32(base, at + 0x14, v);
        };
        vertex(0, x, z, zero, zero);
        vertex(1, x1, z, one, zero);
        vertex(2, x, z1, zero, one);
        vertex(3, x1, z1, one, one);
        const uint32_t words[8] = {first + 2, first + 3, first, 0, first, first + 3, first + 1, 0};
        for (uint32_t i = 0; i < 8; ++i) Store32(base, indices + i * 4, words[i]);
        vertices += kGridMeshCellVertices;
        indices += kGridMeshCellIndices;
        first += 4;
        triangles += 2;
      }
      z = F32(double(LoadF32(base, grid + 0xC)) + z);
    }
    x = F32(double(LoadF32(base, grid + 8)) + x);
  }
  Store32(base, vertex_count, first);
  Store32(base, triangle_count, triangles);
}

// --- Drawing and resource files ---------------------------------------------------------------------

// (pool list at Draw2D+3C): +C..+18 cleared (+14 the free list {head, tail}), then each of the
// capacity (+20, reread every pass) 0x18-byte nodes of the block +8 is put at the end of the free
// list with List_InsertAfter(free list, node, free list tail); the used count +1C = 0.
void Native_Draw2D_ResetTextureNodes(PPCContext& ctx, u8* base) {
  const uint32_t list = ctx.r3.u32;
  Frame f(ctx, base, 0x80);
  for (uint32_t at = 0xC; at <= 0x18; at += 4) Store32(base, list + at, 0);
  const uint32_t free_list = list + 0x14;
  for (int32_t i = 0; i < LoadS32(base, list + 0x20); ++i)
    Call(G(82200538), ctx, base, free_list, Load32(base, list + 8) + uint32_t(i) * 0x18, Load32(base, free_list + 4));
  Store32(base, list + 0x1C, 0);
}

constexpr uint32_t kModelTintSaveMesh = 0x8217A3E8;  // ModelTint_SaveMesh: mesh visitor

// (ctx, model): ctx +0..+2F cleared, ctx+30 = model; then the model's "for each mesh" (vtable
// +4C) with ModelTint_SaveMesh, which copies the material colours into ctx (a tail call).
void Native_ModelTint_Capture(PPCContext& ctx, u8* base) {
  const uint32_t tint = ctx.r3.u32, model = ctx.r4.u32;
  Store32(base, tint + 0x30, model);
  for (uint32_t at = 0; at < 0x30; at += 8) Store64(base, tint + at, 0);
  if (model == 0) {
    ctx.r3.u64 = model;
    return;
  }
  CallPtr(ctx, base, Load32(base, Load32(base, model) + 0x4C), model, kModelTintSaveMesh, tint);
}

// The colour fade of the screen effects (PostEffect_StartFade sets these).
constexpr uint32_t kFadeActive = 0x825E27DC;      // nonzero while fading
constexpr uint32_t kFadeTimer = 0x825E27E0;       // 0..1
constexpr uint32_t kSaturateDelta = 0x825E27F0;   // per second, four floats
constexpr uint32_t kSaturateTarget = 0x825E2800;  // four floats
constexpr uint32_t kBloomDelta = 0x825E2810;      // per second, four floats
constexpr uint32_t kBloomTarget = 0x825E2820;     // four floats

// (effect, dt f1): while a fade runs and its timer is below 1: saturate colour +60 += delta*dt;
// bloom colour +50 += delta*dt, or -= once the timer is past 0.5 (fade there and back); at 1 (or
// NaN) both snap to their targets and the fade stops; the timer advances by dt either way. Then
// always the haze phase +80 += haze speed +88 * dt.
void Native_PostEffect_UpdateFade(PPCContext& ctx, u8* base) {
  const uint32_t effect = ctx.r3.u32;
  const double dt = ctx.f1.f64;
  if (Load32(base, kFadeActive) != 0) {
    const double timer = LoadF32(base, kFadeTimer);
    if (timer < K(base, 0x82000CEC)) {  // 1.0
      for (uint32_t i = 0; i < 4; ++i) {
        const double step = F32(LoadF32(base, kSaturateDelta + i * 4) * dt);
        StoreF32(base, effect + 0x60 + i * 4, float(LoadF32(base, effect + 0x60 + i * 4) + step));
      }
      const bool back = timer > K(base, 0x82000E0C);  // 0.5
      for (uint32_t i = 0; i < 4; ++i) {
        const double step = F32(LoadF32(base, kBloomDelta + i * 4) * dt);
        const double v = LoadF32(base, effect + 0x50 + i * 4);
        StoreF32(base, effect + 0x50 + i * 4, float(back ? v - step : v + step));
      }
    } else {
      for (uint32_t i = 0; i < 4; ++i) StoreF32(base, effect + 0x60 + i * 4, LoadF32(base, kSaturateTarget + i * 4));
      Store32(base, kFadeActive, 0);
      for (uint32_t i = 0; i < 4; ++i) StoreF32(base, effect + 0x50 + i * 4, LoadF32(base, kBloomTarget + i * 4));
    }
    StoreF32(base, kFadeTimer, float(timer + dt));
  }
  const double phase = LoadF32(base, effect + 0x80), speed = LoadF32(base, effect + 0x88);
  StoreF32(base, effect + 0x80, float(std::fma(speed, dt, phase)));
}

// The tile highlight: +C the tile count, +10 five 0x20-byte layers {+0 in use, +4 visible, +8 flags,
// +C ARGB, +10 timer, +14 tile count, +18 its vertices, +1C next}, +B0 the first layer, +B4 "needs
// compacting", +B8 512 tiles of 6 vertices (0x90 bytes) each.
constexpr uint32_t kTileHighlightSize = 0x120B8;
constexpr uint32_t kTileBytes = 0x90;

// (highlight): moves the layers' tiles down so they follow each other from +B8 in list order,
// updates each layer's vertex pointer and recounts +C; clears +B4.
void Native_TileHighlight_Compact(PPCContext& ctx, u8* base) {
  const uint32_t hl = ctx.r3.u32;
  uint32_t to = hl + 0xB8;
  Store32(base, hl + 0xC, 0);
  for (uint32_t layer = Load32(base, hl + 0xB0); layer != 0; layer = Load32(base, layer + 0x1C)) {
    const uint32_t from = Load32(base, layer + 0x18);
    if (from == to) {
      to += Load32(base, layer + 0x14) * kTileBytes;
    } else {
      Store32(base, layer + 0x18, to);
      // tile by tile, as the original's memcpy calls (whole tiles, so never overlapping)
      for (uint32_t n = Load32(base, layer + 0x14), src = from; n != 0; --n, to += kTileBytes, src += kTileBytes)
        std::memmove(base + to, base + src, kTileBytes);
    }
    Store32(base, hl + 0xC, Load32(base, layer + 0x14) + Load32(base, hl + 0xC));
  }
  Store32(base, hl + 0xB4, 0);
}

// (highlight, layer): unlinks the layer (marked unused) and compacts; returns 0. A layer not in
// the list still gets its +0 cleared and the last layer's next set to its next, as the original.
void Native_TileHighlight_Remove(PPCContext& ctx, u8* base) {
  const uint32_t hl = ctx.r3.u32, layer = ctx.r4.u32;
  Frame f(ctx, base, 0x60);
  uint32_t prev = 0;
  for (uint32_t at = Load32(base, hl + 0xB0); at != 0 && at != layer; at = Load32(base, at + 0x1C)) prev = at;
  Store32(base, layer, 0);
  const uint32_t next = Load32(base, layer + 0x1C);
  if (prev != 0)
    Store32(base, prev + 0x1C, next);
  else
    Store32(base, hl + 0xB0, next);
  Call(G(8217C250), ctx, base, hl);
  Ret(ctx, 0);
}

// (highlight, dt f1): compacts if needed, then each layer's timer +10 += dt, back to 0 once it is
// not below the pulse period +4 (reread for every layer).
void Native_TileHighlight_Update(PPCContext& ctx, u8* base) {
  const uint32_t hl = ctx.r3.u32;
  const double dt = ctx.f1.f64;
  Frame f(ctx, base, 0x70);
  if (Load32(base, hl + 0xB4) != 0) Call(G(8217C250), ctx, base, hl);
  for (uint32_t layer = Load32(base, hl + 0xB0); layer != 0; layer = Load32(base, layer + 0x1C)) {
    const double t = F32(dt + LoadF32(base, layer + 0x10));
    StoreF32(base, layer + 0x10, float(t));
    if (!(t < LoadF32(base, hl + 4))) StoreF32(base, layer + 0x10, LoadF32(base, 0x82000CDC));
  }
}

// --- Movies and sound calls ------------------------------------------------------------------------

// The sound manager's wave slots: 100 pointers from +50, each slot +4 the name (MEDIA\SFX\<name>.wav),
// +1B0 temporary (1: loaded above the buffer mark and dropped by Sf3Audio_UnloadTempSfx), +1B4 in use.
constexpr uint32_t kSfxSlots = 0x50;
constexpr uint32_t kSfxSlotCount = 100;
constexpr uint32_t kSfxSkipChars = 0x82006D30;  // "17": names starting with these (or empty) are ignored

// The byte compare of the originals: stops at the end of a or at the first difference.
bool DmsSameName(const u8* base, uint32_t a, uint32_t b) {
  for (;; ++a, ++b) {
    const uint8_t c = Load8(base, a);
    const int32_t diff = int32_t(c) - int32_t(Load8(base, b));
    if (c == 0 || diff != 0) return diff == 0;
  }
}
// The slot the name would go into: the first one not in use, 0 if none.
uint32_t DmsFreeSfxSlot(const u8* base, uint32_t audio) {
  for (uint32_t i = 0; i < kSfxSlotCount; ++i) {
    const uint32_t slot = Load32(base, audio + kSfxSlots + i * 4);
    if (Load32(base, slot + 0x1B4) == 0) return slot;
  }
  return 0;
}
// (audio, name, temporary): 1 if the name is skipped or already registered with the same
// temporary flag, else registered in the first free slot (1), or 0 when all 100 are in use.
void DmsAddSfx(PPCContext& ctx, u8* base, uint32_t temporary) {
  const uint32_t audio = ctx.r3.u32, name = ctx.r4.u32;
  Frame f(ctx, base, 0x70);
  if (S32(Call(G(8220C460), ctx, base, name, kSfxSkipChars)) == 0) return Ret(ctx, 1);
  for (uint32_t i = 0; i < kSfxSlotCount; ++i) {
    const uint32_t slot = Load32(base, audio + kSfxSlots + i * 4);
    if (LoadS32(base, slot + 0x1B4) == 1 && Load32(base, slot + 0x1B0) == temporary && DmsSameName(base, name, slot + 4))
      return Ret(ctx, 1);
  }
  const uint32_t slot = DmsFreeSfxSlot(base, audio);
  if (slot == 0) return Ret(ctx, 0);
  uint32_t to = slot + 4;
  for (uint32_t from = name;; ++from, ++to) {
    const uint8_t c = Load8(base, from);
    Store8(base, to, c);
    if (c == 0) break;
  }
  Store32(base, slot + 0x1B0, temporary);
  Store32(base, slot + 0x1B4, 1);
  Ret(ctx, 1);
}
// (audio, name): a permanent sound effect (loaded by Sf3Audio_LoadSfxWav below the buffer mark).
void Native_Sf3Audio_AddSfx(PPCContext& ctx, u8* base) { DmsAddSfx(ctx, base, 0); }
// (audio, name): a temporary one (Sf3Audio_LoadTempSfx / Sf3Audio_UnloadTempSfx).
void Native_Sf3Audio_AddTempSfx(PPCContext& ctx, u8* base) { DmsAddSfx(ctx, base, 1); }

// (material, out*): a material whose alpha +2C is at least 0.99 (82000E78): its colour (+20..+2C
// floats, times 255 and cut to a byte) as 0xAARRGGBB in *out, returns 0 (stop the visit); else
// returns the material (go on). The original also leaves the last byte's conversion below the stack.
void Native_ModelColor_GetMaterialCallback(PPCContext& ctx, u8* base) {
  const uint32_t material = ctx.r3.u32, out = ctx.r4.u32;
  const double alpha = LoadF32(base, material + 0x2C);
  if (alpha < K(base, 0x82000E78)) return Ret(ctx, material);
  const double k = K(base, 0x82001998);  // 255
  auto byte = [&](double v) { return uint32_t(uint8_t(ToInt64TowardZero(F32(v * k)))); };
  const uint32_t r = byte(LoadF32(base, material + 0x20)), g = byte(LoadF32(base, material + 0x24));
  const uint32_t b = byte(LoadF32(base, material + 0x28)), a = byte(alpha);
  Store32(base, out, (((a << 8 | r) << 8) | g) << 8 | b);
  Ret(ctx, 0);
}

constexpr uint32_t kPlatform = 0x825E2838;  // the platform object: sign-in, storage, profile, achievements

// Returns the platform object (labelled Platform_Get, but it is not the sound manager).
void Native_Platform_Get(PPCContext& ctx, u8* base) { Ret(ctx, Load32(base, kPlatform)); }

// --- Save data and profile -------------------------------------------------------------------------

// (platform, wide name): the index of the marketplace item (+11C8: XCONTENT_DATA of 0x134 bytes,
// +11C4 the count, reread every pass) whose display name (+8) matches in its first 128
// characters; -1 if none.
void Native_Storage_FindDlc(PPCContext& ctx, u8* base) {
  const uint32_t platform = ctx.r3.u32, name = ctx.r4.u32;
  Frame f(ctx, base, 0x80);
  for (uint32_t i = 0; i < Load32(base, platform + 0x11C4); ++i) {
    const uint32_t item = Load32(base, platform + 0x11C8) + i * 0x134;
    if (S32(Call(G(8220BAA0), ctx, base, item + 8, name, 0x80)) == 0) return Ret(ctx, i);
  }
  Ret(ctx, uint32_t(-1));
}

// (platform, user, id): 0 if the achievement queue (+288, +284 entries of 0x38: +0 user, +4 id)
// already holds {user, id}, else 1.
void Native_Platform_IsAchievementNew(PPCContext& ctx, u8* base) {
  const uint32_t platform = ctx.r3.u32, user = ctx.r4.u32, id = ctx.r5.u32;
  const uint32_t count = Load32(base, platform + 0x284);
  if (count != 0) {
    uint32_t entry = Load32(base, platform + 0x288);
    for (uint32_t i = 0; i < count; ++i, entry += 0x38)
      if (Load32(base, entry) == user && Load32(base, entry + 4) == id) return Ret(ctx, 0);
  }
  Ret(ctx, 1);
}

// (ignored, user, context, value): XUserSetContext(user, context, value) (a tail call).
void Native_XUserSetContext_Callback(PPCContext& ctx, u8* base) {
  Call(G(82181D28), ctx, base, ctx.r4.u64, ctx.r5.u64, ctx.r6.u64);
}
// (ignored, user, value): XUserSetContext(user, 0x8001, value) (a tail call).
void Native_XUserSetContext_8001(PPCContext& ctx, u8* base) {
  Call(G(82181D28), ctx, base, ctx.r4.u64, 0x8001, ctx.r5.u64);
}

// The profile settings: 26 copies of XUSER_PROFILE_SETTING (0x28 bytes) from +310: +0 source,
// +10 setting id (its top nibble the data type), +18 XUSER_DATA (+20 the value, or size and +24
// pointer). +724 a read in progress; +72C a 1000-character text buffer.
constexpr uint32_t kProfileSettings = 0x310;
constexpr uint32_t kProfileText = 0x72C;
constexpr uint32_t kProfileTextChars = 0x3E8;
constexpr uint32_t kFormatFloat = 0x82006DF4;  // L"%f"

// (platform, index, out*): 0 for an index >= 26 or while settings are being read; else *out = the
// setting's XUSER_DATA, the text emptied and, for a setting that was read (source != 0), its
// value written as text (int, int64, double, wide string, float, binary: its first word);
// settings 23..25 of type 1 (the title-specific ones) are set to -1 first. Returns the text.
void Native_Platform_GetProfileSettingText(PPCContext& ctx, u8* base) {
  const uint32_t platform = ctx.r3.u32, index = ctx.r4.u32, out = ctx.r5.u32;
  Frame f(ctx, base, 0x70);
  if (index >= 26 || Load32(base, platform + 0x724) != 0) return Ret(ctx, 0);
  const uint32_t setting = platform + kProfileSettings + index * 0x28;
  const uint32_t text = platform + kProfileText;
  Store16(base, text, 0);
  Store32(base, out, setting + 0x18);
  const int32_t source = LoadS32(base, setting);
  if (source == 0) return Ret(ctx, 0);
  if (source == 1 && (index == 23 || index == 24 || index == 25)) Store32(base, setting + 0x20, uint32_t(-1));
  auto print_double = [&](double v) {
    ctx.f1.f64 = v;
    Store64(base, f.At(0x20), std::bit_cast<uint64_t>(v));
    Call(G(821815C8), ctx, base, text, kFormatFloat, Load64(base, f.At(0x20)));
  };
  switch (Load32(base, setting + 0x10) >> 28) {
    case 1:
      Call(G(8220C6A0), ctx, base, Load32(base, setting + 0x20), text, kProfileTextChars, 10);
      break;
    case 2:
      Call(G(8220C820), ctx, base, Load64(base, setting + 0x20), text, kProfileTextChars, 10);
      break;
    case 3:
      print_double(std::bit_cast<double>(Load64(base, setting + 0x20)));
      break;
    case 4:
      Call(G(8220A7E0), ctx, base, text, Load32(base, setting + 0x24), kProfileTextChars);
      Store16(base, platform + 0xEFA, 0);  // the last character
      break;
    case 5:
      print_double(LoadF32(base, setting + 0x20));
      break;
    case 6:
      if (const uint32_t data = Load32(base, setting + 0x24); data != 0)
        Call(G(8220C6A0), ctx, base, Load32(base, data), text, kProfileTextChars, 10);
      break;
  }
  Ret(ctx, text);
}

// --- Global data and resources (820C0000..820C7C50) ---------------------------------------------

// The engine's base directory for files (a string), set by AppResMgr_SetRootPath.
constexpr uint32_t kGlobalEngineRoot = 0x825E88E0;
constexpr uint32_t kGlobalDot = 0x82000CFC;       // "."
constexpr uint32_t kGlobalTextures = 0x82000D00;  // "TEXTURES\\"
// AppResMgr fields (the object is 0x234 bytes).
constexpr uint32_t kResRoot = 0x4;      // char[256]: the root path of every file name
constexpr uint32_t kResPath = 0x104;    // char[256]: the last full path made
constexpr uint32_t kResExt = 0x204;     // char[4]: the default texture extension (no dot)
constexpr uint32_t kResGetExtSlot = 19; // vtable slot returning kResExt

// Guest string helpers: strcpy and strcat as the game's inline loops do them.
void GlobalStrcpy(u8* base, uint32_t to, uint32_t from) {
  uint8_t c;
  do {
    c = Load8(base, from++);
    Store8(base, to++, c);
  } while (c != 0);
}
uint32_t GlobalStrlen(const u8* base, uint32_t s) {
  uint32_t n = 0;
  while (Load8(base, s + n) != 0) ++n;
  return n;
}
// strcat; returns the source pointer one past its terminating zero (what the loops leave in r3).
uint32_t GlobalStrcat(u8* base, uint32_t to, uint32_t from) {
  to += GlobalStrlen(base, to);
  uint8_t c;
  do {
    c = Load8(base, from++);
    Store8(base, to++, c);
  } while (c != 0);
  return from;
}

// (record, entry): the entry's 32-bit id at +0.
void Native_RecordId32_Get(PPCContext& ctx, u8* base) { Ret(ctx, Load32(base, ctx.r4.u32)); }

// (resmgr, path): copies path into resmgr+4, then that into the engine's root directory string;
// returns 0.
void Native_AppResMgr_SetRootPath(PPCContext& ctx, u8* base) {
  const uint32_t root = ctx.r3.u32 + kResRoot;
  GlobalStrcpy(base, root, ctx.r4.u32);
  GlobalStrcpy(base, kGlobalEngineRoot, root);
  Ret(ctx, 0);
}

// (resmgr, name): a name with no '.' gets "." and the default extension (virtual slot 19)
// appended. Returns what the original leaves in r3: strchr's result when there is a dot, else the
// extension pointer one past its end.
void Native_AppResMgr_AddDefaultExtension(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32, name = ctx.r4.u32;
  Frame f(ctx, base, 0x70);
  uint32_t dot = 0;
  for (uint32_t at = name;; ++at) {  // strchr(name, '.')
    const uint8_t c = Load8(base, at);
    if (c == '.') {
      dot = at;
      break;
    }
    if (c == 0) break;
  }
  if (dot != 0) return Ret(ctx, dot);
  GlobalStrcat(base, name, kGlobalDot);
  const uint32_t get = Load32(base, Load32(base, self) + kResGetExtSlot * 4);
  const uint32_t ext = uint32_t(CallPtr(ctx, base, get, self));
  Ret(ctx, GlobalStrcat(base, name, ext));
}

// (resmgr, name): resmgr+104 = root path + name; returns resmgr+104.
void Native_AppResMgr_MakePath(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  GlobalStrcpy(base, self + kResPath, self + kResRoot);
  GlobalStrcat(base, self + kResPath, ctx.r4.u32);
  Ret(ctx, self + kResPath);
}

// (resmgr, out, model path): out = the path's directory (up to and with the last '\', else the
// last '/', else empty) followed by "TEXTURES\"; returns out. The directory part is what the
// engine's 821DDC78 does with strrchr and strncpy.
void Native_AppResMgr_TextureDirOf(PPCContext& ctx, u8* base) {
  const uint32_t out = ctx.r4.u32, path = ctx.r5.u32;
  const uint32_t n = GlobalStrlen(base, path);
  int64_t cut = -1;
  for (uint32_t i = 0; i < n; ++i)
    if (Load8(base, path + i) == '\\') cut = i;
  if (cut < 0)
    for (uint32_t i = 0; i < n; ++i)
      if (Load8(base, path + i) == '/') cut = i;
  const uint32_t len = uint32_t(cut + 1);  // strncpy of len chars (len <= n: no padding)
  for (uint32_t i = 0; i < len; ++i) Store8(base, out + i, Load8(base, path + i));
  Store8(base, out + len, 0);
  GlobalStrcat(base, out, kGlobalTextures);
  Ret(ctx, out);
}

// (resmgr, extension): copies it into resmgr+204.
void Native_AppResMgr_SetDefaultExtension(PPCContext& ctx, u8* base) {
  GlobalStrcpy(base, ctx.r3.u32 + kResExt, ctx.r4.u32);
}

// The stripped debug print: does nothing.
void Native_Global_EmptyFunction(PPCContext& ctx, u8* base) {}

// (out, v): out = v / |v| in floats (scale 0 when |v|^2 is 0). y and z are read again after out's x
// is written, as in the original (it matters when out == v).
void Native_Vec3_Normalize(PPCContext& ctx, u8* base) {
  const uint32_t out = ctx.r3.u32, v = ctx.r4.u32;
  const double x = LoadF32(base, v), z = LoadF32(base, v + 8), y = LoadF32(base, v + 4);
  double len2 = F32(y * y);
  len2 = F32(std::fma(x, x, len2));
  len2 = F32(std::fma(z, z, len2));
  double scale = K(base, 0x82000CDC);  // 0
  if (len2 != scale) scale = F32(K(base, 0x82000CEC) / F32(std::sqrt(len2)));  // 1 / sqrt
  StoreF32(base, out, float(F32(x * scale)));
  StoreF32(base, out + 4, float(F32(scale * double(LoadF32(base, v + 4)))));
  StoreF32(base, out + 8, float(F32(scale * double(LoadF32(base, v + 8)))));
}

// (set): the 0xB8-byte ease curve set at GlobalManager+10: four curves of 0x18 bytes at +0, +18,
// +30, +48 (vtables 82000E70 linear and 82000E74 quadratic; +8 end, +C start, +10 one, +14 scale),
// the pointers +60..+70 to itself and the curves, and three {id, ...} slots at +84, +9C, +B4.
// The float defaults are the game's constants, copied as they are. Returns set.
void Native_EaseCurveSet_Constructor(PPCContext& ctx, u8* base) {
  const uint32_t s = ctx.r3.u32;
  auto copy = [&](uint32_t at, uint32_t constant) { Store32(base, s + at, Load32(base, constant)); };
  const uint32_t one = 0x82000CEC;
  Store32(base, s + 0x00, 0x82000E70);
  Store32(base, s + 0x18, 0x82000E74);
  Store32(base, s + 0x30, 0x82000E70);
  Store32(base, s + 0x48, 0x82000E74);
  for (uint32_t i = 0; i < 3; ++i) Store32(base, s + 0x84 + i * 0x18, i);
  copy(0x0C, 0x82000E0C);
  copy(0x14, 0x82000E0C);
  copy(0x20, 0x82000E90);
  copy(0x08, 0x82000E94);
  copy(0x10, one);
  copy(0x2C, 0x82000E8C);
  copy(0x24, 0x82000E90);
  copy(0x28, one);
  copy(0x38, 0x82000E88);
  copy(0x44, 0x82000E84);
  copy(0x3C, one);
  copy(0x40, 0x82000E80);
  copy(0x50, 0x82000E7C);
  Store32(base, s + 0x60, s);
  copy(0x54, 0x82000E80);
  copy(0x58, one);
  copy(0x5C, 0x82000E78);
  Store32(base, s + 0x70, s + 0x60);
  Store32(base, s + 0x64, s + 0x18);
  Store32(base, s + 0x88, s + 0x64);
  Store32(base, s + 0x68, s + 0x30);
  Store32(base, s + 0x6C, s + 0x48);
  copy(0x78, one);
  copy(0x90, one);
  Store32(base, s + 0xA0, s + 0x68);
  copy(0xA8, one);
  Store32(base, s + 0x7C, 1);
  Store32(base, s + 0x94, 1);
  Store32(base, s + 0xAC, 2);
  Ret(ctx, s);
}

// --- Scene settings files and game-state accessors (820C7C50..820CB220) ---------------------------

constexpr uint32_t kSceneGlobalManager = 0x825E16E0;  // GlobalManager_Get returns it

// LensFlareSpots_Add(set, texture, size f1, distance f2, colour): appends {texture, distance,
// size, colour} while count (+24) < capacity (+28); 1 if added, 0 for no texture or a full set.
void Native_LensFlareSpots_Add(PPCContext& ctx, u8* base) {
  const uint32_t set = ctx.r3.u32, texture = ctx.r4.u32;
  if (texture == 0) return Ret(ctx, 0);
  const int32_t count = LoadS32(base, set + 0x24);
  if (count >= LoadS32(base, set + 0x28)) return Ret(ctx, 0);
  const uint32_t spot = (uint32_t(count) << 4) + Load32(base, set + 0x2C);
  if (spot == 0) return Ret(ctx, 0);
  StoreF32(base, spot + 4, float(ctx.f2.f64));
  Store32(base, spot, texture);
  StoreF32(base, spot + 8, float(ctx.f1.f64));
  Store32(base, spot + 0xC, ctx.r7.u32);
  Store32(base, set + 0x24, Load32(base, set + 0x24) + 1);
  Ret(ctx, 1);
}

// LevelUp_FormatGains(tables, character id, old level, new level, size, out): writes into out (at
// most size - 1 characters and the end) the lines for a character going from the old to the new
// level: the special attacks it learns (character record +20.. three skill ids, +1B.. the level
// each is learnt at: UI strings 9000 heading, 9001 per skill with its name, 9002 closing), and for
// character 233 the changes of two level-based values (strings 9020 and 9030). The last line's
// newline is removed. Returns the number of lines; 0 if size < 2 or out is null.
void Native_LevelUp_FormatGains(PPCContext& ctx, u8* base) {
  const uint32_t tables = ctx.r3.u32, id = ctx.r4.u32, size = ctx.r7.u32, out = ctx.r8.u32;
  const int32_t from = S32(ctx.r5.u64), to = S32(ctx.r6.u64);
  if (S32(size) < 2 || out == 0) return Ret(ctx, 0);
  Frame f(ctx, base, 0x8D0);
  const uint32_t text = f.At(0x50);  // 0x400 wide characters
  constexpr uint32_t kNewline = 0x82000F94;  // L"\n"
  Call(G(82209D60), ctx, base, text, 0, 0x800);
  uint32_t at = text;
  int32_t lines = 0;
  auto ui = [&](uint32_t string) { return uint32_t(Call(G(820C9770), ctx, base, tables, string)); };
  auto print = [&](uint32_t format, auto... args) {
    at += uint32_t(Call(G(820C8758), ctx, base, at, format, args...)) << 1;
  };
  const uint32_t character = uint32_t(Call(G(820C9A28), ctx, base, tables, id));
  if (character != 0) {
    for (uint32_t i = 0; i < 3; ++i) {
      const int32_t skill = LoadS32(base, character + 0x20 + i * 4);
      if (skill <= 0) continue;
      const int32_t level = int8_t(Load8(base, character + 0x1B + i));
      if (level <= from || level > to) continue;
      if (lines == 0) print(ui(9000));
      const uint32_t name = uint32_t(Call(G(820C9550), ctx, base, tables, uint32_t(skill)));
      print(ui(9001), name);
      ++lines;
    }
    if (lines > 0) {
      print(ui(9002));
      print(kNewline);
    }
  }
  if (id == 233) {
    int32_t a = S32(Call(G(821149D8), ctx, base, uint32_t(from)));
    int32_t b = S32(Call(G(821149D8), ctx, base, uint32_t(to)));
    if (a != b) {
      print(ui(9020), uint32_t(b));
      print(kNewline);
      ++lines;
    }
    a = S32(Call(G(82114A10), ctx, base, uint32_t(from)));
    b = S32(Call(G(82114A10), ctx, base, uint32_t(to)));
    if (a != b) {
      print(ui(9030), uint32_t(b));
      Call(G(820C8758), ctx, base, at, kNewline);  // (the position is not moved after this one)
      ++lines;
    }
  }
  const int32_t length = S32(Call(G(8220A840), ctx, base, text));
  if (length > 1 && length < 0x400 && Load16(base, text + uint32_t(length) * 2 - 2) == '\n')
    Store16(base, text + uint32_t(length) * 2 - 2, 0);
  Call(G(8220A7E0), ctx, base, out, text, size - 1);
  Store16(base, out + size * 2 - 2, 0);
  Ret(ctx, uint32_t(lines));
}

// Game_ProgressWord147E(): the progress block's s16 at +147E.
void Native_Game_ProgressWord147E(PPCContext& ctx, u8* base) {
  const uint32_t progress = Load32(base, kSceneGlobalManager + 0xC4);
  Ret(ctx, uint32_t(int32_t(int16_t(Load16(base, progress + 0x147E)))));
}

// Params_ReadAudioVolumes(params, node): each child gives L"Type" and L"V1".."V5" (ints), stored
// in the 0x14-byte entry params + 0x38 + type * 0x14 (the type is read back from the stack
// before each store, as the original does; a missing Type leaves 0).
void Native_Params_ReadAudioVolumes(PPCContext& ctx, u8* base) {
  const uint32_t params = ctx.r3.u32, node = ctx.r4.u32;
  Frame f(ctx, base, 0xB0);
  const uint32_t children = uint32_t(Call(G(821239A0), ctx, base, node));
  const uint32_t type = f.At(0x50);
  for (uint32_t child = uint32_t(Call(G(82123978), ctx, base, children)); child != 0;
       child = uint32_t(Call(G(82123980), ctx, base, children))) {
    Store32(base, type, 0);
    Call(G(82123A88), ctx, base, child, 0x82000F98, type);  // L"Type"
    constexpr uint32_t kValues[5] = {0x82000FA4, 0x82000FAC, 0x82000FB4, 0x82000FBC, 0x82000FC4};  // L"V1".."V5"
    for (uint32_t v = 0; v < 5; ++v)
      Call(G(82123A88), ctx, base, child, kValues[v], Load32(base, type) * 0x14 + params + 0x38 + v * 4);
  }
}

// Params_ReadGameSettings(params, node): MISC\PARAM.XML's settings element. Missing attributes get
// the defaults below. params: +0 FloatDuration, +4 FloatHeight, +8 ForceTimeIntervalMin, +C Max
// (from the first child of L"BattleUI", if it is L"FloatUI"), +10 BattleDialogueRange, +14
// MarshalingBGM, +18 TitleBGM, +1C BattleWinBGM, +20 BattleLoseBGM, +24..+34 ChapBGM1-5, +38 the
// audio volumes, +74 the cursor Speed, +78 JumpThreshold, +7C JumpMax (int), +80 CamMoveThr, +84
// CamStopThr (from L"BattleCursor"). Returns 1, or 0 for a node without a name.
void Native_Params_ReadGameSettings(PPCContext& ctx, u8* base) {
  const uint32_t params = ctx.r3.u32, node = ctx.r4.u32;
  Frame f(ctx, base, 0x120);
  const uint32_t name = uint32_t(Call(G(82123970), ctx, base, node));
  if (name == 0) return Ret(ctx, 0);
  auto real = [&](uint32_t from, uint32_t attribute, uint32_t at, uint32_t fallback) {
    if (Call(G(82123A40), ctx, base, from, attribute, at) == 0) Store32(base, at, Load32(base, fallback));
  };
  auto integer = [&](uint32_t from, uint32_t attribute, uint32_t at, uint32_t fallback) {
    if (Call(G(82123A88), ctx, base, from, attribute, at) == 0) Store32(base, at, fallback);
  };
  real(name, 0x820011F8, params + 0x10, 0x820011F4);  // L"BattleDialogueRange"
  integer(name, 0x820011E0, params + 0x18, 0);         // L"TitleBGM"
  integer(name, 0x820011C4, params + 0x14, 0);         // L"MarshalingBGM"
  integer(name, 0x820011A8, params + 0x1C, 0);         // L"BattleWinBGM"
  integer(name, 0x8200118C, params + 0x20, 0);         // L"BattleLoseBGM"
  constexpr uint32_t kChapters[5] = {0x82001178, 0x82001164, 0x82001150, 0x8200113C, 0x82001128};  // L"ChapBGM1".."5"
  for (uint32_t i = 0; i < 5; ++i) integer(name, kChapters[i], params + 0x24 + i * 4, 0);
  // (The attributes above are read from the name the first call returned, as the original does:
  // SkillXml_Name's result is what it passes on.)
  const uint32_t children = uint32_t(Call(G(821239A0), ctx, base, name));
  for (uint32_t child = uint32_t(Call(G(82123978), ctx, base, children)); child != 0;
       child = uint32_t(Call(G(82123980), ctx, base, children))) {
    if (Wcscmp(ctx, base, uint32_t(Call(G(82123970), ctx, base, child)), 0x82000FCC) == 0) {  // L"AudioVolume"
      Call(G(820C9DD8), ctx, base, params, child);
    } else if (Wcscmp(ctx, base, uint32_t(Call(G(82123970), ctx, base, child)), 0x82000FE4) == 0) {  // L"BattleCursor"
      real(child, 0x82001000, params + 0x74, 0x82000E94);   // L"Speed"
      integer(child, 0x8200100C, params + 0x7C, 5);          // L"JumpMax"
      real(child, 0x8200101C, params + 0x78, 0x82001118);   // L"JumpThreshold"
      real(child, 0x82001038, params + 0x80, 0x8200111C);   // L"CamMoveThr"
      real(child, 0x82001050, params + 0x84, 0x82001120);   // L"CamStopThr"
    } else if (Wcscmp(ctx, base, uint32_t(Call(G(82123970), ctx, base, child)), 0x82001068) == 0) {  // L"BattleUI"
      const uint32_t ui = uint32_t(Call(G(82123978), ctx, base, uint32_t(Call(G(821239A0), ctx, base, child))));
      if (Wcscmp(ctx, base, uint32_t(Call(G(82123970), ctx, base, ui)), 0x8200107C) == 0) {  // L"FloatUI"
        real(ui, 0x8200108C, params + 0x0, 0x82000CEC);  // L"FloatDuration"
        real(ui, 0x820010A8, params + 0x4, 0x82001124);  // L"FloatHeight"
        real(ui, 0x820010C0, params + 0x8, 0x82001120);  // L"ForceTimeIntervalMin"
        real(ui, 0x820010EC, params + 0xC, 0x82000E0C);  // L"ForceTimeIntervalMax"
      }
    }
  }
  Ret(ctx, 1);
}

// Party_FindFreeRecord(object): the first of the 32 records at +38E0 (0x3C bytes) whose id (+38)
// is 0, or 0.
void Native_Party_FindFreeRecord(PPCContext& ctx, u8* base) {
  const uint32_t object = ctx.r3.u32;
  for (uint32_t r = object + 0x38E0; r != object + 0x4060; r += 0x3C)
    if (Load32(base, r + 0x38) == 0) return Ret(ctx, r);
  Ret(ctx, 0);
}
// Party_FindRecord(object, id): the record with this id, or 0.
void Native_Party_FindRecord(PPCContext& ctx, u8* base) {
  const uint32_t object = ctx.r3.u32, id = ctx.r4.u32;
  for (uint32_t r = object + 0x38E0; r != object + 0x4060; r += 0x3C)
    if (Load32(base, r + 0x38) == id) return Ret(ctx, r);
  Ret(ctx, 0);
}

// Progress_InitArmies(progress): the new game's values: scales +4 = 25 and +5 = 1 (and their grid
// cell marked), the ten army entries at +34 (6 bytes: flag 0, then the legion record's u16 +4 and
// +C), the domains' owners at +70.. (domain record byte 1, when 1..10), and the 100 {id, value}
// entries at +F00 cleared and given the ids of the list at [GlobalManager+F4] (+C count, +8
// records of 0x88 bytes).
void Native_Progress_InitArmies(PPCContext& ctx, u8* base) {
  const uint32_t progress = ctx.r3.u32;
  Frame f(ctx, base, 0x80);
  const uint32_t tables = Load32(base, kSceneGlobalManager + 0xC0);
  Store8(base, progress + 4, 25);
  Store8(base, progress + 5, 1);
  Call(G(820CAF80), ctx, base, progress);
  for (int32_t i = 0; i < 10; ++i) {
    const uint32_t army = progress + 0x34 + uint32_t(i) * 6;
    Store16(base, army, 0);
    const uint32_t legion = uint32_t(Call(G(820C9CB8), ctx, base, tables, uint32_t(i)));
    if (legion == 0) continue;
    Store16(base, army + 2, Load16(base, legion + 4));
    Store16(base, army + 4, Load16(base, legion + 0xC));
  }
  for (int32_t i = 0; i < 10; ++i) {
    const uint32_t domain = uint32_t(Call(G(820C9D90), ctx, base, tables, uint32_t(i)));
    if (domain == 0) continue;
    const uint8_t owner = Load8(base, domain + 1);
    if (int8_t(owner) >= 1 && int8_t(owner) <= 10) Store8(base, progress + 0x70 + uint32_t(i), owner);
  }
  const uint32_t list = Load32(base, kSceneGlobalManager + 0xF4);
  const int32_t count = LoadS32(base, list + 0xC);
  Call(G(82209D60), ctx, base, progress + 0xF00, 0, 0x320);
  for (int32_t i = 0; i < count; ++i)
    Store32(base, progress + 0xF00 + uint32_t(i) * 8, Load32(base, Load32(base, list + 8) + uint32_t(i) * 0x88));
}

// --- Application and main loop, round 2 -----------------------------------------------------------

constexpr uint32_t kMainAppFlow = 0x825E2340;      // the AppFlow (vtable 82006728)
constexpr uint32_t kMainScene = 0x825E2344;        // the main.cpp scene object (see kSceneEnv)
constexpr uint32_t kMainAGApp = 0x825E2484;        // the application (vtable 820067FC)
constexpr uint32_t kMainTransitions = 0x825E1FB8;  // UITransitionManager: +1CE84 non-zero while a fade runs
constexpr uint32_t kMainPlatformObj = 0x825E7EB8;  // the platform object (vtable 82006918)
constexpr uint32_t kMainResMgr = 0x825E89E0;       // AppResMgr: files and textures
constexpr uint32_t kMainAllocator = 0x825C8DB0;    // +0 alloc(size, 0, file, line), +4 free(p)
constexpr uint32_t kMainFontHandle = 0x825E26A0;   // FONT\JAPFONT.XBF (never loaded in retail)

// The table of six 0x10-byte buffers at [825E2338] (nothing in the game fills it): each buffer and
// the table are freed when [825E2324] is set; then 825E2324..825E2334 are cleared.
void Native_MainScene_FreeBufferTable(PPCContext& ctx, u8* base) {
  Frame f(ctx, base, 0x70);
  if (Load32(base, 0x825E2324) != 0) {
    for (uint32_t at = 0; at < 0x60; at += 0x10) Call(G(82175498), ctx, base, Load32(base, Load32(base, 0x825E2338) + at));
    const uint32_t table = Load32(base, 0x825E2338);
    Store32(base, 0x825E232C, 0);
    Call(G(82175498), ctx, base, table);
    Store32(base, 0x825E2338, 0);
  }
  Store32(base, 0x825E2324, 0);
  Store32(base, 0x825E2328, 0);
  Store32(base, 0x825E2330, 0);
  Store32(base, 0x825E2334, 0);
}

// (flow): applies a loaded save if one waits (GlobalManager +C0: {pending, block}, +C4 the progress),
// gets the stage numbered flow+C (1 battle, 2 world map, 3 logo, 4 title, 5 party select, 6 game
// clear, 7 ...; 2 and 5 start a fade first), moves +C to +10, starts it (vtable +4) and restarts
// the frame timer. Another number uses the stack slot +50 as the stage (as the original does).
void Native_AppFlow_CreateStage(PPCContext& ctx, u8* base) {
  const uint32_t flow = ctx.r3.u32;
  Frame f(ctx, base, 0x80);
  const uint32_t progress = Load32(base, uint32_t(CallPure(G(820C0038), ctx, base)) + 0xC4);
  const uint32_t loaded = Load32(base, uint32_t(CallPure(G(820C0038), ctx, base)) + 0xC0);
  if (progress != 0 && loaded != 0 && Load32(base, loaded) != 0) {
    Store32(base, loaded, 0);
    Call(G(820CA940), ctx, base, progress, loaded + 4);
    Call(G(820CA738), ctx, base);
  }
  uint32_t stage;
  switch (LoadS32(base, flow + 0xC)) {
    case 1: stage = uint32_t(Call(G(820E1778), ctx, base)); break;
    case 2:
      Call(G(820DD580), ctx, base, Load32(base, kMainTransitions), 2);
      stage = uint32_t(Call(G(82134A88), ctx, base));
      break;
    case 3: stage = uint32_t(Call(G(821594B0), ctx, base)); break;
    case 4: stage = uint32_t(Call(G(82159D00), ctx, base)); break;
    case 5:
      Call(G(820DD580), ctx, base, Load32(base, kMainTransitions), 2);
      stage = uint32_t(Call(G(8215B8E0), ctx, base));
      break;
    case 6: stage = uint32_t(Call(G(82173268), ctx, base)); break;
    case 7: stage = uint32_t(Call(G(8215FF90), ctx, base)); break;
    default: stage = Load32(base, f.At(0x50)); break;
  }
  const uint32_t next = Load32(base, flow + 0xC);
  Store32(base, flow + 0xC, 0);
  Store32(base, flow + 0x10, next);
  CallVirtual(ctx, base, stage, 4);
  Call(G(821DE270), ctx, base, Load32(base, Load32(base, kMainPlatformObj) + 4));
  Ret(ctx, stage);
}

// (flow, f1 dt): every 20 s of play (+14 counts the time) the random generator is reseeded with that
// time in ms; then the input (GlobalManager +0) and the stage are updated.
void Native_AppFlow_Update(PPCContext& ctx, u8* base) {
  const uint32_t flow = ctx.r3.u32;
  const double dt = ctx.f1.f64;
  Frame f(ctx, base, 0x70);
  const double t = LoadF32(base, flow + 0x14);
  if (t > K(base, 0x82001AC4)) {  // 20
    const double ms = F32(t * K(base, 0x82002D28));  // 1000
    Call(G(82176160), ctx, base, uint32_t(uint64_t(ToInt64TowardZero(ms))));
    StoreF32(base, flow + 0x14, LoadF32(base, 0x82000CDC));
  }
  StoreF32(base, flow + 0x14, float(F32(dt + double(LoadF32(base, flow + 0x14)))));
  const uint32_t input = Load32(base, uint32_t(CallPure(G(820C0038), ctx, base)));
  ctx.f1.f64 = dt;
  CallF(G(820C75D0), ctx, base, 1, input);
  ctx.f1.f64 = dt;
  Call(G(821740E8), ctx, base, flow);
}

// (scene): the font file's name (root +14 then FONT\JAPFONT.XBF, built on the stack at +50) goes to
// the font loader, a stub returning 0 in retail; then the AppFlow is made (main.cpp line 0x84) into
// +114 and 825E2340, and the light (821E0B70) into +8 and started (vtable +18).
void Native_MainScene_Init(PPCContext& ctx, u8* base) {
  const uint32_t scene = ctx.r3.u32;
  Frame f(ctx, base, 0x170);
  if (Load32(base, kMainFontHandle) == 0) {
    uint32_t to = f.At(0x50);
    for (uint32_t from = scene + 0x14;; ++from, ++to) {
      const uint8_t c = Load8(base, from);
      Store8(base, to, c);
      if (c == 0) break;
    }
    for (uint32_t from = 0x82006754;; ++from, ++to) {  // "FONT\JAPFONT.XBF"
      const uint8_t c = Load8(base, from);
      Store8(base, to, c);
      if (c == 0) break;
    }
    Store32(base, kMainFontHandle, uint32_t(Call(G(822078F0), ctx, base, f.At(0x50))));
  }
  if (Load32(base, scene + 0x114) == 0) {
    uint32_t flow = uint32_t(CallPtr(ctx, base, Load32(base, kMainAllocator), 0x18, 0, 0x82006740, 0x84));
    if (flow != 0) flow = uint32_t(Call(G(82174280), ctx, base, flow));
    Store32(base, scene + 0x114, flow);
    Store32(base, kMainAppFlow, flow);
  }
  const uint32_t light = uint32_t(Call(G(821E0B70), ctx, base, 0));
  Store32(base, scene + 8, light);
  CallVirtual(ctx, base, light, 0x18);
}

// (scene, world): the world drawn. The old one is taken out of the light (+8), +4 and the camera
// [AGApp+134] (vtable +18), the new one put in (vtable +14) and stored in +0 and AGApp +130.
void Native_MainScene_SetWorld(PPCContext& ctx, u8* base) {
  const uint32_t scene = ctx.r3.u32, world = ctx.r4.u32;
  Frame f(ctx, base, 0x80);
  const uint32_t camera = Load32(base, Load32(base, kMainAGApp) + 0x134);
  const uint32_t old = Load32(base, scene);
  if (old == world) return;
  if (old != 0) {
    if (const uint32_t o = Load32(base, scene + 8)) CallVirtual(ctx, base, o, 0x18);
    if (const uint32_t o = Load32(base, scene + 4)) CallVirtual(ctx, base, o, 0x18);
    if (camera != 0) CallVirtual(ctx, base, camera, 0x18);
  }
  if (world != 0) {
    if (const uint32_t o = Load32(base, scene + 8)) CallVirtual(ctx, base, o, 0x14, world);
    if (const uint32_t o = Load32(base, scene + 4)) CallVirtual(ctx, base, o, 0x14, world);
    if (camera != 0) CallVirtual(ctx, base, camera, 0x14, world);
  }
  Store32(base, scene, world);
  Store32(base, Load32(base, kMainAGApp) + 0x130, world);
}

// Copies 16 bytes between 16-byte aligned addresses (lvx/stvx ignore the low four bits).
void MainCopy16(u8* base, uint32_t to, uint32_t from) {
  to &= ~0xFu;
  from &= ~0xFu;
  for (uint32_t i = 0; i < 16; i += 4) Store32(base, to + i, Load32(base, from + i));
}

// (scene): the camera's vectors (from [[AGApp+134]+8] vtable +8: +20, +0, +10) into +120, +130, +140.
void Native_MainScene_CopyCameraVectors(PPCContext& ctx, u8* base) {
  const uint32_t scene = ctx.r3.u32;
  Frame f(ctx, base, 0x60);
  const uint32_t view = Load32(base, Load32(base, Load32(base, kMainAGApp) + 0x134) + 8);
  const uint32_t v = uint32_t(CallVirtual(ctx, base, view, 8));
  MainCopy16(base, scene + 0x120, v + 0x20);
  MainCopy16(base, scene + 0x130, v);
  MainCopy16(base, scene + 0x140, v + 0x10);
}

// (machine): vtable 82006784; each child of the array +20 (count +24, read once) gets vtable +4,
// the array object +18 (vtable 82001FB0) frees its storage, then State_Destructor.
void Native_StateMachine_Destructor(PPCContext& ctx, u8* base) {
  const uint32_t machine = ctx.r3.u32;
  Frame f(ctx, base, 0x70);
  const int32_t count = LoadS32(base, machine + 0x24);
  Store32(base, machine, 0x82006784);
  if (count > 0)
    for (int32_t i = 0; i < count; ++i)
      CallVirtual(ctx, base, Load32(base, Load32(base, machine + 0x20) + uint32_t(i) * 4), 4);
  Store32(base, machine + 0x18, 0x82001FB0);
  Call(G(820DF280), ctx, base, machine + 0x18);
  Call(G(82175188), ctx, base, machine);
}

// (group, f1 dt): Task_UpdateIfActive on each child; the next node is read after each call.
void Native_WidgetGroup_UpdateChildren(PPCContext& ctx, u8* base) {
  const uint32_t group = ctx.r3.u32;
  const double dt = ctx.f1.f64;
  Frame f(ctx, base, 0x70);
  for (uint32_t node = Load32(base, group + 0x44); node != 0; node = Load32(base, node)) {
    ctx.f1.f64 = dt;
    CallF(G(82173FB0), ctx, base, 1, Load32(base, node + 8));
  }
}

// (group): vtable 820067C8; each child is released (Sf3_ReleaseAndFree), the child list +38
// (vtable 820067C4) frees its pool, then the widget and task destructors (vtables 8200679C, 820066F4).
void Native_WidgetGroup_Destructor(PPCContext& ctx, u8* base) {
  const uint32_t group = ctx.r3.u32;
  Frame f(ctx, base, 0x70);
  uint32_t node = Load32(base, group + 0x44);
  Store32(base, group, 0x820067C8);
  for (; node != 0; node = Load32(base, node)) Call(G(82144310), ctx, base, Load32(base, node + 8));
  Store32(base, group + 0x38, 0x820067C4);
  Call(G(82178860), ctx, base, group + 0x38);
  Store32(base, group, 0x8200679C);
  Call(G(82173FA0), ctx, base, group);
}

// (group): Task_DrawIfVisible on each child.
void Native_WidgetGroup_DrawChildren(PPCContext& ctx, u8* base) {
  const uint32_t group = ctx.r3.u32;
  Frame f(ctx, base, 0x60);
  for (uint32_t node = Load32(base, group + 0x44); node != 0; node = Load32(base, node))
    Call(G(82173FD0), ctx, base, Load32(base, node + 8));
}

// (path, size*): the whole file through AppResMgr (vtable +60: (path, 0, 0) -> {data, size}); the
// data, its size in *size; 0 (size untouched) if it failed.
void Native_File_ReadAll(PPCContext& ctx, u8* base) {
  const uint32_t path = ctx.r3.u32, size = ctx.r4.u32;
  Frame f(ctx, base, 0x60);
  const uint32_t got = uint32_t(CallVirtual(ctx, base, Load32(base, kMainResMgr), 0x60, path, 0, 0));
  if (got == 0) return Ret(ctx, 0);
  Store32(base, size, Load32(base, got + 4));
  Ret(ctx, Load32(base, got));
}

// (platform): the millisecond clock times 0.001 (82003958), in seconds.
void Native_AppPlatform_GetTimeSeconds(PPCContext& ctx, u8* base) {
  Frame f(ctx, base, 0x60);
  const uint32_t ms = uint32_t(Call(G(821815B8), ctx, base));
  RetF(ctx, F32(F32(double(ms)) * K(base, 0x82003958)));
}

// (mesh): an identity matrix at +20..+5F (16-byte aligned stores).
void Native_GridMesh_InitTransform(PPCContext& ctx, u8* base) {
  const uint32_t at = (ctx.r3.u32 + 0x20) & ~0xFu;
  const float one = 1.0f, zero = 0.0f;
  for (uint32_t row = 0; row < 4; ++row)
    for (uint32_t col = 0; col < 4; ++col) StoreF32(base, at + row * 16 + col * 4, row == col ? one : zero);
}

// fctiwz as the recompiled code does it: toward zero; NaN and below the range INT_MIN, above INT_MAX.
int32_t MainToInt32(double v) {
  if (std::isnan(v) || v < -2147483648.0) return INT32_MIN;
  if (v >= 2147483647.0) return INT32_MAX;
  return int32_t(v);
}
constexpr uint32_t kMainPads = 0x60;  // bytes per pad in 821E3018's array

// (app): the active pad (profile manager +4) into the input block [app+148]: +0 connected, +14..+20
// the sticks (+50..+5C) times 1000, then, unless a fade runs (all zero but +0), +8/+9 the triggers
// (+48/+4C: 0 below 0.25, else 1 when newly pressed and 2 while held) and the buttons as bytes:
// +2..+5 from +38..+44, +6/+7 from +30/+34, +A/+B from +28/+2C, +C from +24, +D from +20, +E..+11
// from +10..+1C.
void Native_AGApp_ReadPad(PPCContext& ctx, u8* base) {
  const uint32_t app = ctx.r3.u32;
  Frame f(ctx, base, 0x70);
  const uint32_t pads = uint32_t(Call(G(821E3018), ctx, base));
  const uint32_t users = uint32_t(Call(G(8217E160), ctx, base));
  const uint32_t pad = Load32(base, users + 4) * kMainPads + pads;
  auto input = [&] { return Load32(base, app + 0x148); };
  const double k = K(base, 0x82002D28);  // 1000
  Store8(base, input(), Load32(base, pad) != 0);
  for (uint32_t i = 0; i < 4; ++i)
    Store32(base, input() + 0x14 + i * 4, uint32_t(MainToInt32(F32(double(LoadF32(base, pad + 0x50 + i * 4)) * k))));
  if (LoadS32(base, Load32(base, kMainTransitions) + 0x1CE84) == 1) {
    CallPure(G(82209D60), ctx, base, input(), 0, 0x24);
    Store8(base, input(), Load32(base, pad) != 0);
    return;
  }
  const double press = K(base, 0x82001648);  // 0.25
  for (uint32_t i = 0; i < 2; ++i) {
    const uint32_t at = input() + 8 + i;
    if (!(double(LoadF32(base, pad + 0x48 + i * 4)) >= press))  // NaN too
      Store8(base, at, 0);
    else
      Store8(base, at, uint8_t((Load8(base, at) != 0) + 1));
  }
  static constexpr uint8_t kTo[] = {2, 3, 4, 5, 6, 7, 0xA, 0xB, 0xC, 0xD, 0xE, 0xF, 0x10, 0x11};
  static constexpr uint8_t kFrom[] = {0x38, 0x3C, 0x40, 0x44, 0x30, 0x34, 0x28, 0x2C, 0x24, 0x20, 0x10, 0x14, 0x18, 0x1C};
  for (size_t i = 0; i < std::size(kTo); ++i) Store8(base, input() + kTo[i], uint8_t(Load32(base, pad + kFrom[i])));
}

constexpr uint32_t kMainUserNames = 0x825E2490;  // 4 gamer names, 0x80 bytes each
constexpr uint32_t kMainUserFlags = 0x825E2690;  // 4 words: the profile manager's +3C..+48
constexpr uint32_t kMainUsersFirst = 0x825C09F0;   // set until the first users change is seen
constexpr uint32_t kMainLastUserState = 0x825E2488;  // the profile manager's +34 last frame

// The users' words (profile manager +3C..) and gamer names (8217F808) into 825E2690 and 825E2490.
void AGApp_CopyUsers(PPCContext& ctx, u8* base) {
  for (uint32_t i = 0; i < 4; ++i) {
    Store32(base, kMainUserFlags + i * 4, Load32(base, uint32_t(Call(G(8217E160), ctx, base)) + 0x3C + i * 4));
    const uint32_t users = uint32_t(Call(G(8217E160), ctx, base));
    uint32_t from = uint32_t(Call(G(8217F808), ctx, base, users, i));
    for (uint32_t to = kMainUserNames + i * 0x80;; ++to, ++from) {
      const uint8_t c = Load8(base, from);
      Store8(base, to, c);
      if (c == 0) break;
    }
  }
}

// (app, f1 dt): AGApp vtable [4], once a frame. Fades, sound, a finished movie closed; the profile
// manager's news (82180CD0): when the users changed, their names are copied, and if the active user
// signed out or changed (or a user state says so) the movie is closed and the game goes back to the
// title (AppFlow next stage 4, the running stage told to end). Unless the guide is up (+18), the pad
// is read and the scene updated.
void Native_AGApp_Update(PPCContext& ctx, u8* base) {
  const uint32_t app = ctx.r3.u32;
  const double dt = ctx.f1.f64;
  Frame f(ctx, base, 0xB0);
  Call(G(820DD938), ctx, base, Load32(base, kMainTransitions));
  if (const uint32_t sound = Load32(base, 0x825E2834)) {
    ctx.f1.f64 = dt;
    CallF(G(8217D6B8), ctx, base, 1, sound);
  }
  if (const uint32_t movie = Load32(base, 0x825E2830)) Call(G(8217CB60), ctx, base, movie);
  bool update = Call(G(8217E160), ctx, base) == 0;
  if (!update) {
    const uint32_t users = uint32_t(Call(G(8217E160), ctx, base));
    const uint32_t news = uint32_t(Call(G(82180CD0), ctx, base, users));
    if (news & 1) {
      if (Load32(base, kMainUsersFirst) != 0) {
        Store32(base, kMainUsersFirst, 0);
        AGApp_CopyUsers(ctx, base);
      } else {
        const uint32_t active = Load32(base, uint32_t(Call(G(8217E160), ctx, base)) + 4);
        bool back_to_title = false;
        if (Load32(base, uint32_t(Call(G(8217E160), ctx, base)) + 0x30) == 0) {
          bool check = true;
          if (LoadS32(base, kMainUserFlags + active * 4) > 0) {
            if (Load32(base, uint32_t(Call(G(8217E160), ctx, base)) + 0x3C + active * 4) == 0) {
              back_to_title = true;
              check = false;
            } else {
              const uint32_t users2 = uint32_t(Call(G(8217E160), ctx, base));
              uint32_t b = uint32_t(Call(G(8217F808), ctx, base, users2, active));
              uint32_t a = kMainUserNames + active * 0x80;
              int32_t diff;
              for (;; ++a, ++b) {
                const uint8_t ca = Load8(base, a);
                diff = int32_t(ca) - int32_t(Load8(base, b));
                if (ca == 0 || diff != 0) break;
              }
              if (diff != 0) {
                back_to_title = true;
                check = false;
              }
            }
          }
          if (check && Load32(base, uint32_t(Call(G(8217E160), ctx, base)) + 0x2C) != 0 &&
              LoadS32(base, uint32_t(Call(G(8217E160), ctx, base)) + 0x3C + active * 4) > 0)
            back_to_title = true;
        }
        AGApp_CopyUsers(ctx, base);
        if (back_to_title) {
          if (uint8_t(Call(G(8217CB28), ctx, base, Load32(base, 0x825E2830))) != 0)
            Call(G(8217CAF8), ctx, base, Load32(base, 0x825E2830));
          Call(G(82174418), ctx, base, Load32(base, kMainAppFlow), 4);
          Store32(base, Load32(base, Load32(base, kMainAppFlow) + 4) + 4, 1);
        }
      }
    }
    if (news & 0x80) {
      if (LoadS32(base, kMainLastUserState) == 2 && LoadS32(base, uint32_t(Call(G(8217E160), ctx, base)) + 0x34) == 1)
        Call(G(8217DBE0), ctx, base, Load32(base, 0x825E2834));
      Store32(base, kMainLastUserState, Load32(base, uint32_t(Call(G(8217E160), ctx, base)) + 0x34));
    }
    update = Load32(base, uint32_t(Call(G(8217E160), ctx, base)) + 0x18) == 0;
  }
  if (!update) return;
  Call(G(82176B40), ctx, base, app);
  Call(G(82174FB0), ctx, base, Load32(base, kMainScene));
  const uint32_t post = uint32_t(Call(G(8217ADF0), ctx, base));
  ctx.f1.f64 = dt;
  CallF(G(8217B5E0), ctx, base, 1, post);
  ctx.f1.f64 = dt;
  CallF(G(82174A98), ctx, base, 1, Load32(base, kMainScene));
}

// In a battle (g_Battle 825E1FC4), each unit record of [battle+58] (count +8, read each pass) whose
// +30 is 0 and whose 8211F538 value is not below -1 gets the shadow of its model +B0 drawn, and of
// +B4 and +B8 when +A0 is 0 and Motion_FrameValue(+70) is non-zero.
void Native_Battle_DrawUnitShadows(PPCContext& ctx, u8* base) {
  Frame f(ctx, base, 0x80);
  const uint32_t battle = Load32(base, 0x825E1FC4);
  if (battle == 0) return;
  const uint32_t units = Load32(base, battle + 0x58);
  if (units == 0 || LoadS32(base, units + 8) <= 0) return;
  const double low = K(base, 0x82000CE0);  // -1
  for (int32_t i = 0; i < LoadS32(base, units + 8); ++i) {
    const uint32_t unit = uint32_t(Call(G(820CB220), ctx, base, units + 4, uint32_t(i)));
    if (Load32(base, unit + 0x30) != 0) continue;
    Call(G(8211F538), ctx, base, unit);
    if (ctx.f1.f64 < low) continue;
    Call(G(82177090), ctx, base, Load32(base, unit + 0xB0));
    if (Load32(base, unit + 0xA0) != 0) continue;
    if (S32(Call(G(82120E90), ctx, base, unit + 0x70)) == 0) continue;
    Call(G(82177090), ctx, base, Load32(base, unit + 0xB4));
    Call(G(82177090), ctx, base, Load32(base, unit + 0xB8));
  }
}

// (app): AGApp vtable [2]. Releases and frees the scene, sound manager and movie, the shaders
// (825E2468..247C), the post process [825E27D8], the [825E2480] object, the camera +134, the four
// fonts +138..+144, the worker singleton [825E2114] (vtable +0), the profile manager [825E2838]
// and AppResMgr.
void Native_AGApp_Shutdown(PPCContext& ctx, u8* base) {
  const uint32_t app = ctx.r3.u32;
  Frame f(ctx, base, 0x70);
  if (const uint32_t scene = Load32(base, kMainScene)) {
    Call(G(82174E98), ctx, base, scene);
    Call(G(82175498), ctx, base, Load32(base, kMainScene));
    Store32(base, kMainScene, 0);
  }
  if (const uint32_t sound = Load32(base, 0x825E2834)) {
    Call(G(8217DC28), ctx, base, sound);
    Call(G(82175498), ctx, base, Load32(base, 0x825E2834));
    Store32(base, 0x825E2834, 0);
  }
  if (const uint32_t movie = Load32(base, 0x825E2830)) {
    Call(G(8217CBB8), ctx, base, movie);
    Call(G(82175498), ctx, base, Load32(base, 0x825E2830));
    Store32(base, 0x825E2830, 0);
  }
  Call(G(822078F0), ctx, base);
  for (uint32_t at = 0x825E2468; at <= 0x825E247C; at += 4)
    if (const uint32_t shader = Load32(base, at)) Call(G(821E7E28), ctx, base, shader);
  if (const uint32_t post = Load32(base, 0x825E27D8)) {
    Call(G(8217B590), ctx, base, post);
    Call(G(820C1C60), ctx, base, Load32(base, 0x825E27D8));
    Store32(base, 0x825E27D8, 0);
  }
  if (const uint32_t obj = Load32(base, 0x825E2480)) {
    Call(G(821E6948), ctx, base, obj);
    Call(G(821E88B8), ctx, base, obj);
  }
  Call(G(820DDA80), ctx, base);
  if (const uint32_t camera = Load32(base, app + 0x134)) {
    Call(G(821E0CB0), ctx, base, camera);
    Store32(base, app + 0x134, 0);
  }
  for (uint32_t at = app + 0x138; at <= app + 0x144; at += 4) {
    Call(G(8254EDA8), ctx, base, Load32(base, at));
    Store32(base, at, 0);
  }
  CallVirtual(ctx, base, Load32(base, 0x825E2114), 0);
  if (const uint32_t users = Load32(base, 0x825E2838)) {
    Call(G(82180888), ctx, base, users);
    Store32(base, 0x825E2838, 0);
  }
  Call(G(82144310), ctx, base, Load32(base, kMainResMgr));
}

// (mesh, name): the "<name>Network" overlay: GridMesh_BuildCells into two scratch buffers (0x9C40
// vertices of 0x30 bytes, 0x9C40 triangles of 3 words), a 0x60-byte GridMesh object at +CAC with the
// texture (AppResMgr vtable +40), the vertices as {x, y, z, -1, u, v} and the indices as halfwords.
void Native_GridMesh_BuildNetwork(PPCContext& ctx, u8* base) {
  const uint32_t mesh = ctx.r3.u32, name = ctx.r4.u32;
  Frame f(ctx, base, 0x190);
  const uint32_t cells = uint32_t(Call(G(8220BCD0), ctx, base, 0x9C400));
  const uint32_t verts = uint32_t(Call(G(8220BCD0), ctx, base, 0x1D4C00));
  Call(G(82177EE8), ctx, base, mesh, 0x9C40, 0x9C40, verts, cells, f.At(0x54), f.At(0x50));
  uint32_t obj = uint32_t(Call(G(821DD698), ctx, base, 0x60));
  if (obj != 0) obj = uint32_t(Call(G(821786E0), ctx, base, obj));
  Store32(base, mesh + 0xCAC, obj);
  CallPure(G(82209E00), ctx, base, f.At(0x60), 0x820068D0, name);  // "%sNetwork"
  const uint32_t texture = uint32_t(CallVirtual(ctx, base, Load32(base, kMainResMgr), 0x40, f.At(0x60), 1));
  const int32_t nv = LoadS32(base, f.At(0x54));
  Store32(base, Load32(base, mesh + 0xCAC), texture);
  Store32(base, Load32(base, mesh + 0xCAC) + 8, uint32_t(nv));
  const uint32_t v = uint32_t(Call(G(8220BCD0), ctx, base, uint32_t(nv) * 0x18));
  for (int32_t i = 0; i < nv; ++i) {
    const uint32_t from = verts + uint32_t(i) * 0x30, to = v + uint32_t(i) * 0x18;
    StoreF32(base, to, LoadF32(base, from));
    StoreF32(base, to + 4, LoadF32(base, from + 4));
    StoreF32(base, to + 8, LoadF32(base, from + 8));
    Store32(base, to + 0xC, 0xFFFFFFFF);
    StoreF32(base, to + 0x10, LoadF32(base, from + 0x10));
    StoreF32(base, to + 0x14, LoadF32(base, from + 0x14));
  }
  Store32(base, Load32(base, mesh + 0xCAC) + 4, v);
  const int32_t nt = LoadS32(base, f.At(0x50));
  Store32(base, Load32(base, mesh + 0xCAC) + 0x14, uint32_t(nt));
  Store32(base, Load32(base, mesh + 0xCAC) + 0x10, uint32_t(nt) * 3);
  const uint32_t ix = uint32_t(Call(G(8220BCD0), ctx, base, uint32_t(nt) * 6));
  for (int32_t i = 0; i < nt; ++i)
    for (uint32_t k = 0; k < 3; ++k)
      Store16(base, ix + uint32_t(i) * 6 + k * 2, uint16_t(Load32(base, cells + uint32_t(i) * 0x10 + k * 4)));
  Store32(base, Load32(base, mesh + 0xCAC) + 0xC, ix);
  Call(G(8220BF38), ctx, base, cells);
  Call(G(8220BF38), ctx, base, verts);
  Ret(ctx, 1);
}

// (found[2], pad): for a pad 0..3 whose content enumeration (8217F268) gives something, whether each
// of the two content ids of 825C09FC is there; 1, else 0 (found untouched).
void Native_SaveFiles_CheckForPad(PPCContext& ctx, u8* base) {
  const uint32_t found = ctx.r3.u32;
  const int32_t pad = ctx.r4.s32;
  Frame f(ctx, base, 0x80);
  if (pad < 0 || pad >= 4) return Ret(ctx, 0);
  if (S32(Call(G(8217F268), ctx, base, uint32_t(Call(G(8217E160), ctx, base)), uint32_t(pad), 8, 1)) == 0) return Ret(ctx, 0);
  for (uint32_t i = 0; i < 2; ++i) {
    const uint32_t id = Load32(base, 0x825C09FC + i * 4);
    const uint32_t at = uint32_t(Call(G(8217F3D0), ctx, base, uint32_t(Call(G(8217E160), ctx, base)), id));
    Store32(base, found + i * 4, at != 0xFFFFFFFF);
  }
  Ret(ctx, 1);
}

// The font of a text object: AGApp +138 + 4 * [text+38].
uint32_t TextFont(u8* base, uint32_t text) { return Load32(base, Load32(base, kMainAGApp) + (Load32(base, text + 0x38) + 0x4E) * 4); }
// The display offset ([825E2840] +38, +3C) plus a coordinate, as the int the font takes.
uint32_t TextScreen(u8* base, uint32_t at, double v) {
  return uint32_t(MainToInt32(F32(F32(double(LoadS32(base, Load32(base, 0x825E2840) + at))) + v)));
}

// (text, f1 x, f2 y, string, align, color): align 2 right-aligns at x, another non-zero value centres
// (font vtable +4 measures); the colour (vtable +C, with 825C8E50) and the string (vtable +1C).
void Native_Text_Draw(PPCContext& ctx, u8* base) {
  const uint32_t text = ctx.r3.u32, str = ctx.r6.u32, align = ctx.r7.u32, color = ctx.r8.u32;
  double x = ctx.f1.f64;
  const double y = ctx.f2.f64;
  Frame f(ctx, base, 0xA0);
  if (str == 0) return;
  const uint32_t font = TextFont(base, text);
  if (align != 0) {
    CallVirtual(ctx, base, font, 4, str);
    const double w = ctx.f1.f64;
    if (align == 2) {
      x = F32(x - w);
    } else {
      const int64_t half = int64_t(MainToInt32(w) >> 1);
      Store64(base, f.At(0x50), uint64_t(half));
      x = F32(x - F32(double(half)));
    }
  }
  Store32(base, f.At(0x50), color);
  CallVirtual(ctx, base, font, 0xC, f.At(0x50), 0x825C8E50);
  const uint32_t sx = TextScreen(base, 0x38, x), sy = TextScreen(base, 0x3C, y);
  CallVirtual(ctx, base, font, 0x1C, sx, sy, str);
}

// (text, f1 x, f2 y, f5 w, f6 h, string, color): the string in the box (font vtable +14).
void Native_Text_DrawInRect(PPCContext& ctx, u8* base) {
  const uint32_t text = ctx.r3.u32, str = ctx.r6.u32, color = ctx.r7.u32;
  const double x = ctx.f1.f64, y = ctx.f2.f64, w = ctx.f5.f64, h = ctx.f6.f64;
  Frame f(ctx, base, 0xA0);
  if (str == 0) return;
  Store32(base, f.At(0x50), color);
  const uint32_t font = TextFont(base, text);
  CallVirtual(ctx, base, font, 0xC, f.At(0x50), 0x825C8E50);
  const uint32_t sx = TextScreen(base, 0x38, x), sy = TextScreen(base, 0x3C, y);
  CallVirtual(ctx, base, font, 0x14, sx, sy, uint32_t(MainToInt32(w)), uint32_t(MainToInt32(h)), str);
}

// (app): AGApp vtable [1], once at start-up. The camera from the platform's screen size, the video
// settings [825E2840], AppResMgr (data root "<app+4><settings+24>", 2 MB read buffer), the four
// fonts (Font\HGRSMP360.ttf at settings +28..+34), the main scene, sound, movie, pads, the profile
// manager [825E2838], the worker, the transitions, six shaders (825E2468..247C), the post process
// and the [825E2480] object.
void Native_AGApp_Init(PPCContext& ctx, u8* base) {
  const uint32_t app = ctx.r3.u32;
  Frame f(ctx, base, 0x3D0);
  const uint32_t file = 0x820068BC;  // ".\_d3d9\AGApp.cpp"
  const uint32_t fmt = 0x82000B40;   // "%s%s"
  auto alloc = [&](uint32_t size, uint32_t line) {
    return uint32_t(CallPtr(ctx, base, Load32(base, kMainAllocator), size, 0, file, line));
  };
  Call(G(821815B8), ctx, base);
  CallVirtual(ctx, base, Load32(base, kMainPlatformObj), 0x14);
  const double width = ctx.f1.f64;
  CallVirtual(ctx, base, Load32(base, kMainPlatformObj), 0x18);
  const uint32_t height = uint32_t(MainToInt32(ctx.f1.f64)), wide = uint32_t(MainToInt32(width));
  const uint32_t camera = uint32_t(Call(G(821E0AE0), ctx, base, wide, height, 1));
  Store32(base, camera + 0x38, 0);
  Store32(base, app + 0x134, camera);
  ctx.f1.f64 = F32(F32(double(Load32(base, camera + 0x30))) / F32(double(Load32(base, camera + 0x34))));
  ctx.f2.f64 = ctx.f3.f64 = K(base, 0x82000CEC);  // 1
  ctx.f4.f64 = K(base, 0x82002D28);               // 1000
  CallVirtualF(ctx, base, camera, 0x30, 0xF, 1);
  if (Load32(base, 0x825E2840) == 0) {
    uint32_t p = alloc(0x54, 0xA4);
    if (p != 0) p = uint32_t(Call(G(823A73A8), ctx, base, p));
    Store32(base, 0x825E2840, p);
    Call(G(821814B0), ctx, base, p);
    Call(G(82181530), ctx, base, Load32(base, 0x825E2840));
  }
  if (const uint32_t p = alloc(0x234, 0xAA)) Call(G(820C6950), ctx, base, p);
  const uint32_t settings = Load32(base, 0x825E2840);
  CallPure(G(82209E00), ctx, base, f.At(0x160), fmt, app + 4, Load32(base, settings + 0x24));
  Call(G(820C6368), ctx, base, Load32(base, kMainResMgr), 0x200000);
  CallVirtual(ctx, base, Load32(base, kMainResMgr), 4, f.At(0x160));
  CallVirtual(ctx, base, Load32(base, kMainResMgr), 0x48, 0x820068B8);
  CallPure(G(82209E00), ctx, base, f.At(0x60), fmt, f.At(0x160), 0x820068A4);  // Font\HGRSMP360.ttf
  for (uint32_t i = 0; i < 4; ++i)
    Store32(base, app + 0x138 + i * 4, uint32_t(Call(G(821E0A40), ctx, base, f.At(0x60), Load32(base, settings + 0x28 + i * 4))));
  if (Load32(base, kMainScene) == 0) {
    const uint32_t scene = uint32_t(Call(G(82175448), ctx, base, 0x180));
    Store32(base, kMainScene, scene);
    Call(G(82174928), ctx, base, scene);
    const uint32_t name = uint32_t(CallVirtual(ctx, base, Load32(base, kMainResMgr), 8));
    Call(G(82174C10), ctx, base, Load32(base, kMainScene), name);
    Store32(base, Load32(base, kMainScene) + 0xC, wide);
    Store32(base, Load32(base, kMainScene) + 0x10, height);
    Call(G(82174988), ctx, base, Load32(base, kMainScene));
  }
  if (Load32(base, 0x825E2834) == 0) {
    Store32(base, 0x825E2834, uint32_t(Call(G(82175448), ctx, base, 0x22C)));
    const uint32_t bank = uint32_t(Call(G(822078F0), ctx, base, Load32(base, kMainPlatformObj)));
    Call(G(8217CDD8), ctx, base, Load32(base, 0x825E2834), bank);
    Call(G(823E3C60), ctx, base, Load32(base, 0x825E2834));
  }
  if (Load32(base, 0x825E2830) == 0) {
    const uint32_t movie = uint32_t(Call(G(82175448), ctx, base, 0x18));
    Store32(base, 0x825E2830, movie);
    Call(G(8217C8D0), ctx, base, movie);
  }
  const uint32_t zero = uint32_t(Call(G(822078F0), ctx, base, Load32(base, kMainPlatformObj)));
  Call(G(821E2F28), ctx, base, zero, 0, 0);
  Store32(base, app + 0x148, 0x825E2444);
  if (Load32(base, 0x825E2838) == 0) {
    uint32_t p = alloc(0x1320, 0xE5);
    if (p != 0) p = uint32_t(Call(G(823A73A8), ctx, base, p));
    Store32(base, 0x825E2838, p);
    Call(G(82180688), ctx, base, p);
    Call(G(8217E2A0), ctx, base, Load32(base, 0x825E2838), 5);
    Call(G(8217FC58), ctx, base, Load32(base, 0x825E2838), 0x28);
    const uint32_t root = uint32_t(CallVirtual(ctx, base, Load32(base, kMainResMgr), 8));
    CallPure(G(82209E00), ctx, base, f.At(0x260), fmt, root, 0x82006870);  // TitleMarketplaceImage.png
    Call(G(82181128), ctx, base, Load32(base, 0x825E2838), 0, f.At(0x260));
  }
  Call(G(82177158), ctx, base);
  Call(G(820DD618), ctx, base);
  auto shader = [&](uint32_t name, uint32_t to) {
    CallPure(G(82209E00), ctx, base, f.At(0x60), fmt, f.At(0x160), name);
    Store32(base, to, uint32_t(Call(G(821E7E70), ctx, base, f.At(0x60), 0)));
  };
  shader(0x82006864, 0x825E2468);  // Basic.obj
  shader(0x82006854, 0x825E2474);  // BasicEffect.obj
  if (Load32(base, 0x825E27D8) == 0) {
    uint32_t p = alloc(0xD0, 0xFE);
    if (p != 0) p = uint32_t(Call(G(8217B3D8), ctx, base, p));
    Store32(base, 0x825E27D8, p);
    Call(G(8217B448), ctx, base, p);
  }
  if (Load32(base, 0x825E2480) == 0) {
    uint32_t p = uint32_t(Call(G(821DD698), ctx, base, 0x50));
    if (p != 0) p = uint32_t(Call(G(821E6918), ctx, base, p));
    Store32(base, 0x825E2480, p);
  }
  shader(0x82006848, 0x825E2478);  // Shadow.obj
  shader(0x82006838, 0x825E246C);  // BasicWorld.obj
  shader(0x82006824, 0x825E2470);  // BasicOccluder.obj
  shader(0x82006814, 0x825E247C);  // Particle.obj
  Call(G(82186E60), ctx, base, Load32(base, 0x825E86D8), 0);
  Store32(base, 0x825E7FE8, 0);
  Call(G(821E0C48), ctx, base, 0);
  Call(G(821815B8), ctx, base);
}

// (mesh): a 2-triangle quad at +CB4: a GridMesh with the transform rows (300,0,0,0), (0,[82000CDC],0,0),
// (0,0,300,0), (0,0,0,1) (built on the stack at +50..+58 as the original does), 4 black vertices
// (-1..1 in x and z, uv 0..1) and the indices 0 1 2 2 1 3.
void Native_GridMesh_BuildQuad(PPCContext& ctx, u8* base) {
  const uint32_t mesh = ctx.r3.u32;
  Frame f(ctx, base, 0x90);
  uint32_t obj = uint32_t(Call(G(821DD698), ctx, base, 0x60));
  if (obj != 0) obj = uint32_t(Call(G(821786E0), ctx, base, obj));
  Store32(base, mesh + 0xCB4, obj);
  const float zero = float(K(base, 0x82000CDC)), size = float(K(base, 0x82000E50));
  StoreF32(base, f.At(0x50), size);
  StoreF32(base, f.At(0x58), size);
  StoreF32(base, f.At(0x54), zero);
  const uint32_t m = (obj + 0x20) & ~0xFu;
  const float rows[4][4] = {{size, 0, 0, 0}, {0, zero, 0, 0}, {0, 0, size, 0}, {0, 0, 0, 1.0f}};
  for (uint32_t r = 0; r < 4; ++r)
    for (uint32_t c = 0; c < 4; ++c) StoreF32(base, m + r * 16 + c * 4, rows[r][c]);
  Store32(base, Load32(base, mesh + 0xCB4), 0);
  Store32(base, Load32(base, mesh + 0xCB4) + 8, 4);
  const uint32_t v = uint32_t(Call(G(8220BCD0), ctx, base, 0x60));
  const float lo = float(K(base, 0x82000CE0)), hi = float(K(base, 0x82000CEC));  // -1, 1
  const float verts[4][5] = {{lo, zero, lo, zero, zero}, {lo, zero, hi, zero, hi}, {hi, zero, lo, hi, zero}, {hi, zero, hi, hi, hi}};
  for (uint32_t i = 0; i < 4; ++i) {
    const uint32_t at = v + i * 0x18;
    StoreF32(base, at, verts[i][0]);
    StoreF32(base, at + 4, verts[i][1]);
    StoreF32(base, at + 8, verts[i][2]);
    Store32(base, at + 0xC, 0xFF000000);
    StoreF32(base, at + 0x10, verts[i][3]);
    StoreF32(base, at + 0x14, verts[i][4]);
  }
  Store32(base, Load32(base, mesh + 0xCB4) + 4, v);
  Store32(base, Load32(base, mesh + 0xCB4) + 0x14, 2);
  Store32(base, Load32(base, mesh + 0xCB4) + 0x10, 6);
  const uint32_t ix = uint32_t(Call(G(8220BCD0), ctx, base, 0xC));
  static constexpr uint16_t kQuad[] = {0, 1, 2, 2, 1, 3};
  for (uint32_t i = 0; i < 6; ++i) Store16(base, ix + i * 2, kQuad[i]);
  Store32(base, Load32(base, mesh + 0xCB4) + 0xC, ix);
  Ret(ctx, 1);
}

// (dir, actor, want): dir = want normalized; the actor (if any) turns about (0,1,0) by the angle in
// degrees between its forward row (+20 of [actor+8] vtable +4) and dir, signed by the cross product;
// a dot above 0.999 (82003AF8) turns 180 degrees only when dir points back. Returns dir.
void Native_Actor_TurnToDirection(PPCContext& ctx, u8* base) {
  const uint32_t dir = ctx.r3.u32, actor = ctx.r4.u32, want = ctx.r5.u32;
  Frame f(ctx, base, 0x90);
  Call(G(820C76D0), ctx, base, dir, want);
  if (actor == 0) return Ret(ctx, dir);
  const uint32_t fwd = uint32_t(CallVirtual(ctx, base, Load32(base, actor + 8), 4)) + 0x20;
  const double vx = LoadF32(base, dir), vy = LoadF32(base, dir + 4), vz = LoadF32(base, dir + 8);
  const double fx = LoadF32(base, fwd), fy = LoadF32(base, fwd + 4), fz = LoadF32(base, fwd + 8);
  const double zero = K(base, 0x82000CDC);
  StoreF32(base, f.At(0x54), float(K(base, 0x82000CEC)));
  StoreF32(base, f.At(0x50), float(zero));
  StoreF32(base, f.At(0x58), float(zero));
  Store32(base, f.At(0x5C), 0);
  const double dot = float(std::fma(vx, fx, float(std::fma(vy, fy, F32(vz * fz)))));
  double angle;
  if (std::fabs(dot) > K(base, 0x82003AF8)) {
    if (!(dot < zero)) return Ret(ctx, dir);
    angle = K(base, 0x82000CF8);  // 180
  } else {
    const double side = float(std::fma(LoadF32(base, dir + 8), fx, -F32(vx * fz)));
    ctx.f1.f64 = dot;
    CallPure(G(8220BA98), ctx, base);
    const double rad = F32(ctx.f1.f64);
    angle = F32(F32(rad * K(base, 0x82000CF8)) * std::bit_cast<double>(Load64(base, 0x82003AF0)));  // * 180 / pi
    if (side > zero) angle = -angle;
  }
  ctx.f1.f64 = angle;
  CallF(G(821764A0), ctx, base, 1, actor, f.At(0x50));
  Ret(ctx, dir);
}

// The model's matrix (vtable +8) into the stack at +50 (four 16-byte copies), oriented towards point
// (Matrix_OrientTowards); if that worked, set back (vtable +2C, (matrix, 0)) and 1, else 0.
void Model_OrientAndSet(PPCContext& ctx, u8* base, Frame& f, uint32_t model, uint32_t matrix, bool other, uint32_t target) {
  for (uint32_t i = 0; i < 0x40; i += 0x10) MainCopy16(base, f.At(0x50 + i), matrix + i);
  const uint32_t point = other ? uint32_t(CallVirtual(ctx, base, target, 8)) + 0x30 : target;
  if (S32(Call(G(821765B0), ctx, base, f.At(0x50), point)) == 0) return Ret(ctx, 0);
  CallVirtual(ctx, base, model, 0x2C, f.At(0x50), 0);
  Ret(ctx, 1);
}

// (model, point): turns the model to face point.
void Native_Model_LookAtPoint(PPCContext& ctx, u8* base) {
  const uint32_t model = ctx.r3.u32, point = ctx.r4.u32;
  Frame f(ctx, base, 0xB0);
  const uint32_t matrix = uint32_t(CallVirtual(ctx, base, model, 8));
  Model_OrientAndSet(ctx, base, f, model, matrix, false, point);
}

// (model, other): turns the model to face the other model's position (its matrix +30).
void Native_Model_LookAtModel(PPCContext& ctx, u8* base) {
  const uint32_t model = ctx.r3.u32, other = ctx.r4.u32;
  Frame f(ctx, base, 0xB0);
  const uint32_t matrix = uint32_t(CallVirtual(ctx, base, model, 8));
  Model_OrientAndSet(ctx, base, f, model, matrix, true, other);
}

// lvlx: the bytes from at to the end of its 16-byte block, then zeros, as 4 words.
std::array<uint32_t, 4> MainLvlx(const u8* base, uint32_t at) {
  std::array<uint32_t, 4> v{};
  const uint32_t end = (at & ~0xFu) + 16;
  for (uint32_t i = 0; at + i < end; ++i) v[i / 4] |= uint32_t(base[at + i]) << (24 - 8 * (i % 4));
  return v;
}

// (actor, target): the model [actor+8] is moved (vtable +20, (vector, 2)) by target minus its
// position (Model_GetPosition), built on the stack (+50, +60) and assembled with lvlx/vrlimi as the
// original does: (dx, dy, dz, dz) at +70.
void Native_Actor_SetPosition(PPCContext& ctx, u8* base) {
  const uint32_t actor = ctx.r3.u32, target = ctx.r4.u32;
  Frame f(ctx, base, 0xB0);
  if (actor == 0) return;
  const uint32_t model = Load32(base, actor + 8);
  if (model == 0) return;
  const uint32_t pos = uint32_t(Call(G(82176368), ctx, base, f.At(0x80), model));
  const double tz = LoadF32(base, target + 8), tx = LoadF32(base, target), ty = LoadF32(base, target + 4);
  const uint64_t lo = Load64(base, pos), hi = Load64(base, pos + 8);
  StoreF32(base, f.At(0x50), float(K(base, 0x82000CDC)));
  Store64(base, f.At(0x60), lo);
  Store64(base, f.At(0x68), hi);
  const double px = LoadF32(base, f.At(0x60)), py = LoadF32(base, f.At(0x64)), pz = LoadF32(base, f.At(0x68));
  StoreF32(base, f.At(0x50), float(F32(tz - pz)));
  StoreF32(base, f.At(0x60), float(F32(tx - px)));
  StoreF32(base, f.At(0x64), float(F32(ty - py)));
  const auto v63 = MainLvlx(base, f.At(0x50)), v61 = MainLvlx(base, f.At(0x64));
  auto v60 = MainLvlx(base, f.At(0x60));
  auto v62 = MainLvlx(base, f.At(0x50));
  v62[1] = v63[0];
  v60[1] = v61[0];
  v60[2] = v62[0];
  v60[3] = v62[1];
  const uint32_t to = f.At(0x70) & ~0xFu;
  for (uint32_t i = 0; i < 4; ++i) Store32(base, to + i * 4, v60[i]);
  CallVirtual(ctx, base, model, 0x20, f.At(0x70), 2);
}

// ---- Storage (round 2): every call is the original's, in its order ----------------------------
constexpr uint32_t kStorRoot = 0x825C0B08;     // "save": the content's root name
constexpr uint32_t kStorFile = 0x825C0B10;     // "save:\savegame.txt"
constexpr uint32_t kStorDlcSep = 0x82006DF0;   // what goes between a DLC root and its file name
constexpr uint32_t kIoPending = 0x3E5;         // ERROR_IO_PENDING
constexpr uint32_t kStillActive = 0x103;       // an overlapped request not finished yet
constexpr uint32_t kInvalidHandle = 0xFFFFFFFF;
constexpr uint32_t kGenericRead = 0x80000000, kGenericWrite = 0x40000000;
constexpr uint32_t kOverlappedFlags = 0x60000000;  // FILE_FLAG_OVERLAPPED | FILE_FLAG_NO_BUFFERING
constexpr uint32_t kContentDataSize = 0x134;       // XCONTENT_DATA

// The buffer size the storage code allocates for `size` bytes: whole 512-byte sectors, 512 for 0.
uint32_t StorSectors(uint32_t size) { return (((size != 0 ? size - 1 : 0) >> 9) + 1) << 9; }

// Storage_ReadFile(platform, user, save index, destination, size*, wait): opens the save content
// (XContentCreate of the index's XCONTENT_DATA, overlapped). wait = 0 leaves the read to the pump
// (+1168, +1140 busy; 1). Otherwise it waits, reads savegame.txt whole into a sector-rounded buffer,
// copies *size bytes to the destination and closes everything: 1 when the read worked or the
// content could not be opened (the overlapped result failed), 0 when the file was not there or
// the read failed.
void Native_Storage_ReadFile(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32, user = ctx.r4.u32, index = ctx.r5.u32, dest = ctx.r6.u32,
                 size_ptr = ctx.r7.u32, wait = ctx.r8.u32;
  Frame f(ctx, base, 0x90);
  if (user >= 4 || index >= Load32(base, self + 0xF74) || Load32(base, self + 0x1140) != 0) return Ret(ctx, 0);
  Store32(base, self + 0x14, user);
  const uint32_t event = uint32_t(Call(G(82181760), ctx, base, 0, 0, 0, 0));
  Store32(base, self + 0x1144, event);
  if (event == 0) return Ret(ctx, 0);
  const uint32_t ov = self + 0x114C;
  CallPure(G(82209D60), ctx, base, ov, 0, 0x1C);
  const uint32_t ev = Load32(base, self + 0x1144);
  const uint32_t data = Load32(base, self + 0xF78) + index * kContentDataSize;
  Store32(base, self + 0x1158, ev);
  if (uint32_t(Call(G(82181BD0), ctx, base, user, kStorRoot, data, 3, 0, 0, ov)) != kIoPending) {
    Call(G(82181708), ctx, base, Load32(base, self + 0x1144));
    return Ret(ctx, 0);
  }
  if (wait == 0) {
    Store32(base, self + 0x1190, dest);
    Store32(base, self + 0x1194, size_ptr);
    Store32(base, self + 0x1168, 1);
    Store32(base, self + 0x1140, 1);
    Store32(base, self + 0x118C, Load32(base, size_ptr));
    return Ret(ctx, 1);
  }
  uint32_t result = 1;
  if (uint32_t(Call(G(82181D40), ctx, base, ov, 0, 1)) == 0) {
    const uint32_t file = uint32_t(Call(G(82181F60), ctx, base, kStorFile, kGenericRead, 1, 0, 3, 0x80, 0));
    Store32(base, self + 0x1148, file);
    if (file == kInvalidHandle) {
      result = 0;
    } else {
      const uint32_t size = Load32(base, size_ptr);
      Store32(base, self + 0x118C, size);
      const uint32_t alloc = StorSectors(size);
      const uint32_t old = Load32(base, self + 0x1188);
      if (old != 0) Call(G(821E88B8), ctx, base, old);
      const uint32_t buffer = uint32_t(Call(G(821DD698), ctx, base, alloc));
      Store32(base, self + 0x1188, buffer);
      if (S32(Call(G(82181DD8), ctx, base, Load32(base, self + 0x1148), buffer, alloc, size_ptr, 0)) == 0) {
        Call(G(821E88B8), ctx, base, Load32(base, self + 0x1188));
        Store32(base, self + 0x1188, 0);
        Call(G(82181708), ctx, base, Load32(base, self + 0x1148));
        Call(G(82181BA0), ctx, base, kStorRoot, ov);
        Call(G(82181D40), ctx, base, ov, 0, 1);
        Call(G(82181708), ctx, base, Load32(base, self + 0x1144));
        return Ret(ctx, 0);
      }
      CallPure(G(8220A910), ctx, base, dest, Load32(base, self + 0x1188), Load32(base, self + 0x118C));
      Call(G(821E88B8), ctx, base, Load32(base, self + 0x1188));
      Store32(base, self + 0x1188, 0);
      Call(G(82181708), ctx, base, Load32(base, self + 0x1148));
    }
  }
  Call(G(82181BA0), ctx, base, kStorRoot, ov);
  Call(G(82181D40), ctx, base, ov, 0, 1);
  Call(G(82181708), ctx, base, Load32(base, self + 0x1144));
  Ret(ctx, result);
}

// Storage_ReadFileOpen(platform): the pump's second step of a read: once XContentCreate is done,
// opens savegame.txt overlapped and starts reading it into a new sector-rounded buffer. A read that
// finished at once is copied to the destination and the content closed (+1184 when that is
// pending; 1); a pending read sets +1180 (1). Failures close everything, clear *size (0).
void Native_Storage_ReadFileOpen(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  Frame f(ctx, base, 0x90);
  const uint32_t ov = self + 0x114C;
  if (Load32(base, self + 0x114C) == kIoPending) return Ret(ctx, 0);
  Store32(base, self + 0x1168, 0);
  const uint32_t file =
      uint32_t(Call(G(82181F60), ctx, base, kStorFile, kGenericRead, 1, 0, 3, kOverlappedFlags, 0));
  Store32(base, self + 0x1148, file);
  if (file == kInvalidHandle) {
    Store32(base, Load32(base, self + 0x1194), 0);
  } else {
    const uint32_t ov2 = self + 0x116C;
    for (uint32_t i = 0; i < 0x14; i += 4) Store32(base, ov2 + i, 0);
    const uint32_t alloc = StorSectors(Load32(base, Load32(base, self + 0x1194)));
    const uint32_t old = Load32(base, self + 0x1188);
    if (old != 0) Call(G(821E88B8), ctx, base, old);
    const uint32_t buffer = uint32_t(Call(G(821DD698), ctx, base, alloc));
    Store32(base, self + 0x1188, buffer);
    const uint32_t ok = uint32_t(Call(G(82181DD8), ctx, base, Load32(base, self + 0x1148), buffer, alloc, 0, ov2));
    const uint32_t error = uint32_t(Call(G(82181800), ctx, base));
    if (int32_t(ok) != 0) {
      Store32(base, self + 0x1180, 0);
      Call(G(82181708), ctx, base, Load32(base, self + 0x1148));
      CallPure(G(8220A910), ctx, base, Load32(base, self + 0x1190), Load32(base, self + 0x1188),
               Load32(base, self + 0x118C));
      Call(G(821E88B8), ctx, base, Load32(base, self + 0x1188));
      Store32(base, self + 0x1188, 0);
      if (uint32_t(Call(G(82181BA0), ctx, base, kStorRoot, ov)) == kIoPending) {
        Store32(base, self + 0x1184, 1);
        return Ret(ctx, 1);
      }
      Store32(base, self + 0x1184, 0);
      Call(G(82181708), ctx, base, Load32(base, self + 0x1148));
      Call(G(82181708), ctx, base, Load32(base, self + 0x1144));
      Store32(base, self + 0x1140, 0);
      return Ret(ctx, 0);
    }
    if (error == kIoPending) {
      Store32(base, self + 0x1180, 1);
      return Ret(ctx, 1);
    }
    Store32(base, Load32(base, self + 0x1194), 0);
    Call(G(821E88B8), ctx, base, Load32(base, self + 0x1188));
    Store32(base, self + 0x1188, 0);
    Store32(base, self + 0x1180, 0);
    Call(G(82181708), ctx, base, Load32(base, self + 0x1148));
  }
  Call(G(82181BA0), ctx, base, kStorRoot, ov);
  Call(G(82181D40), ctx, base, ov, 0, 1);
  Call(G(82181708), ctx, base, Load32(base, self + 0x1144));
  Store32(base, self + 0x1140, 0);
  Ret(ctx, 0);
}

// Storage_WriteFileOpen(platform): the pump's second step of a write: once XContentCreate is done,
// creates savegame.txt and starts writing the prepared buffer (+1004, +1008) overlapped. Written at
// once: closes the file and the content (+FBC when that is pending; 1). Pending: +FB8 (1). Both
// clear +FA0. Failures close the file, the content and the event, and clear +F7C (0).
void Native_Storage_WriteFileOpen(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  Frame f(ctx, base, 0x90);
  const uint32_t ov = self + 0xF84;
  if (Load32(base, self + 0xF84) == kIoPending) return Ret(ctx, 0);
  const uint32_t file =
      uint32_t(Call(G(82181F60), ctx, base, kStorFile, kGenericWrite, 0, 0, 2, kOverlappedFlags, 0));
  Store32(base, self + 0x100C, file);
  if (file == kInvalidHandle) {
    Store32(base, self + 0xF7C, 0);
    return Ret(ctx, 0);
  }
  for (uint32_t i = 0; i < 0x14; i += 4) Store32(base, self + 0xFA4 + i, 0);
  const uint32_t ok = uint32_t(Call(G(82182200), ctx, base, Load32(base, self + 0x100C), Load32(base, self + 0x1004),
                                    Load32(base, self + 0x1008), f.At(0x50), self + 0xFA4));
  const uint32_t error = uint32_t(Call(G(82181800), ctx, base));
  bool started;
  if (int32_t(ok) != 0) {
    Store32(base, self + 0xFB8, 0);
    Call(G(82181708), ctx, base, Load32(base, self + 0x100C));
    started = uint32_t(Call(G(82181BA0), ctx, base, kStorRoot, ov)) == kIoPending;
    Store32(base, self + 0xFBC, started ? 1 : 0);
  } else if (error == kIoPending) {
    Store32(base, self + 0xFB8, 1);
    started = true;
  } else {
    Call(G(82181708), ctx, base, Load32(base, self + 0x100C));
    Call(G(82181BA0), ctx, base, kStorRoot, ov);
    Call(G(82181D40), ctx, base, ov, 0, 1);
    started = false;
  }
  if (started) {
    Store32(base, self + 0xFA0, 0);
    return Ret(ctx, 1);
  }
  const uint32_t event = Load32(base, self + 0xF80);
  if (event != 0) Call(G(82181708), ctx, base, event);
  Store32(base, self + 0xF7C, 0);
  Ret(ctx, 0);
}

// Storage_SetThumbnail(platform, wait): reads the thumbnail file (+1039) and gives it to the save
// content (file name +1010, device +F44). wait != 0 does it all at once and then enumerates the
// saves again (1); wait = 0 starts an overlapped read (+FC4) into a sector-rounded buffer (+1000,
// size +FFC), and when that finished at once also starts XContentSetThumbnail (+FDC; pending: +FF8,
// a pending read: +FD8; 1). Failures close the file, free the buffer and clear +F7C (0).
void Native_Storage_SetThumbnail(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32, wait = ctx.r4.u32;
  Frame f(ctx, base, 0x1C0);
  const uint32_t data = f.At(0x60), size_at = f.At(0x50);
  const uint32_t thumb_path = self + 0x1039;
  // The content data: device id, type 1 (saved game), the save's file name.
  auto content_data = [&]() {
    CallPure(G(82209D60), ctx, base, data + 4, 0, 0x130);
    GlobalStrcpy(base, data + 0x108, self + 0x1010);
  };
  if (wait != 0) {
    content_data();
    const uint32_t device = Load32(base, self + 0xF44);
    Store32(base, data + 4, 1);
    Store32(base, data, device);
    const uint32_t file = uint32_t(Call(G(82181F60), ctx, base, thumb_path, kGenericRead, 1, 0, 3, 0, 0));
    Store32(base, self + 0xFC0, file);
    if (file == kInvalidHandle) {
      Store32(base, self + 0xF7C, 0);
      return Ret(ctx, 0);
    }
    Store32(base, size_at, uint32_t(Call(G(82182328), ctx, base, file, 0)));
    const uint32_t image = uint32_t(Call(G(821DD698), ctx, base, Load32(base, size_at)));
    if (image == 0) {
      Call(G(82181708), ctx, base, Load32(base, self + 0xFC0));
      Store32(base, self + 0xF7C, 0);
      return Ret(ctx, 0);
    }
    if (S32(Call(G(82181DD8), ctx, base, Load32(base, self + 0xFC0), image, Load32(base, size_at), size_at, 0)) == 0 ||
        uint32_t(Call(G(82181BA8), ctx, base, Load32(base, self + 0x14), data, image, Load32(base, size_at), 0)) != 0) {
      Call(G(82181708), ctx, base, Load32(base, self + 0xFC0));
      Call(G(821E88B8), ctx, base, image);
      Store32(base, self + 0xF7C, 0);
      return Ret(ctx, 0);
    }
    Call(G(82181708), ctx, base, Load32(base, self + 0xFC0));
    Call(G(821E88B8), ctx, base, image);
    Store32(base, self + 0xF7C, 0);
    Call(G(8217E4F0), ctx, base, self, Load32(base, self + 0x14), wait);
    return Ret(ctx, 1);
  }
  const uint32_t file =
      uint32_t(Call(G(82181F60), ctx, base, thumb_path, kGenericRead, 0, 0, 3, kOverlappedFlags, 0));
  Store32(base, self + 0xFC0, file);
  if (file == kInvalidHandle) {
    Store32(base, self + 0xF7C, 0);
    return Ret(ctx, 0);
  }
  const uint32_t ov = self + 0xFC4;
  for (uint32_t i = 0; i < 0x14; i += 4) Store32(base, ov + i, 0);
  const uint32_t size = uint32_t(Call(G(82182328), ctx, base, Load32(base, self + 0xFC0), 0));
  Store32(base, self + 0xFFC, size);
  const uint32_t alloc = StorSectors(size);
  const uint32_t image = uint32_t(Call(G(821DD698), ctx, base, alloc));
  Store32(base, self + 0x1000, image);
  if (image == 0) {
    Call(G(82181708), ctx, base, Load32(base, self + 0xFC0));
    Store32(base, self + 0xF7C, 0);
    return Ret(ctx, 0);
  }
  const uint32_t ok = uint32_t(Call(G(82181DD8), ctx, base, Load32(base, self + 0xFC0), image, alloc, 0, ov));
  const uint32_t error = uint32_t(Call(G(82181800), ctx, base));
  if (int32_t(ok) != 0) {
    Store32(base, self + 0xFD8, 0);
    content_data();
    const uint32_t device = Load32(base, self + 0xF44);
    const uint32_t ov_set = self + 0xFDC;
    Store32(base, data + 4, 1);
    Store32(base, data, device);
    CallPure(G(82209D60), ctx, base, ov_set, 0, 0x1C);
    if (uint32_t(Call(G(82181BA8), ctx, base, Load32(base, self + 0x14), data, Load32(base, self + 0x1000),
                      Load32(base, self + 0xFFC), ov_set)) == kIoPending) {
      Store32(base, self + 0xFF8, 1);
      return Ret(ctx, 1);
    }
  } else if (error == kIoPending) {
    Store32(base, self + 0xFD8, 1);
    return Ret(ctx, 1);
  }
  Call(G(82181708), ctx, base, Load32(base, self + 0xFC0));
  Call(G(821E88B8), ctx, base, Load32(base, self + 0x1000));
  Store32(base, self + 0x1000, 0);
  Store32(base, self + 0xF7C, 0);
  Ret(ctx, 0);
}

// Storage_SetThumbnailRead(platform): the pump's step after the thumbnail read (+FC4) finished:
// starts XContentSetThumbnail with the image (+FF8 when pending; 1), else closes the file, frees
// the image and clears +F7C (0). Still reading: 0.
void Native_Storage_SetThumbnailRead(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  Frame f(ctx, base, 0x1B0);
  if (Load32(base, self + 0xFC4) == kStillActive) return Ret(ctx, 0);
  const uint32_t data = f.At(0x50);
  Store32(base, self + 0xFD8, 0);
  CallPure(G(82209D60), ctx, base, data + 4, 0, 0x130);
  GlobalStrcpy(base, data + 0x108, self + 0x1010);
  const uint32_t device = Load32(base, self + 0xF44);
  const uint32_t ov_set = self + 0xFDC;
  Store32(base, data + 4, 1);
  Store32(base, data, device);
  CallPure(G(82209D60), ctx, base, ov_set, 0, 0x1C);
  if (uint32_t(Call(G(82181BA8), ctx, base, Load32(base, self + 0x14), data, Load32(base, self + 0x1000),
                    Load32(base, self + 0xFFC), ov_set)) == kIoPending) {
    Store32(base, self + 0xFF8, 1);
    return Ret(ctx, 1);
  }
  Call(G(82181708), ctx, base, Load32(base, self + 0xFC0));
  Call(G(821E88B8), ctx, base, Load32(base, self + 0x1000));
  Store32(base, self + 0x1000, 0);
  Store32(base, self + 0xF7C, 0);
  Ret(ctx, 0);
}

// Storage_EnumerateDlc(platform, user, max, wait): enumerates the user's DLC content (type 2) into
// the list at +11C0 (grown to `max` first). wait != 0: enumerates at once, sets the count +11C4 and
// closes the enumerator (1 when it worked). wait = 0: starts it overlapped (+1198; +11B4 pending: 1).
void Native_Storage_EnumerateDlc(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32, user = ctx.r4.u32, max = ctx.r5.u32, wait = ctx.r6.u32;
  Frame f(ctx, base, 0x90);
  if (max > Load32(base, self + 0x11C0)) Call(G(8217F1E8), ctx, base, self, max);
  const uint32_t handle_at = self + 0x11B8, size_at = self + 0x11BC;
  if (uint32_t(Call(G(82181BB8), ctx, base, user, 0, 2, 0, max, size_at, handle_at)) != 0) return Ret(ctx, 0);
  uint32_t result = 0;
  if (wait != 0) {
    if (uint32_t(Call(G(82181C10), ctx, base, Load32(base, handle_at), Load32(base, self + 0x11C8),
                      Load32(base, size_at), f.At(0x50), 0)) == 0) {
      Store32(base, self + 0x11C4, Load32(base, f.At(0x50)));
      result = 1;
    } else {
      Store32(base, self + 0x11C4, 0);
    }
  } else {
    const uint32_t ov = self + 0x1198;
    for (uint32_t i = 0; i < 0x1C; i += 4) Store32(base, ov + i, 0);
    if (uint32_t(Call(G(82181C10), ctx, base, Load32(base, handle_at), Load32(base, self + 0x11C8),
                      Load32(base, size_at), 0, ov)) == kIoPending) {
      Store32(base, self + 0x11B4, 1);
      return Ret(ctx, 1);
    }
    Store32(base, self + 0x11C4, 0);
  }
  Call(G(82181708), ctx, base, Load32(base, handle_at));
  Ret(ctx, result);
}

// Storage_ReadDlcFileOpen(platform): the pump's second step of a DLC file read: once the content
// (the list entry +120C, overlapped +11D0) is open, opens "<root><sep><file +1210>" and starts
// reading it into a sector-rounded buffer (+1310). Read at once: copied to the destination (+1318,
// +1314 bytes), the content closed (+1208 when that is pending: 1, else 0). Pending: +1204 (1). The
// file not there: the content closed and waited for (0).
void Native_Storage_ReadDlcFileOpen(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  Frame f(ctx, base, 0x180);
  const uint32_t ov = self + 0x11D0;
  if (Load32(base, self + 0x11D0) == kIoPending) return Ret(ctx, 0);
  auto root = [&]() { return Load32(base, self + 0x11C8) + Load32(base, self + 0x120C) * kContentDataSize + 0x108; };
  const uint32_t path = f.At(0x50);
  Store32(base, self + 0x11EC, 0);
  GlobalStrcpy(base, path, root());
  GlobalStrcat(base, path, kStorDlcSep);
  GlobalStrcat(base, path, self + 0x1210);
  const uint32_t file = uint32_t(Call(G(82181F60), ctx, base, path, kGenericRead, 1, 0, 3, kOverlappedFlags, 0));
  Store32(base, self + 0x11CC, file);
  if (file == kInvalidHandle) {
    Call(G(82181BA0), ctx, base, root(), ov);
    Call(G(82181D40), ctx, base, ov, 0, 1);
    return Ret(ctx, 0);
  }
  const uint32_t alloc = StorSectors(Load32(base, Load32(base, self + 0x131C)));
  const uint32_t old = Load32(base, self + 0x1310);
  if (old != 0) Call(G(821E88B8), ctx, base, old);
  Store32(base, self + 0x1310, uint32_t(Call(G(821DD698), ctx, base, alloc)));
  const uint32_t ov2 = self + 0x11F0;
  for (uint32_t i = 0; i < 0x14; i += 4) Store32(base, ov2 + i, 0);
  const uint32_t ok = uint32_t(
      Call(G(82181DD8), ctx, base, Load32(base, self + 0x11CC), Load32(base, self + 0x1310), alloc, 0, ov2));
  Call(G(82181800), ctx, base);
  if (int32_t(ok) == 0) {
    Store32(base, self + 0x1204, 1);
    return Ret(ctx, 1);
  }
  Call(G(82181708), ctx, base, Load32(base, self + 0x11CC));
  CallPure(G(8220A910), ctx, base, Load32(base, self + 0x1318), Load32(base, self + 0x1310),
           Load32(base, self + 0x1314));
  Call(G(821E88B8), ctx, base, Load32(base, self + 0x1310));
  Store32(base, self + 0x1310, 0);
  if (uint32_t(Call(G(82181BA0), ctx, base, root(), ov)) != kIoPending) return Ret(ctx, 0);
  Store32(base, self + 0x1208, 1);
  Ret(ctx, 1);
}

// Platform_UpdateSignin(platform): the four users' sign-in states (+3C: 0 none, 1 local, 2 Live;
// another answer keeps the old state), the count of signed-in users (+38) and their gamer names
// (+4C, 0x80 bytes each; empty when not signed in).
void Native_Platform_UpdateSignin(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  Frame f(ctx, base, 0x80);
  Store32(base, self + 0x38, 0);
  for (uint32_t user = 0; user < 4; ++user) {
    const uint32_t state_at = self + 0x3C + user * 4, name = self + 0x4C + user * 0x80;
    const int32_t state = S32(Call(G(82181D38), ctx, base, user));
    if (state == 0) {
      Store32(base, state_at, 0);
      Store8(base, name, 0);
      continue;
    }
    if (state == 1 || state == 2) {
      Store32(base, state_at, uint32_t(state));
      Store32(base, self + 0x38, Load32(base, self + 0x38) + 1);
    }
    const int32_t now = LoadS32(base, state_at);
    if (now == 1 || now == 2)
      Call(G(82181D30), ctx, base, user, name, 0x80);
    else
      Store8(base, name, 0);
  }
}

// Platform_AwardAchievement(platform, user, achievement, wait, queue, slot): writes an achievement
// (XUserWriteAchievements) through the queue at +288 (+284 entries of 0x38: user, achievement, ...,
// +8 overlapped, +24.., +28 {user, id}, +30 creator check pending, +34 is-creator). The save in use
// (+113C) must be the user's own (XContentGetCreator). wait != 0: done at once in a free entry,
// which is freed again (1 when written). queue != 0: a new achievement goes in a free entry and is
// started overlapped (+278 busy; 1). Else entry `slot` is (re)started. 0 when nothing was started.
void Native_Platform_AwardAchievement(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32, user = ctx.r4.u32, id = ctx.r5.u32, wait = ctx.r6.u32, queue = ctx.r7.u32,
                 slot = ctx.r8.u32;
  Frame f(ctx, base, 0x90);
  const uint32_t is_creator = f.At(0x50);
  Store32(base, is_creator, 0);
  auto entry = [&](uint32_t offset) { return Load32(base, self + 0x288) + offset; };
  auto save_valid = [&](uint32_t& save) {
    save = Load32(base, self + 0x113C);
    return save != 0xFFFFFFFF && save < Load32(base, self + 0xF74);
  };
  auto save_data = [&](uint32_t save) { return Load32(base, self + 0xF78) + save * kContentDataSize; };
  // The first entry whose +4 is -1, or -1.
  auto free_entry = [&]() -> uint32_t {
    if (Load32(base, self + 0x284) == 0) return 0xFFFFFFFF;
    uint32_t at = Load32(base, self + 0x288) + 4;
    for (uint32_t i = 0;; ++i, at += 0x38) {
      if (Load32(base, at) == 0xFFFFFFFF) return i;
      if (i + 1 >= Load32(base, self + 0x284)) return 0xFFFFFFFF;
    }
  };
  auto release = [&](uint32_t e) {
    Store32(base, entry(e), 0xFFFFFFFF);
    Store32(base, entry(e) + 4, 0xFFFFFFFF);
  };
  // Starts the write of entry offset e (overlapped +8): +24 = 0, +28 {user, id}.
  auto start = [&](uint32_t e) {
    Store32(base, entry(e) + 0x24, 0);
    Store32(base, entry(e) + 0x28, user);
    Store32(base, entry(e) + 0x2C, id);
    if (uint32_t(Call(G(82181C28), ctx, base, 1, entry(e) + 0x28, entry(e) + 8)) != kIoPending) return Ret(ctx, 0);
    Store32(base, entry(e) + 0x30, 0);
    Store32(base, self + 0x278, 1);
    Ret(ctx, 1);
  };
  uint32_t save;
  if (wait != 0) {
    const uint32_t i = free_entry();
    if (i == 0xFFFFFFFF) return Ret(ctx, 0);
    const uint32_t e = i * 0x38;
    Store32(base, entry(e), user);
    Store32(base, entry(e) + 4, id);
    if (save_valid(save)) {
      Call(G(82181BB0), ctx, base, user, save_data(save), is_creator, 0, 0);
      if (Load32(base, is_creator) == 0) {
        release(e);
        return Ret(ctx, 0);
      }
    }
    Store32(base, entry(e) + 0x28, user);
    Store32(base, entry(e) + 0x2C, id);
    const uint32_t r = uint32_t(Call(G(82181C28), ctx, base, 1, entry(e) + 0x28, 0));
    release(e);
    return Ret(ctx, r == 0 ? 1 : 0);
  }
  if (queue == 0) {
    if (slot >= Load32(base, self + 0x284)) return Ret(ctx, 0);
    const uint32_t e = slot * 0x38;
    CallPure(G(82209D60), ctx, base, entry(e) + 8, 0, 0x1C);
    return start(e);
  }
  if (S32(Call(G(8217F828), ctx, base, self, user, id)) == 0 || user > 3) return Ret(ctx, 0);
  const uint32_t i = free_entry();
  if (i == 0xFFFFFFFF) return Ret(ctx, 0);
  const uint32_t e = i * 0x38;
  Store32(base, entry(e), user);
  Store32(base, entry(e) + 4, id);
  CallPure(G(82209D60), ctx, base, entry(e) + 8, 0, 0x1C);
  if (entry(e) + 8 == 0) return Ret(ctx, 0);
  if (!save_valid(save)) return start(e);
  if (uint32_t(Call(G(82181BB0), ctx, base, user, save_data(save), entry(e) + 0x34, 0, entry(e) + 8)) != kIoPending) {
    release(e);
    return Ret(ctx, 0);
  }
  Store32(base, entry(e) + 0x30, 1);
  Store32(base, self + 0x278, 1);
  Ret(ctx, 1);
}

// Platform_UpdateAchievements(platform): the achievement queue's pump. For each used entry (+4 not
// -1) whose request (+8) is done: a finished creator check (+30) restarts the write when the user
// made the save (+34) and else frees the entry's +4; a finished write frees the entry and closes its
// event (+24). +278 is cleared when nothing is pending any more. 1.
void Native_Platform_UpdateAchievements(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  Frame f(ctx, base, 0x90);
  bool idle = true;
  if (Load32(base, self + 0x284) != 0) {
    uint32_t i = 0, off = 0;
    do {
      const uint32_t e = Load32(base, self + 0x288) + off;
      if (LoadS32(base, e + 4) != -1) {
        if (Load32(base, e + 8) == kIoPending) {
          idle = false;
        } else if (Load32(base, e + 0x30) != 0) {
          if (Load32(base, e + 0x34) != 0) {
            Store32(base, e + 0x30, 0);
            const uint32_t now = Load32(base, self + 0x288) + off;
            Call(G(8217F878), ctx, base, self, Load32(base, now), Load32(base, now + 4), 0, 0, i);
          } else {
            Store32(base, e + 4, 0xFFFFFFFF);
            Store32(base, Load32(base, self + 0x288) + off + 0x30, 0);
          }
        } else {
          Store32(base, e, 0xFFFFFFFF);
          Store32(base, Load32(base, self + 0x288) + off + 4, 0xFFFFFFFF);
          const uint32_t event = Load32(base, Load32(base, self + 0x288) + off + 0x24);
          if (event != 0) Call(G(82181708), ctx, base, event);
        }
      }
      ++i;
      off += 0x38;
    } while (i < Load32(base, self + 0x284));
  }
  if (idle) Store32(base, self + 0x278, 0);
  Ret(ctx, 1);
}

// Platform_SetAchievementQueueSize(platform, count): reallocates the details buffer (+280,
// count * 0x1F4) and the queue (+288, count entries of 0x38, all free: +0 and +4 -1, +30 and +34
// 0); 0 for a count of 0 (which is still stored in +284).
void Native_Platform_SetAchievementQueueSize(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32, count = ctx.r4.u32;
  Frame f(ctx, base, 0x70);
  Store32(base, self + 0x284, count);
  if (count == 0) return Ret(ctx, 0);
  uint32_t old = Load32(base, self + 0x280);
  if (old != 0) Call(G(821E88B8), ctx, base, old);
  Store32(base, self + 0x280, uint32_t(Call(G(821DD698), ctx, base, Load32(base, self + 0x284) * 0x1F4)));
  old = Load32(base, self + 0x288);
  if (old != 0) Call(G(821E88B8), ctx, base, old);
  const uint32_t n = Load32(base, self + 0x284);
  const uint32_t queue = uint32_t(Call(G(821DD698), ctx, base, n > 0x04924924 ? 0xFFFFFFFFu : n * 0x38));
  Store32(base, self + 0x288, queue);
  if (n != 0) {
    uint32_t i = 0, off = 0;
    do {
      Store32(base, Load32(base, self + 0x288) + off, 0xFFFFFFFF);
      Store32(base, Load32(base, self + 0x288) + off + 4, 0xFFFFFFFF);
      Store32(base, Load32(base, self + 0x288) + off + 0x30, 0);
      Store32(base, Load32(base, self + 0x288) + off + 0x34, 0);
      ++i;
      off += 0x38;
    } while (i < Load32(base, self + 0x284));
  }
  Ret(ctx, 1);
}

constexpr uint32_t kProfileSettingIds = 0x82006D88;  // the 26 setting ids
constexpr uint32_t kProfileDefaultDouble = 0x82002C48;
constexpr uint32_t kProfileDefaultFloat = 0x82000CDC;

// The read profile settings (results +720: {count, settings*}) copied into the platform's 26
// settings: source, user and id, then by the id's type (top 4 bits): 1 int32, 2 int64, 3 double,
// 5 float (defaults when the source is 0), 4 a string into the setting's buffer (+24, length +20
// at most), 6 binary data into the buffer (+20 its size; 1000 and an empty buffer when none).
void ProfileCopyResults(PPCContext& ctx, u8* base, uint32_t self) {
  for (uint32_t i = 0; i < 26; ++i) {
    const uint32_t dst = self + kProfileSettings + i * 0x28, value = dst + 0x20, buffer_at = dst + 0x24;
    const uint32_t src = Load32(base, Load32(base, self + 0x720) + 4) + i * 0x28;
    Store64(base, dst + 8, Load64(base, src + 8));
    Store32(base, dst, Load32(base, src));
    const uint32_t id = Load32(base, kProfileSettingIds + i * 4);
    Store32(base, dst + 0x10, id);
    const bool have = Load32(base, src) != 0;
    switch (int32_t(id >> 28)) {
      case 1:
        Store32(base, value, have ? Load32(base, src + 0x20) : 0);
        break;
      case 2:
        Store64(base, value, have ? Load64(base, src + 0x20) : 0);
        break;
      case 3:
        Store64(base, value, have ? Load64(base, src + 0x20) : Load64(base, kProfileDefaultDouble));
        break;
      case 4: {
        const uint32_t room = Load32(base, value), n = Load32(base, src + 0x20);
        CallPure(G(8220A7E0), ctx, base, Load32(base, buffer_at), Load32(base, src + 0x24), room < n ? room : n);
        const uint32_t room2 = Load32(base, value), n2 = Load32(base, src + 0x20);
        Store16(base, Load32(base, buffer_at) + (room2 < n2 ? room2 : n2) * 2, 0);
        break;
      }
      case 5:
        Store32(base, value, have ? Load32(base, src + 0x20) : Load32(base, kProfileDefaultFloat));
        break;
      case 6:
        if (Load32(base, src + 0x24) != 0) {
          CallPure(G(8220A910), ctx, base, Load32(base, buffer_at), Load32(base, src + 0x24), Load32(base, src + 0x20));
          Store32(base, value, Load32(base, src + 0x20));
        } else {
          Store32(base, Load32(base, buffer_at), 0);
          Store32(base, value, 0x3E8);
        }
        break;
      default:
        break;
    }
  }
}

// Platform_ReadProfileSettings(platform, user, wait): reads the 26 settings (XUserReadProfileSettings
// into the results buffer +720, its size +304). wait != 0 reads at once and copies them in (1, or
// 0 on an error); wait = 0 starts it overlapped (+2CC; +724 pending: 1, or 0 on an error).
void Native_Platform_ReadProfileSettings(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32, user = ctx.r4.u32, wait = ctx.r5.u32;
  Frame f(ctx, base, 0xB0);
  if (wait != 0) {
    if (uint32_t(Call(G(821DD760), ctx, base, 0, user, 26, kProfileSettingIds, self + 0x304,
                      Load32(base, self + 0x720), 0)) != 0)
      return Ret(ctx, 0);
    ProfileCopyResults(ctx, base, self);
    return Ret(ctx, 1);
  }
  const uint32_t ov = self + 0x2CC;
  CallPure(G(82209D60), ctx, base, ov, 0, 0x1C);
  const uint32_t r = uint32_t(
      Call(G(821DD760), ctx, base, 0, user, 26, kProfileSettingIds, self + 0x304, Load32(base, self + 0x720), ov));
  if (r != 0 && r != kIoPending) return Ret(ctx, 0);
  Store32(base, self + 0x724, 1);
  Ret(ctx, 1);
}

// Platform_PollProfileSettings(platform): once the overlapped read (+2CC) is done without an
// error, copies the settings in and clears +724 (1); else 0.
void Native_Platform_PollProfileSettings(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  Frame f(ctx, base, 0xB0);
  const uint32_t ov = self + 0x2CC;
  if (Load32(base, ov) == kIoPending) return Ret(ctx, 0);
  if (uint32_t(Call(G(82182390), ctx, base, ov)) != 0) return Ret(ctx, 0);
  ProfileCopyResults(ctx, base, self);
  Store32(base, self + 0x724, 0);
  Ret(ctx, 1);
}

// Platform_WriteProfileSetting(platform, user, setting, type, value*, -, -, wait): stores a value
// into one of the game's writable settings (14, 21, 23, 24 or 25; +308 points at it) by its type
// (1 int32, 2 int64, 3 double, 4 up to 4 characters, 5 float, 6 four bytes of binary data or, for
// none, an empty buffer of size 1000) and writes it: at once (1 when it worked) or overlapped
// (+2E8; +728 pending: 1). 0 while a profile read is pending or for another setting.
void Native_Platform_WriteProfileSetting(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32, user = ctx.r4.u32, index = ctx.r5.u32, value = ctx.r7.u32, wait = ctx.r9.u32;
  const int32_t type = S32(ctx.r6.u64);
  Frame f(ctx, base, 0x80);
  if (LoadS32(base, self + 0x724) != 0) return Ret(ctx, 0);
  if (index != 0xE && index != 0x15 && index != 0x17 && index != 0x18 && index != 0x19) return Ret(ctx, 0);
  const uint32_t s = self + kProfileSettings + index * 0x28;
  Store32(base, self + 0x308, s);
  switch (type) {
    case 1:
      Store32(base, s + 0x20, Load32(base, value));
      break;
    case 2:
    case 3:
      Store64(base, s + 0x20, Load64(base, value));
      break;
    case 4: {
      uint32_t n = Load32(base, s + 0x20);
      if (n >= 4) n = 4;
      CallPure(G(8220A7E0), ctx, base, Load32(base, s + 0x24), value, n);
      Store16(base, Load32(base, Load32(base, self + 0x308) + 0x24) + n * 2, 0);
      break;
    }
    case 5:
      Store32(base, s + 0x20, Load32(base, value));
      break;
    case 6: {
      const uint32_t buffer = Load32(base, s + 0x24);
      uint32_t size;
      if (value != 0) {
        for (uint32_t i = 0; i < 4; ++i) Store8(base, buffer + i, Load8(base, value + i));
        size = 4;
      } else {
        Store32(base, buffer, 0);
        size = 0x3E8;
      }
      Store32(base, Load32(base, self + 0x308) + 0x20, size);
      break;
    }
    default:
      break;
  }
  if (wait != 0)
    return Ret(ctx, uint32_t(Call(G(821DD7C8), ctx, base, user, 1, Load32(base, self + 0x308), 0)) == 0 ? 1 : 0);
  const uint32_t ov = self + 0x2E8;
  for (uint32_t i = 0; i < 0x1C; i += 4) Store32(base, ov + i, 0);
  const uint32_t r = uint32_t(Call(G(821DD7C8), ctx, base, user, 1, Load32(base, self + 0x308), ov));
  if (r != 0 && r != kIoPending) return Ret(ctx, 0);
  Store32(base, self + 0x728, 1);
  Ret(ctx, 1);
}

// Platform_Init(platform): 0 when the XUI canvas registration fails. Else creates the notification
// listener (+0; 0 when it failed), reads the pads and the sign-in states, clears the storage, DLC,
// achievement and profile state (+113C the save in use = -1), asks for the profile results' size
// (+304), allocates the results buffer (+720) and each setting's buffer (+24: 0x200 bytes and
// size 0x100 for the first 23, 0x3E8 zeroed bytes and size 0x3E8 for the others). 1.
void Native_Platform_Init(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  Frame f(ctx, base, 0x70);
  if (S32(Call(G(821DD898), ctx, base)) < 0) return Ret(ctx, 0);
  const uint32_t listener = uint32_t(Call(G(821823B8), ctx, base, 0x2B));
  Store32(base, self, listener);
  if (listener == 0 || listener == 0xFFFFFFFF) Store32(base, self, 0);
  Call(G(8217E170), ctx, base, self);
  Store32(base, self + 0x2C, 0);
  Store32(base, self + 0x30, 1);
  Store32(base, self + 0x34, 0);
  Store32(base, self + 0x24C, 0);
  Call(G(8217F700), ctx, base, self);
  for (const uint32_t at : {0x11C0u, 0x11C4u, 0x11C8u, 0x11B4u, 0x11ECu, 0x1204u, 0x1208u, 0x1314u, 0x1310u, 0xF24u,
                            0xF7Cu, 0x4u, 0x8u, 0xCu, 0x10u, 0x14u, 0xF44u, 0xF78u, 0xF48u, 0xF6Cu, 0xFA0u, 0xFBCu,
                            0xFB8u, 0x1004u, 0x1008u})
    Store32(base, self + at, 0);
  Store8(base, self + 0x1010, 0);
  Store8(base, self + 0x1039, 0);
  for (const uint32_t at : {0xFF8u, 0xFD8u, 0xF70u, 0xF74u}) Store32(base, self + at, 0);
  Store32(base, self + 0x113C, 0xFFFFFFFF);
  for (const uint32_t at : {0x1140u, 0x1168u, 0x1180u, 0x1184u, 0x118Cu, 0x1188u, 0x26Cu, 0xEFCu, 0xF20u, 0xF1Cu,
                            0xF18u, 0xF10u, 0xF14u, 0x280u, 0x28Cu, 0x278u, 0x27Cu, 0x284u, 0x724u, 0x728u, 0x304u,
                            0x720u})
    Store32(base, self + at, 0);
  Call(G(821DD760), ctx, base, 0, 0, 26, kProfileSettingIds, self + 0x304, 0, 0);
  const uint32_t size = Load32(base, self + 0x304);
  if (size == 0) return Ret(ctx, 1);
  Store32(base, self + 0x720, uint32_t(Call(G(821DD698), ctx, base, size)));
  for (uint32_t i = 0; i < 26; ++i) {
    const uint32_t value = self + kProfileSettings + i * 0x28 + 0x20;
    if (i < 0x17) {
      Store32(base, value + 4, uint32_t(Call(G(821DD698), ctx, base, 0x200)));
      Store32(base, value, 0x100);
    } else {
      const uint32_t buffer = uint32_t(Call(G(821DD698), ctx, base, 0x3E8));
      Store32(base, value + 4, buffer);
      Store32(base, value, 0x3E8);
      CallPure(G(82209D60), ctx, base, buffer, 0, 0x3E8);
    }
  }
  Ret(ctx, 1);
}

// Platform_Shutdown(platform): frees the save list (+F78), the DLC list (+11C8, count +11C0 = 0),
// the achievement queue (+288) and details (+280), releases the two textures (+F10, +F14) and,
// when the profile results buffer (+720) is there, frees it (+304 = 0) and every setting's
// buffer. 1.
void Native_Platform_Shutdown(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  Frame f(ctx, base, 0x80);
  uint32_t p = Load32(base, self + 0xF78);
  if (p != 0) {
    Call(G(821E88B8), ctx, base, p);
    Store32(base, self + 0xF78, 0);
  }
  p = Load32(base, self + 0x11C8);
  Store32(base, self + 0x11C0, 0);
  if (p != 0) {
    Call(G(821E88B8), ctx, base, p);
    Store32(base, self + 0x11C8, 0);
  }
  for (const uint32_t at : {0x288u, 0x280u}) {
    p = Load32(base, self + at);
    if (p != 0) {
      Call(G(821E88B8), ctx, base, p);
      Store32(base, self + at, 0);
    }
  }
  for (uint32_t at = self + 0xF10; at != self + 0xF18; at += 4) {
    p = Load32(base, at);
    if (p != 0) {
      Call(G(82194B68), ctx, base, p);
      Store32(base, at, 0);
    }
  }
  p = Load32(base, self + 0x720);
  if (p != 0) {
    Call(G(821E88B8), ctx, base, p);
    Store32(base, self + 0x720, 0);
    Store32(base, self + 0x304, 0);
    for (uint32_t i = 0; i < 26; ++i) Call(G(821E88B8), ctx, base, Load32(base, self + 0x334 + i * 0x28));
  }
  Ret(ctx, 1);
}

// Storage_WriteFile(platform, user, file name, display name (wide), data, size, thumbnail path,
// wait): writes the save. 2 no storage device chosen (+F44), 5 no file name, 4 a write already
// busy (+F7C). Builds the content data (device, type 1, the names), keeps the data (+1004), the
// sector-rounded size (+1008), the user (+14), the file name (+1010) and the thumbnail path
// (+1039). wait != 0: creates the content and writes savegame.txt at once, then sets the thumbnail
// (or enumerates the saves again and clears +F7C; 1). XContentCreate failing: 3 for 0x70 (out of
// space), 2 for 0x651 (no device), else 5. The file not created or written: the content is closed
// and, unless the error was 0x456, deleted (3; 0x456: 2). wait = 0: starts XContentCreate
// overlapped (+F84; +FA0 pending: 6), else 5.
void Native_Storage_WriteFile(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32, user = ctx.r4.u32, name = ctx.r5.u32, display = ctx.r6.u32, data = ctx.r7.u32,
                 size = ctx.r8.u32, thumb = ctx.r9.u32, wait = ctx.r10.u32;
  Frame f(ctx, base, 0x1F0);
  if (Load32(base, self + 0xF44) == 0) return Ret(ctx, 2);
  if (name == 0) return Ret(ctx, 5);
  if (LoadS32(base, self + 0xF7C) != 0) return Ret(ctx, 4);
  const uint32_t content = f.At(0x60);
  Store32(base, self + 0xF7C, 1);
  Store32(base, content, 0);
  CallPure(G(82209D60), ctx, base, content + 4, 0, 0x130);
  GlobalStrcpy(base, content + 0x108, name);
  Call(G(821823C0), ctx, base, content + 8, display);
  const uint32_t device = Load32(base, self + 0xF44);
  Store32(base, content + 4, 1);
  Store32(base, content, device);
  Store32(base, self + 0x1004, data);
  Store32(base, self + 0x14, user);
  Store32(base, self + 0x1008, StorSectors(size));
  GlobalStrcpy(base, self + 0x1010, name);
  if (thumb != 0)
    GlobalStrcpy(base, self + 0x1039, thumb);
  else
    Store8(base, self + 0x1039, 0);
  if (S32(wait) == 0) {
    const uint32_t ov = self + 0xF84;
    Store32(base, self + 0xF80, 0);
    CallPure(G(82209D60), ctx, base, ov, 0, 0x1C);
    if (uint32_t(Call(G(82181BD0), ctx, base, user, kStorRoot, content, 2, 0, 0, ov)) == kIoPending) {
      Store32(base, self + 0xFA0, 1);
      return Ret(ctx, 6);
    }
    const uint32_t event = Load32(base, self + 0xF80);
    Store32(base, self + 0xF7C, 0);
    if (event != 0) Call(G(82181708), ctx, base, event);
    return Ret(ctx, 5);
  }
  const uint32_t created = uint32_t(Call(G(82181BD0), ctx, base, user, kStorRoot, content, 2, 0, 0, 0));
  if (created != 0) {
    Store32(base, self + 0xF7C, 0);
    if (created == 0x70) return Ret(ctx, 3);
    return Ret(ctx, created == 0x651 ? 2 : 5);
  }
  const uint32_t file = uint32_t(Call(G(82181F60), ctx, base, kStorFile, kGenericWrite, 0, 0, 2, 0x80, 0));
  uint32_t error;
  if (file == kInvalidHandle) {
    error = uint32_t(Call(G(82181800), ctx, base));
    Call(G(82181BA0), ctx, base, kStorRoot, 0);
  } else {
    if (S32(Call(G(82182200), ctx, base, file, data, Load32(base, self + 0x1008), f.At(0x50), 0)) != 0) {
      Call(G(82181708), ctx, base, file);
      Call(G(82181BA0), ctx, base, kStorRoot, 0);
      if (thumb != 0) {
        Call(G(8217EE08), ctx, base, self, 1);
      } else {
        Store32(base, self + 0xF7C, 0);
        Call(G(8217E4F0), ctx, base, self, user, 1);
      }
      return Ret(ctx, 1);
    }
    error = uint32_t(Call(G(82181800), ctx, base));
    Call(G(82181708), ctx, base, file);
    Call(G(82181BA0), ctx, base, kStorRoot, 0);
  }
  Store32(base, self + 0xF7C, 0);
  if (error == 0x456) return Ret(ctx, 2);
  Call(G(82181B98), ctx, base, user, content, 0);
  Ret(ctx, 3);
}

// ---- Movies and sound (round 2) ------------------------------------------------------------------
constexpr uint32_t kMovieScreen = 0x825E2840;     // the screen settings: +24 a directory, +44.. a rectangle
constexpr uint32_t kGameRootObject = 0x825E2484;  // +4 the game's root path
constexpr uint32_t kSoundManager = 0x825E2834;
constexpr uint32_t kResMgr = 0x825E89E0;          // AppResMgr (vtable 82000D58)
constexpr uint32_t kMediaRes = 0x82006CE0;         // "game:\360Resource\"
constexpr uint32_t kFormat3s = 0x82006974;        // "%s%s%s"
constexpr int32_t kEFail = int32_t(0x80004005);

// After a movie opened: its subtitles, the screen rectangle (four words of [825E2840]+44) into
// media +8.., and the player stopped at that rectangle. 1.
void MediaMovieOpened(PPCContext& ctx, u8* base, uint32_t media, uint32_t subtitle) {
  Call(G(8217C9D0), ctx, base, media, subtitle);
  const uint32_t screen = Load32(base, kMovieScreen);
  for (uint32_t i = 0; i < 0x10; i += 4) Store32(base, media + 8 + i, Load32(base, screen + 0x44 + i));
  Call(G(82206C88), ctx, base, Load32(base, media), screen + 0x44);
  Ret(ctx, 1);
}

// Sf3Media_LoadMovie(media, name): opens "game:\360Resource\MOVIE\<name>.wmv" in the player (+0);
// 0 without a player or when that fails (E_FAIL), else 1 (MediaMovieOpened, subtitles <name>).
void Native_Sf3Media_LoadMovie(PPCContext& ctx, u8* base) {
  const uint32_t media = ctx.r3.u32, name = ctx.r4.u32;
  Frame f(ctx, base, 0x170);
  if (Load32(base, media) == 0) return Ret(ctx, 0);
  const uint32_t path = f.At(0x50);
  CallPure(G(82209E00), ctx, base, path, 0x82006CC0, kMediaRes, 0x82006CF4, name, 0x82006CFC);  // "%s%s%s%s"
  if (S32(Call(G(822082F8), ctx, base, Load32(base, media), path)) == kEFail) return Ret(ctx, 0);
  MediaMovieOpened(ctx, base, media, name);
}

// Sf3Media_LoadMovieNumbered(media, number): the same for "MOVIE\<number>.wmv", subtitles named
// by the number (format 820017BC).
void Native_Sf3Media_LoadMovieNumbered(PPCContext& ctx, u8* base) {
  const uint32_t media = ctx.r3.u32, number = ctx.r4.u32;
  Frame f(ctx, base, 0x270);
  if (Load32(base, media) == 0) return Ret(ctx, 0);
  const uint32_t path = f.At(0x50), subtitle = f.At(0x150);
  CallPure(G(82209E00), ctx, base, path, 0x82006D04, kMediaRes, 0x82006CF4, number, 0x82006CFC);  // "%s%s%d%s"
  if (S32(Call(G(822082F8), ctx, base, Load32(base, media), path)) == kEFail) return Ret(ctx, 0);
  CallPure(G(82209E00), ctx, base, subtitle, 0x820017BC, number);
  MediaMovieOpened(ctx, base, media, subtitle);
}

// operator new(size), then the constructor on it (0 when out of memory).
uint32_t NewConstructed(PPCContext& ctx, u8* base, uint32_t size, GuestRef constructor) {
  const uint32_t memory = uint32_t(Call(G(821DD698), ctx, base, size));
  return memory != 0 ? uint32_t(Call(constructor, ctx, base, memory)) : 0;
}

// Sf3Audio_LoadVoiceBank(manager): the sound manager's constructor (it becomes [825E2834]). After
// Sf3Audio_Initialize: the BGM player (+0), 16 voices (+4), 100 wave slots (+50), the 16 MB wave
// buffer (+1E0, use +1E4, mark +1E8), flags +1EC/+1ED, the three volumes (+1F0..+1F8 = the float
// at 82000CEC), the voice bank (+44, MEDIA\VOICE\VoiceBank.xwb) and its two voices (+48).
// Returns the last HRESULT (a failure of Initialize or of opening the bank ends it there).
void Native_Sf3Audio_LoadVoiceBank(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  Frame f(ctx, base, 0x180);
  Store32(base, kSoundManager, self);
  uint64_t r = Call(G(82206DE0), ctx, base, self);
  if (S32(r) < 0) return Ret(ctx, uint32_t(r));
  Store32(base, self, NewConstructed(ctx, base, 8, G(82206E60)));
  for (uint32_t i = 0; i < 16; ++i) Store32(base, self + 4 + i * 4, NewConstructed(ctx, base, 0x10C, G(822074C0)));
  for (uint32_t i = 0; i < 100; ++i)
    Store32(base, self + 0x50 + i * 4, NewConstructed(ctx, base, 0x218, G(82207FF8)));
  Store32(base, self + 0x1E0, uint32_t(Call(G(821818C0), ctx, base, 0x1000000, -1, 0, 4)));
  Store32(base, self + 0x1E4, 0);
  Store32(base, self + 0x1E8, 0);
  Store8(base, self + 0x1EC, 1);
  Store8(base, self + 0x1ED, 1);
  const uint32_t volume = Load32(base, 0x82000CEC);
  Store32(base, self + 0x1F0, volume);
  Store8(base, self + 0x1EE, 0);
  Store32(base, self + 0x1F4, volume);
  Store32(base, self + 0x1F8, volume);
  const uint32_t path = f.At(0x50);
  CallPure(G(82209E00), ctx, base, path, kFormat3s, kMediaRes, 0x82006D10, 0x82006D20);
  const uint32_t bank = NewConstructed(ctx, base, 0xE8, G(82208F78));
  Store32(base, self + 0x44, bank);
  r = Call(G(822096B8), ctx, base, bank, path);
  if (S32(r) < 0) return Ret(ctx, uint32_t(r));
  for (uint32_t i = 0; i < 2; ++i) r = Call(G(822089D8), ctx, base, Load32(base, self + 0x44), 0, self + 0x48 + i * 4);
  Store8(base, self + 0x1EE, 1);
  Store8(base, self + 0x208, 0);
  Store8(base, self + 0x219, 0);
  Ret(ctx, uint32_t(r));
}

// Loads the wave slots that have a name (+1B4) and whose temporary flag (+1B0) is `temporary`
// from MEDIA\SFX\<name>.wav (AppResMgr_ReadFile under game:\360Resource\) into the wave buffer
// (+1E0, use +1E4) while it fits in 16 MB (else, or when the file is missing, the slot is reset);
// then the resource root goes back to "<game root><screen dir>". `heap`: the GetProcessHeap calls
// of the permanent loader.
void SfxLoadSlots(PPCContext& ctx, u8* base, uint32_t self, bool temporary, bool heap) {
  Frame f(ctx, base, 0x2A0);
  const uint32_t path = f.At(0x60), size_at = f.At(0x50), root = f.At(0x160);
  if (heap) Call(G(821815B8), ctx, base);
  CallVirtual(ctx, base, Load32(base, kResMgr), 4, kMediaRes);
  for (uint32_t i = 0; i < 100; ++i) {
    const uint32_t slot_at = self + 0x50 + i * 4;
    const uint32_t wave = Load32(base, slot_at);
    if (LoadS32(base, wave + 0x1B4) == 0 || (LoadS32(base, wave + 0x1B0) != 0) != temporary) continue;
    CallPure(G(82209E00), ctx, base, path, kFormat3s, 0x82006D34, wave + 4, 0x82001948);
    const uint32_t file = uint32_t(CallVirtual(ctx, base, Load32(base, kResMgr), 0x60, path, 0, 0));
    if (file == 0) {
      CallVirtual(ctx, base, Load32(base, slot_at), 0xC);
      continue;
    }
    CallVirtual(ctx, base, Load32(base, slot_at), 0, Load32(base, file), Load32(base, file + 4));
    const uint32_t use = Load32(base, self + 0x1E4);
    const uint32_t size = Load32(base, Load32(base, slot_at) + 0x150);
    Store32(base, size_at, size);
    if (use + size > 0x1000000) {
      CallVirtual(ctx, base, Load32(base, slot_at), 0xC);
      continue;
    }
    CallVirtual(ctx, base, Load32(base, slot_at), 4, 0, Load32(base, self + 0x1E0) + use, size, size_at);
    Store32(base, self + 0x1E4, Load32(base, size_at) + Load32(base, self + 0x1E4));
  }
  if (heap) {
    Store32(base, self + 0x1E8, Load32(base, self + 0x1E4));
    Call(G(821815B8), ctx, base);
  }
  CallPure(G(82209E00), ctx, base, root, 0x82000B40, Load32(base, kGameRootObject) + 4,
           Load32(base, Load32(base, kMovieScreen) + 0x24));  // "%s%s"
  CallVirtual(ctx, base, Load32(base, kResMgr), 4, root);
  Ret(ctx, 1);
}

// Sf3Audio_LoadSfxWav(manager): loads the permanent sound effects (SfxLoadSlots); +1E8 = the
// buffer's use afterwards, the mark the temporary ones are unloaded back to. 1.
void Native_Sf3Audio_LoadSfxWav(PPCContext& ctx, u8* base) { SfxLoadSlots(ctx, base, ctx.r3.u32, false, true); }

// The game's inline strcmp loop: whether the two strings are the same.
bool SameString(const u8* base, uint32_t a, uint32_t b) {
  for (;; ++a, ++b) {
    const uint8_t c = Load8(base, a);
    const int32_t d = int32_t(c) - int32_t(Load8(base, b));
    if (c == 0 || d != 0) return d == 0;
  }
}

// Sf3Audio_PlayCue(manager, name, from bank): from bank = 0: for the first free voice (+108 = 0)
// finds the loaded wave slot with that name, has it create a source voice and plays it at the
// effects volume (+1F4). Else: for the first free bank voice (+48, +14 = 0) finds the voice
// bank's entry with that name and restarts that voice on it at the voice volume (+1F8). 1 when a
// sound started.
void Native_Sf3Audio_PlayCue(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32, name = ctx.r4.u32;
  const bool bank = (ctx.r5.u32 & 0xFF) != 0;
  Frame f(ctx, base, 0x90);
  const uint32_t out = f.At(0x50);
  if (!bank) {
    for (uint32_t v = 0; v < 16; ++v) {
      if (LoadS32(base, Load32(base, self + 4 + v * 4) + 0x108) != 0) continue;
      for (uint32_t w = 0; w < 100; ++w) {
        const uint32_t wave = Load32(base, self + 0x50 + w * 4);
        if (LoadS32(base, wave + 0x1B4) == 0 || !SameString(base, name, wave + 4)) continue;
        Store32(base, out, 0);
        if (S32(CallVirtual(ctx, base, Load32(base, self + 0x50 + w * 4), 8, out)) != 0) return Ret(ctx, 0);
        const uint32_t voice_at = self + 4 + v * 4;
        Call(G(822074E0), ctx, base, Load32(base, voice_at), name, Load32(base, out));
        ctx.f1.f64 = K(base, self + 0x1F4);
        CallF(G(82207580), ctx, base, 1, Load32(base, voice_at));
        Call(G(822075C8), ctx, base, Load32(base, voice_at));
        return Ret(ctx, 1);
      }
    }
    return Ret(ctx, 0);
  }
  for (uint32_t v = 0; v < 2; ++v) {
    if (LoadS32(base, Load32(base, self + 0x48 + v * 4) + 0x14) != 0) continue;
    const uint32_t count = uint32_t(Call(G(82207A40), ctx, base, Load32(base, self + 0x44)));
    for (uint32_t e = 0; e < count; ++e) {
      Call(G(82207BA0), ctx, base, Load32(base, self + 0x44), e, out);
      if (!SameString(base, name, Load32(base, out))) continue;
      if (S32(Call(G(82208AA8), ctx, base, Load32(base, self + 0x44), v, e)) < 0) return Ret(ctx, 0);
      const uint32_t voice_at = self + 0x48 + v * 4;
      ctx.f1.f64 = K(base, self + 0x1F8);
      CallF(G(82207758), ctx, base, 1, Load32(base, voice_at));
      Call(G(822095C8), ctx, base, Load32(base, voice_at));
      return Ret(ctx, 1);
    }
  }
  Ret(ctx, 0);
}

// Sf3Audio_PlayBgmWma(manager, name): remembers the song (+219 playing, +21A its name). During a
// fade out (+1FC = 1) it is queued instead (+208, +209; 1). With the player idle (+0, +4 = 0):
// a one-song playlist "Default" of game:\360Resource\MEDIA\BGM\<name>.wma (and five more entries
// formatted from 82006D54/82006D50), no shuffle or repeat, at the BGM volume (+1F0), played and
// paused again when sound is off (+1EC = 0); 1. A playing player: 0.
void Native_Sf3Audio_PlayBgmWma(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32, name = ctx.r4.u32;
  Frame f(ctx, base, 0xE80);
  Store8(base, self + 0x219, 1);
  GlobalStrcpy(base, self + 0x21A, name);
  if (LoadS32(base, self + 0x1FC) == 1) {
    Store8(base, self + 0x208, 1);
    GlobalStrcpy(base, self + 0x209, name);
    return Ret(ctx, 1);
  }
  if (LoadS32(base, Load32(base, self) + 4) != 0) return Ret(ctx, 0);
  const uint32_t text = f.At(0x50), songs = f.At(0x250);
  Call(G(820C8758), ctx, base, text, 0x82006D70, kMediaRes, 0x82006D5C, name, 0x82006D68);  // L"%S%S%S%S"
  CallPure(G(8220B288), ctx, base, songs, text);
  Call(G(820C8758), ctx, base, text, 0x82006D54, name);
  CallPure(G(8220B288), ctx, base, songs + 0x200, text);
  for (uint32_t i = 2; i < 6; ++i) {
    Call(G(820C8758), ctx, base, text, 0x82006D54, 0x82006D50);
    CallPure(G(8220B288), ctx, base, songs + i * 0x200, text);
  }
  Store32(base, f.At(0xE50), 0);
  Store32(base, f.At(0xE54), 0);
  Store32(base, f.At(0xE58), 0);
  Call(G(82206E70), ctx, base, Load32(base, self), 0x82006D40, songs, 1);  // L"Default"
  Call(G(82206FA0), ctx, base, Load32(base, self), 0, 0);
  ctx.f1.f64 = K(base, self + 0x1F0);
  CallF(G(82207020), ctx, base, 1, Load32(base, self));
  Call(G(82207E50), ctx, base, Load32(base, self));
  if (Load8(base, self + 0x1EC) == 0) Call(G(82207EC0), ctx, base, Load32(base, self));
  Ret(ctx, 1);
}

// Sf3Audio_StopAllSounds(manager): stops the busy voices (+108) and finishes the busy bank voices
// (+14).
void Native_Sf3Audio_StopAllSounds(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  Frame f(ctx, base, 0x70);
  for (uint32_t i = 0; i < 16; ++i) {
    const uint32_t voice = Load32(base, self + 4 + i * 4);
    if (LoadS32(base, voice + 0x108) != 0) Call(G(82207638), ctx, base, voice);
  }
  for (uint32_t i = 0; i < 2; ++i) {
    const uint32_t voice = Load32(base, self + 0x48 + i * 4);
    if (LoadS32(base, voice + 0x14) != 0) Call(G(82208938), ctx, base, voice);
  }
}

// Sf3Audio_Update(manager, f1 seconds): the BGM fade out (+1FC = 1: time +200 of +204; the volume
// falls from +1F0 to 0, and at the end 8217D5D8, the volume back and the queued song +209 played),
// then the BGM player's, the busy voices' and (sound on, +1EE) the busy bank voices' updates.
void Native_Sf3Audio_Update(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  const double dt = ctx.f1.f64;
  Frame f(ctx, base, 0x70);
  if (LoadS32(base, self + 0x1FC) == 1) {
    const double t = F32(dt + K(base, self + 0x200));
    const double end = K(base, self + 0x204);
    StoreF32(base, self + 0x200, float(t));
    if (!(t < end)) {
      Call(G(8217D5D8), ctx, base, self);
      if (LoadS32(base, Load32(base, self) + 4) != 0) {
        ctx.f1.f64 = K(base, self + 0x1F0);
        CallF(G(82207020), ctx, base, 1, Load32(base, self));
      }
      if (Load8(base, self + 0x208) != 0) Call(G(8217D410), ctx, base, self, self + 0x209);
    } else if (LoadS32(base, Load32(base, self) + 4) != 0) {
      const double ratio = F32(t / end);
      ctx.f1.f64 = F32(F32(K(base, 0x82000CEC) - ratio) * K(base, self + 0x1F0));
      CallF(G(82207020), ctx, base, 1, Load32(base, self));
    }
  }
  if (LoadS32(base, Load32(base, self) + 4) != 0) Call(G(822078F0), ctx, base, Load32(base, self));
  for (uint32_t i = 0; i < 16; ++i) {
    const uint32_t voice = Load32(base, self + 4 + i * 4);
    if (LoadS32(base, voice + 0x108) != 0) Call(G(822076A8), ctx, base, voice);
  }
  if (Load8(base, self + 0x1EE) == 0) return;
  for (uint32_t i = 0; i < 2; ++i) {
    const uint32_t voice = Load32(base, self + 0x48 + i * 4);
    if (LoadS32(base, voice + 0x14) != 0) Call(G(822078F0), ctx, base, voice);
  }
}

// Sf3Audio_UnloadAllSfx(manager): resets every named wave slot and empties the wave buffer. 1.
void Native_Sf3Audio_UnloadAllSfx(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  Frame f(ctx, base, 0x70);
  for (uint32_t i = 0; i < 100; ++i)
    if (LoadS32(base, Load32(base, self + 0x50 + i * 4) + 0x1B4) != 0)
      CallVirtual(ctx, base, Load32(base, self + 0x50 + i * 4), 0xC);
  Store32(base, self + 0x1E4, 0);
  Store32(base, self + 0x1E8, 0);
  Ret(ctx, 1);
}

// Sf3Audio_LoadTempSfx(manager): loads the temporary sound effects (+1B0 set; SfxLoadSlots). 1.
void Native_Sf3Audio_LoadTempSfx(PPCContext& ctx, u8* base) { SfxLoadSlots(ctx, base, ctx.r3.u32, true, false); }

// Sf3Audio_UnloadTempSfx(manager): resets the temporary wave slots and gives their part of the
// wave buffer back (+1E4 = the mark +1E8). 1.
void Native_Sf3Audio_UnloadTempSfx(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  Frame f(ctx, base, 0x70);
  for (uint32_t i = 0; i < 100; ++i) {
    const uint32_t wave = Load32(base, self + 0x50 + i * 4);
    if (LoadS32(base, wave + 0x1B4) != 0 && LoadS32(base, wave + 0x1B0) != 0)
      CallVirtual(ctx, base, Load32(base, self + 0x50 + i * 4), 0xC);
  }
  Store32(base, self + 0x1E4, Load32(base, self + 0x1E8));
  Ret(ctx, 1);
}

// Sf3Audio_Destroy(manager): deletes the BGM player, the 16 voices, the 100 wave slots, the wave
// buffer (XPhysicalFree), the voice bank and its two voices. The pointers are left as they are.
void Native_Sf3Audio_Destroy(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  Frame f(ctx, base, 0x80);
  auto destroy = [&](uint32_t object, GuestRef destructor) {
    if (object == 0) return;
    Call(destructor, ctx, base, object);
    Call(G(821E88B8), ctx, base, object);
  };
  destroy(Load32(base, self), G(823A73A8));
  for (uint32_t i = 0; i < 16; ++i) destroy(Load32(base, self + 4 + i * 4), G(82208228));
  for (uint32_t i = 0; i < 100; ++i) {
    const uint32_t wave = Load32(base, self + 0x50 + i * 4);
    if (wave != 0) Call(G(821E88B8), ctx, base, wave);
  }
  Call(G(821819C0), ctx, base, Load32(base, self + 0x1E0));
  destroy(Load32(base, self + 0x44), G(82208418));
  for (uint32_t i = 0; i < 2; ++i) destroy(Load32(base, self + 0x48 + i * 4), G(82207718));
}

// Platform_UpdatePads(platform): the four pads' connected flags (+1C: 1 read, 0 not connected;
// another error leaves the flag); 1 when no pad gave another error.
void Native_Platform_UpdatePads(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  Frame f(ctx, base, 0x80);
  uint32_t all = 1;
  for (uint32_t pad = 0; pad < 4; ++pad) {
    const uint32_t r = uint32_t(Call(G(82181618), ctx, base, pad, f.At(0x50)));
    if (r == 0)
      Store32(base, self + 0x1C + pad * 4, 1);
    else if (r == 0x48F)
      Store32(base, self + 0x1C + pad * 4, 0);
    else
      all = 0;
  }
  Ret(ctx, all);
}

// Pad_FindStartPressed(): the first pad holding Start, or -1.
void Native_Pad_FindStartPressed(PPCContext& ctx, u8* base) {
  Frame f(ctx, base, 0x70);
  for (int32_t pad = 0; pad < 4; ++pad)
    if (uint32_t(Call(G(82181618), ctx, base, pad, f.At(0x50))) == 0 && (Load16(base, f.At(0x54)) & 0x10) != 0)
      return Ret(ctx, uint32_t(pad));
  ctx.r3.s64 = -1;
}

// Pad_AnyAOrStartPressed(): 1 when some pad holds A or Start.
void Native_Pad_AnyAOrStartPressed(PPCContext& ctx, u8* base) {
  Frame f(ctx, base, 0x70);
  for (int32_t pad = 0; pad < 4; ++pad)
    if (uint32_t(Call(G(82181618), ctx, base, pad, f.At(0x50))) == 0 && (Load16(base, f.At(0x54)) & 0x1010) != 0)
      return Ret(ctx, 1);
  Ret(ctx, 0);
}

// Storage_UserHasSaves(platform, user): 1 when the signed-in user has at least one saved game
// (an enumeration of one, on any device). The enumerator handle is closed even when it could not
// be created (as the original does, with whatever the stack held).
void Native_Storage_UserHasSaves(PPCContext& ctx, u8* base) {
  const uint32_t user = ctx.r4.u32;
  Frame f(ctx, base, 0x1B0);
  const uint32_t handle_at = f.At(0x50), size_at = f.At(0x54), count_at = f.At(0x58);
  Store32(base, size_at, 0);
  if (S32(Call(G(82181D38), ctx, base, user)) == 0) return Ret(ctx, 0);
  uint32_t result = 0;
  if (uint32_t(Call(G(82181BB8), ctx, base, user, 0, 1, 0, 1, size_at, handle_at)) == 0 &&
      uint32_t(Call(G(82181C10), ctx, base, Load32(base, handle_at), f.At(0x60), Load32(base, size_at), count_at, 0)) ==
          0 &&
      Load32(base, count_at) >= 1)
    result = 1;
  Call(G(82181708), ctx, base, Load32(base, handle_at));
  Ret(ctx, result);
}

// Storage_EnumerateSaves(platform, user, wait): lists the user's saves on the chosen device (+F44)
// into +F78 (+F70 entries at most, count +F74). 0 without a list, device or valid user, while an
// enumeration is pending (+F6C), when the enumerator fails (0x80070057 / 0x12: GetLastError) or its
// buffer size is not +F70 entries. wait != 0: enumerates at once (1 also for none, 0x12; other
// errors 0, count 0). wait = 0: starts it overlapped (+F50; +F6C when pending; 1).
void Native_Storage_EnumerateSaves(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32, user = ctx.r4.u32, wait = ctx.r5.u32;
  Frame f(ctx, base, 0x80);
  const uint32_t max = Load32(base, self + 0xF70), device = Load32(base, self + 0xF44);
  if (max == 0 || device == 0 || user > 3 || LoadS32(base, self + 0xF6C) != 0) return Ret(ctx, 0);
  const uint32_t size_at = f.At(0x50), handle_at = self + 0xF4C;
  Store32(base, self + 0x14, user);
  Store32(base, size_at, 0);
  Store32(base, handle_at, 0);
  const uint32_t r = uint32_t(Call(G(82181BB8), ctx, base, user, device, 1, 0, max, size_at, handle_at));
  if (r != 0) {
    if (r == 0x80070057 || r == 0x12) Call(G(82181800), ctx, base);
    return Ret(ctx, 0);
  }
  const uint32_t size = Load32(base, size_at);
  if (size != Load32(base, self + 0xF70) * kContentDataSize) {
    Call(G(82181708), ctx, base, Load32(base, handle_at));
    return Ret(ctx, 0);
  }
  if (S32(wait) == 0) {
    const uint32_t ov = self + 0xF50;
    for (uint32_t i = 0; i < 0x1C; i += 4) Store32(base, ov + i, 0);
    if (uint32_t(Call(G(82181C10), ctx, base, Load32(base, handle_at), Load32(base, self + 0xF78), size, 0, ov)) ==
        kIoPending)
      Store32(base, self + 0xF6C, 1);
    return Ret(ctx, 1);
  }
  Store32(base, self + 0xF74, 0);
  const uint32_t e =
      uint32_t(Call(G(82181C10), ctx, base, Load32(base, handle_at), Load32(base, self + 0xF78), size, f.At(0x54), 0));
  uint32_t result;
  if (e == 0) {
    result = 1;
    Store32(base, self + 0xF74, Load32(base, f.At(0x54)));
  } else {
    result = e == 0x12 ? 1 : 0;
    Store32(base, self + 0xF74, 0);
  }
  Call(G(82181708), ctx, base, Load32(base, handle_at));
  Ret(ctx, result);
}

// --- Global data and resources, round 2 ---------------------------------------------------------

constexpr uint32_t kGmManager = 0x825E16E0;    // GlobalManager: the owner of every table and manager
constexpr uint32_t kGmResMgr = 0x825E89E0;     // AppResMgr*: files, models, textures (vtable 82000D58)
constexpr uint32_t kGmXafPacks = 0x825E17F8;   // the XAF archive manager*
constexpr uint32_t kGmAllocator = 0x825C8DB0;  // +0 alloc(size, 0, file, line), +4 free(p)
constexpr uint32_t kGmApp = 0x825E2484;        // the application object*
constexpr uint32_t kGmEmptyVtable = 0x82001B00;  // all-purecall vtable a destructor leaves behind
// AppResMgr's owner lock: a caller sets +228 = itself and +224 = 1 so that AppResMgr_UseArchive
// takes its archive; a second owner only clears +224.
constexpr uint32_t kResOwned = 0x224, kResOwner = 0x228, kResArchive = 0x22C;

// A table object's virtual base: object + the offset in its vbtable (the word at `vbptr`).
uint32_t GmVirtualBase(const u8* base, uint32_t vbptr, uint32_t object) {
  return object + Load32(base, Load32(base, vbptr) + 4);
}
// The step a record table's destructor makes: its id accessor becomes the empty vtable, then
// TableRecords_Free. `table` is the records object (null stays null).
void GmFreeRecordTable(PPCContext& ctx, u8* base, uint32_t table) {
  Store32(base, Load32(base, Load32(base, table) + 4) + table, kGmEmptyVtable);
  Call(G(820CB6A0), ctx, base, table);
}

// (set): the state table set (GlobalManager+9C): DirectTable_Destructor on its 4 tables of 0x34
// bytes at +C, last first.
void Native_StateTableSet_Destructor(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  Frame f(ctx, base, 0x70);
  uint32_t table = (self != 0 ? self + 0xC : 0) + 0xD0;
  for (int i = 0; i < 4; ++i) {
    table -= 0x34;
    Call(G(820C2778), ctx, base, table);
  }
}
// (set): the level-up table set: frees the 8 record tables of 0x28 bytes at +0 (their records
// object at +4), last first.
void Native_LevelUpTableSet_DestructTables(PPCContext& ctx, u8* base) {
  uint32_t table = ctx.r3.u32 + 0x140;
  Frame f(ctx, base, 0x70);
  for (int i = 0; i < 8; ++i) {
    table -= 0x28;
    GmFreeRecordTable(ctx, base, table != 0 ? table + 4 : 0);
  }
}
// (set): the motion table set (GlobalManager+98): DirectTable_Destructor on 50 tables of 0x3C
// bytes at +C, last first.
void Native_MotionTableSet_Destructor(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  Frame f(ctx, base, 0x70);
  uint32_t table = (self != 0 ? self + 0xC : 0) + 0xBB8;
  for (int i = 0; i < 50; ++i) {
    table -= 0x3C;
    Call(G(820C2778), ctx, base, table);
  }
}
// (set): the state trait table set: frees its 50 record tables of 0x30 bytes, last first.
void Native_StateTraitTableSet_DestructTables(PPCContext& ctx, u8* base) {
  uint32_t table = ctx.r3.u32 + 0x960;
  Frame f(ctx, base, 0x70);
  for (int i = 0; i < 50; ++i) {
    table -= 0x30;
    GmFreeRecordTable(ctx, base, table != 0 ? table + 4 : 0);
  }
}

// (request {name, result}): loads a UI texture: takes AppResMgr's owner lock, selects XAF pack 0,
// result = AppResMgr slot 16 (LoadTexture)(name, 0), then lets the lock go if it still has it.
void Native_GlobalUi_LoadTexture(PPCContext& ctx, u8* base) {
  const uint32_t request = ctx.r3.u32;
  Frame f(ctx, base, 0x80);
  uint32_t res = Load32(base, kGmResMgr);
  const uint32_t owner = Load32(base, res + kResOwner);
  if (owner != 0 && owner != request) {
    Store32(base, res + kResOwned, 0);
  } else {
    Store32(base, res + kResOwner, request);
    Store32(base, res + kResOwned, 1);
  }
  res = Load32(base, kGmResMgr);
  const uint32_t pack = uint32_t(Call(G(8217A7B8), ctx, base, Load32(base, kGmXafPacks), 0));
  Call(G(820C6300), ctx, base, res, pack);
  res = Load32(base, kGmResMgr);
  Store32(base, request + 4, uint32_t(CallVirtual(ctx, base, res, 0x40, Load32(base, request), 0)));
  res = Load32(base, kGmResMgr);
  if (Load32(base, res + kResOwner) == request) {
    Store32(base, res + kResOwner, 0);
    Store32(base, res + kResOwned, 0);
  }
}

// (model cache): for each cached model (records {id, model} at V+10, count V+C, both read once),
// takes its scene node (model+8) out of its parent: parent = node vt[3](), parent vt[6](node).
void Native_ModelCache_DetachAll(PPCContext& ctx, u8* base) {
  const uint32_t cache = ctx.r3.u32;
  Frame f(ctx, base, 0x70);
  const uint32_t v = GmVirtualBase(base, cache + 4, cache);
  uint32_t record = Load32(base, v + 0x10);
  const uint32_t end = (Load32(base, v + 0xC) << 3) + record;
  for (; record != end; record += 8) {
    const uint32_t node = Load32(base, Load32(base, record + 4) + 8);
    if (node == 0) continue;
    const uint32_t parent = uint32_t(CallVirtual(ctx, base, node, 0xC));
    if (parent != 0) CallVirtual(ctx, base, parent, 0x18, node);
  }
}

// (records): this is cache+8, the cache's {size, count, data} part (vbptr at this-4). Gives every
// record's handle back through the cache's vt[3] (the count re-read each time), then resets the
// id range and clears this+8.
void Native_ResourceCache_ReleaseAll(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32, cache = self - 8;
  Frame f(ctx, base, 0x70);
  if (LoadS32(base, GmVirtualBase(base, self - 4, self) + 4) > 0) {
    int32_t i = 0;
    do {
      const uint32_t records = GmVirtualBase(base, cache + 4, cache) + 8;
      const uint32_t record = uint32_t(Call(G(820CB220), ctx, base, records, uint32_t(i)));
      if (record != 0) CallVirtual(ctx, base, cache, 0xC, Load32(base, record + 4));
      ++i;
    } while (i < LoadS32(base, GmVirtualBase(base, self - 4, self) + 4));
  }
  Call(G(820CB750), ctx, base, GmVirtualBase(base, self - 4, self));
  Store32(base, self + 8, 0);
}

// (cache, id): the cache's handle for id, loading it on first use. Full (count V+C >= capacity
// +10): 0. Already there: vt[2](handle, &new) may give a new instance to add (model cache), else
// the cached handle. Otherwise vt[1](id) loads it. A new {id, handle} goes at data V+10 + count *
// record size V+8; the count and the id range V+14..V+18 grow. Returns the handle, 0 on failure.
void Native_ResourceCache_Acquire(PPCContext& ctx, u8* base) {
  const uint32_t cache = ctx.r3.u32, id = ctx.r4.u32;
  Frame f(ctx, base, 0x80);
  auto v = [&] { return GmVirtualBase(base, cache + 4, cache); };
  if (!(LoadS32(base, v() + 0xC) < LoadS32(base, cache + 0x10))) return Ret(ctx, 0);
  const uint32_t handle = f.At(0x50);
  Store32(base, handle, 0);
  const uint32_t found = uint32_t(CallVirtual(ctx, base, v() + 4, 4, id));
  if (found != 0) {
    if (S32(CallVirtual(ctx, base, cache, 8, Load32(base, found + 4), handle)) == 0)
      return Ret(ctx, Load32(base, found + 4));
  } else {
    Store32(base, handle, uint32_t(CallVirtual(ctx, base, cache, 4, id)));
  }
  if (Load32(base, handle) == 0) return Ret(ctx, 0);
  const uint32_t slot = uint32_t(LoadS32(base, v() + 0xC) * LoadS32(base, v() + 8)) + Load32(base, v() + 0x10);
  if (slot == 0) return Ret(ctx, 0);
  Store32(base, slot, id);
  Store32(base, slot + 4, Load32(base, handle));
  Store32(base, v() + 0xC, Load32(base, v() + 0xC) + 1);
  if (LoadS32(base, v() + 0x18) < int32_t(id)) Store32(base, v() + 0x18, id);
  if (LoadS32(base, v() + 0x14) > int32_t(id)) Store32(base, v() + 0x14, id);
  Ret(ctx, Load32(base, handle));
}

// (input, dt f1): takes the pad requested at +124 as the active one (+120) and reads its state
// ([application+148]): none gives 0; a released pad (first byte 0) Input_Reset; else its four
// stick ints (+14..+20) become the floats +0, +4, +10, +14 (with +8 and +18 zero) and Input_Update
// runs with the caller's f1 and the state in r5. Returns 1 when a state was there.
void Native_Input_Poll(PPCContext& ctx, u8* base) {
  const uint32_t input = ctx.r3.u32;
  Frame f(ctx, base, 0x60);
  if (Load32(base, input + 0x124) != Load32(base, input + 0x120))
    Store32(base, input + 0x120, Load32(base, input + 0x124));
  const uint32_t pad = Load32(base, Load32(base, kGmApp) + 0x148);
  if (pad == 0) return Ret(ctx, 0);
  if (Load8(base, pad) == 0) {
    Call(G(820C7018), ctx, base, input);
  } else {
    auto stick = [&](uint32_t at) { return float(double(LoadS32(base, pad + at))); };
    const float zero = LoadF32(base, 0x82000CDC);
    StoreF32(base, input + 0x0, stick(0x14));
    StoreF32(base, input + 0x8, zero);
    StoreF32(base, input + 0x4, stick(0x18));
    StoreF32(base, input + 0x10, stick(0x1C));
    StoreF32(base, input + 0x18, zero);
    StoreF32(base, input + 0x14, stick(0x20));
    ctx.r5.u64 = pad;  // Input_Update reads the pad state in r5 (r4 is not an argument)
    CallF(G(820C7428), ctx, base, 1, input);
  }
  Ret(ctx, 1);
}

constexpr uint32_t kGmLoadingModel = 0x825E7FE8;  // 1 (or the caller's flag) while a model or texture loads
constexpr uint32_t kGmNodeShader = 0x825E246C;    // the shader a model node gets (AGApp)
constexpr uint32_t kGmModelShader = 0x825E2468;   // the shader a model gets at +1C
// AppResMgr's read buffer: +210 data, +214 capacity, +218/+21C the last file read {data, size}.
constexpr uint32_t kResBuffer = 0x210, kResLastRead = 0x218;

// The shared part of AppResMgr_LoadModelNode and AppResMgr_LoadModel: (resmgr, name, texture
// dir or 0). Sets 825E7FE8 to 1 (its old value goes to `old`), makes the texture directory (the
// model's own TEXTURES\ when none is given) the engine's root, then loads through `load` from the
// current archive if it has the name, else from the disc file (closed through its vt[1]).
// Returns the object, 0 when there was no file.
uint32_t GmLoadModel(PPCContext& ctx, u8* base, GuestRef load, uint32_t buffer, uint32_t& old) {
  const uint32_t self = ctx.r3.u32, name = ctx.r4.u32;
  uint32_t dir = ctx.r5.u32;
  if (dir == 0) dir = uint32_t(Call(G(820C6178), ctx, base, self, buffer, name));
  old = Load32(base, kGmLoadingModel);
  Store32(base, kGmLoadingModel, 1);
  Call(G(821E0028), ctx, base, uint32_t(Call(G(820C60D0), ctx, base, self, dir)));
  const uint32_t pack = Load32(base, self + kResArchive);
  if (pack != 0 && uint32_t(Call(G(821E1688), ctx, base, pack, name)) != 0)
    return uint32_t(Call(load, ctx, base, Load32(base, self + kResArchive)));
  const uint32_t file = uint32_t(Call(G(820C6128), ctx, base, self, name));
  if (file == 0) return 0;
  const uint32_t object = uint32_t(Call(load, ctx, base, file));
  CallVirtual(ctx, base, file, 4);
  return object;
}
// Slot 10: a model node (821E0CD0); it gets the node shader through its vt[10].
void Native_AppResMgr_LoadModelNode(PPCContext& ctx, u8* base) {
  Frame f(ctx, base, 0x180);
  uint32_t old = 0;
  const uint32_t node = GmLoadModel(ctx, base, G(821E0CD0), f.At(0x50), old);
  if (node != 0) CallVirtual(ctx, base, node, 0x28, Load32(base, kGmNodeShader));
  Store32(base, kGmLoadingModel, old);
  Ret(ctx, node);
}
// Slot 12: a model (821E0C00); its +1C becomes the model shader.
void Native_AppResMgr_LoadModel(PPCContext& ctx, u8* base) {
  Frame f(ctx, base, 0x180);
  uint32_t old = 0;
  const uint32_t model = GmLoadModel(ctx, base, G(821E0C00), f.At(0x50), old);
  if (model != 0) Store32(base, model + 0x1C, Load32(base, kGmModelShader));
  Store32(base, kGmLoadingModel, old);
  Ret(ctx, model);
}

// Slot 16: (resmgr, name, flag): a texture. The name is copied to the stack and gets the default
// extension; 825E7FE8 = flag while the engine loads it relative to the root path (slot 2).
void Native_AppResMgr_LoadTexture(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32, name = ctx.r4.u32, flag = ctx.r5.u32;
  Frame f(ctx, base, 0x190);
  const uint32_t texture = f.At(0x50), copy = f.At(0x60);
  Store32(base, texture, 0);
  for (uint32_t i = 0;; ++i) {  // strcpy
    const uint8_t c = Load8(base, name + i);
    Store8(base, copy + i, c);
    if (c == 0) break;
  }
  Call(G(820C6000), ctx, base, self, copy);
  const uint32_t old = Load32(base, kGmLoadingModel);
  Store32(base, kGmLoadingModel, flag);
  Call(G(821E0748), ctx, base, uint32_t(CallVirtual(ctx, base, self, 8)));
  Call(G(821E0778), ctx, base, copy, texture);
  const uint32_t result = Load32(base, texture);
  Store32(base, kGmLoadingModel, old);
  Ret(ctx, result);
}

// Slot 24: (resmgr, name): reads a whole file into the read buffer (+210), from the current
// archive (its vt[2] read) if it has it, else from the disc. A UTF-16 file (FFFE first) is byte
// swapped in place. Returns &{data, size} (+218), 0 when the disc file cannot be opened or read.
void Native_AppResMgr_ReadFile(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32, name = ctx.r4.u32;
  Frame f(ctx, base, 0x80);
  uint32_t result = 0, size = 0;
  const uint32_t pack = Load32(base, self + kResArchive);
  if (pack != 0) size = uint32_t(Call(G(821E1688), ctx, base, pack, name));
  if (pack != 0 && size != 0) {
    const uint32_t from = Load32(base, self + kResArchive);
    CallVirtual(ctx, base, from, 8, Load32(base, self + kResBuffer), size);
    result = self + kResLastRead;
    Store32(base, self + kResLastRead + 4, size);
    Store32(base, self + kResLastRead, Load32(base, self + kResBuffer));
  } else {
    const uint32_t handle = f.At(0x50);
    const uint32_t path = uint32_t(Call(G(820C60D0), ctx, base, self, name));
    if (S32(Call(G(821E18C0), ctx, base, path, 1, handle, 0, 0)) != 0) return Ret(ctx, 0);
    size = uint32_t(Call(G(821E1BF0), ctx, base, Load32(base, handle)));
    if (S32(Call(G(821E1AE0), ctx, base, Load32(base, handle), Load32(base, self + kResBuffer), size)) == 0) {
      result = self + kResLastRead;
      Store32(base, self + kResLastRead + 4, size);
      Store32(base, self + kResLastRead, Load32(base, self + kResBuffer));
    }
    Call(G(821E19D0), ctx, base, Load32(base, handle));
  }
  if (result == 0) return Ret(ctx, 0);
  const uint32_t data = Load32(base, self + kResBuffer);
  if (Load16(base, data) == 0xFFFE) Call(G(821DA9D8), ctx, base, data, data, 0x20001, 2, size >> 1);
  Ret(ctx, result);
}

// (): reads MISC\PARAM.XML through AppResMgr (slot 20 opens it, slot 21 closes it) into the
// parameters object (GlobalManager+C0) at +37AC, then runs that object's empty 823A73A8.
void Native_GlobalManager_LoadParams(PPCContext& ctx, u8* base) {
  Frame f(ctx, base, 0x70);
  if (Load32(base, kGmManager + 0xC0) == 0) return;
  const uint32_t xml = uint32_t(CallVirtual(ctx, base, Load32(base, kGmResMgr), 0x50, 0x8200090C));
  if (S32(xml) != 0) {
    Call(G(820C9EF0), ctx, base, Load32(base, kGmManager + 0xC0) + 0x37AC, xml);
    CallVirtual(ctx, base, Load32(base, kGmResMgr), 0x54, xml);
  }
  Call(G(823A73A8), ctx, base, Load32(base, kGmManager + 0xC0));
}

// What GlobalManager_LoadTables loads, in its order. A table that is not there is skipped; the
// path is sprintf'ed into the stack buffer and given to `load` (or to the table's vt[0](path,
// flag) when there is none).
struct GmTableFile {
  uint32_t field;  // GlobalManager offset of the table
  uint32_t path;   // its file name (a format without %)
  GuestRef load;   // the loader, or none for vt[0]
  uint32_t flag;   // vt[0]'s flag
};
const GmTableFile kGmCharTables[] = {
    {0x74, 0x82000A98, G(820CE488), 0}, {0x74, 0x82000A88, G(820CE710), 0},  // CHAR\CHAR.CP1, CP2
    {0x74, 0x82000A78, G(820CEB00), 0}, {0x74, 0x82000A68, G(820CECC8), 0},  // CP3, CP4
    {0x74, 0x82000A58, G(820CED30), 0}, {0x74, 0x82000A48, G(820CEDD8), 0},  // CP5, CP6
    {0x74, 0x82000A38, G(820CF008), 0},                                     // CP7
};
const GmTableFile kGmOtherTables[] = {
    {0x78, 0x82000A24, G(820CDFF0), 0},  // CHAR\ABILITY.APF
    {0x2C, 0x82000A14, {}, 2},           // CHAR\CHAR.DSP
    {0x34, 0x82000A00, {}, 2},           // CHAR\ABILITY.DSP
    {0x38, 0x820009F0, {}, 1},           // CHAR\CLASS.DSP
    {0x7C, 0x820009E0, G(820CFBF8), 0},  // SKILL\SKILL.SPF
    {0x30, 0x820009D0, {}, 2},           // SKILL\SKILL.DSP
    {0x80, 0x820009C0, G(820CFCE0), 0},  // THING\THING.TPF
    {0x84, 0x820009B0, G(820CF4A8), 0},  // ITEM\ITEM.IPF
    {0x88, 0x820009A0, G(820CF328), 0},  // ITEM\EQUIP.EP1
    {0x88, 0x82000990, G(820CF3A8), 0},  // ITEM\EQUIP.EP2
    {0x40, 0x82000980, {}, 1},           // ITEM\ITEM.DSP
    {0x8C, 0x8200096C, G(820CF5B8), 0},  // LEGION\LEGION.LPF
    {0x90, 0x82000958, G(820CF090), 0},  // LEGION\DOMAIN.DPF
    {0x44, 0x82000944, {}, 2},           // LEGION\LEGION.DSP
};
void GmLoadTableFile(PPCContext& ctx, u8* base, uint32_t buffer, const GmTableFile& t) {
  CallPure(G(82209E00), ctx, base, buffer, t.path);
  if (t.load.fn != nullptr)
    Call(t.load, ctx, base, Load32(base, kGmManager + t.field), buffer);
  else
    CallVirtual(ctx, base, Load32(base, kGmManager + t.field), 0, buffer, t.flag);
}
// (): loads every data table of the GlobalManager: the battle dialogue, the title strings, the
// level-up curves (MISC\%d.UTF for ids 200B21..200B25), the character, ability, class, skill,
// thing, item and legion tables, the 10 domain description tables (LEGION\DOMAIN01..10.DSP at
// +48..+6C) and the UI strings (<data root at [825E89E4]+8>UISTRING.DSP at +70).
void Native_GlobalManager_LoadTables(PPCContext& ctx, u8* base) {
  Frame f(ctx, base, 0x100);
  const uint32_t buffer = f.At(0x50);
  if (const uint32_t dialogue = Load32(base, kGmManager + 0xA8))
    Call(G(8212CC90), ctx, base, dialogue, 0x82000AC4);  // MISC\BTLDLG.BDE
  if (Load32(base, kGmManager + 0x3C) != 0) {
    CallPure(G(82209E00), ctx, base, buffer, 0x82000AB4);  // MISC\TITLE.DSP
    CallVirtual(ctx, base, Load32(base, kGmManager + 0x3C), 0, buffer, 1);
  }
  if (Load32(base, kGmManager + 0xA4) != 0) {
    for (uint32_t id = 0x200B21; id <= 0x200B25; ++id) {
      CallPure(G(82209E00), ctx, base, buffer, 0x82000AA8, id);  // MISC\%d.UTF
      Call(G(820D99C8), ctx, base, Load32(base, kGmManager + 0xA4), buffer, id);
    }
  }
  if (Load32(base, kGmManager + 0x74) != 0)
    for (const GmTableFile& t : kGmCharTables) GmLoadTableFile(ctx, base, buffer, t);
  for (const GmTableFile& t : kGmOtherTables) {  // EQUIP.EP1 and EP2: one test in the original
    if (Load32(base, kGmManager + t.field) != 0) GmLoadTableFile(ctx, base, buffer, t);
  }
  for (uint32_t i = 0; i < 10; ++i) {
    if (Load32(base, kGmManager + 0x48 + i * 4) == 0) continue;
    CallPure(G(82209E00), ctx, base, buffer, 0x8200092C, i + 1);  // LEGION\DOMAIN%02d.DSP
    CallVirtual(ctx, base, Load32(base, kGmManager + 0x48 + i * 4), 0, buffer, 1);
  }
  if (Load32(base, kGmManager + 0x70) != 0) {
    CallPure(G(82209E00), ctx, base, buffer, 0x8200091C, Load32(base, 0x825E89E4) + 8);  // %sUISTRING.DSP
    CallVirtual(ctx, base, Load32(base, kGmManager + 0x70), 0, buffer, 1);
  }
}

// (): the mission data: GlobalManager+B8's load, MissionD.txt (MISSION\MissionD.txt) into the
// mission text table at +94, +BC's and +F4's loads, then +E4's (called even when it is null).
void Native_GlobalManager_LoadMissionData(PPCContext& ctx, u8* base) {
  Frame f(ctx, base, 0xE0);
  if (const uint32_t p = Load32(base, kGmManager + 0xB8)) Call(G(82130C80), ctx, base, p);
  if (Load32(base, kGmManager + 0x94) != 0) {
    CallPure(G(82209E00), ctx, base, f.At(0x50), 0x82000B40, 0x82000B48, 0x82000B54);  // %s%s
    Call(G(820D9FD0), ctx, base, Load32(base, kGmManager + 0x94), f.At(0x50));
  }
  if (const uint32_t p = Load32(base, kGmManager + 0xBC)) Call(G(82131F40), ctx, base, p);
  if (const uint32_t p = Load32(base, kGmManager + 0xF4)) Call(G(820D9380), ctx, base, p);
  Call(G(820DE038), ctx, base, Load32(base, kGmManager + 0xE4));
}

// (): the actor files every actor of the parameters (GlobalManager+C0) needs. Under XAF pack 2:
// the roster load, then the distinct ids of the 0x118-byte actor records (+54 motion, +58 state,
// +5C state trait, +80 weapon curve; > 0 only) are collected and sorted, and the motion
// (ACTOR\MOTION\%7d.MKF into +98), state (ACTOR\STATE\%7d.ASS into +9C) and trait (%7d.AST into
// +A0) files loaded; the weapon curves are reserved and acquired in the cache at +D0. Ends with
// no archive.
struct GmActorIds {
  uint32_t record;    // the record field holding the id
  uint32_t capacity;  // the array's size in ids
  uint32_t count;     // the stack offset of its count
  uint32_t array;     // the stack offset of the array
};
constexpr GmActorIds kGmActorIds[] = {
    {0x54, 0x40, 0x54, 0x120}, {0x58, 0x10, 0x58, 0x60}, {0x5C, 0x40, 0x5C, 0x220}, {0x80, 0x40, 0x50, 0x320}};
struct GmActorFile {
  uint32_t ids;    // index in kGmActorIds
  uint32_t path;   // its file name format
  uint32_t field;  // the GlobalManager table set
  GuestRef add;    // (set, path, id)
};
const GmActorFile kGmActorFiles[] = {
    {0, 0x82000B8C, 0x98, G(820D4820)},  // ACTOR\MOTION\%7d.MKF
    {1, 0x82000B78, 0x9C, G(82122A58)},  // ACTOR\STATE\%7d.ASS
    {2, 0x82000B64, 0xA0, G(8212E8E0)},  // ACTOR\STATE\%7d.AST
};
void Native_GlobalManager_LoadActorFiles(PPCContext& ctx, u8* base) {
  Frame f(ctx, base, 0x460);
  if (const uint32_t packs = Load32(base, kGmXafPacks)) {
    const uint32_t res = Load32(base, kGmResMgr);
    Call(G(820C6300), ctx, base, res, uint32_t(Call(G(8217A7B8), ctx, base, packs, 2)));
  }
  if (const uint32_t roster = Load32(base, kGmManager + 0xAC)) Call(G(820D3030), ctx, base, roster);
  const uint32_t params = Load32(base, kGmManager + 0xC0);
  Store32(base, f.At(0x54), 0);
  Store32(base, f.At(0x58), 0);
  Store32(base, f.At(0x5C), 0);
  Store32(base, f.At(0x50), 0);
  uint32_t record = uint32_t(Call(G(820C99A8), ctx, base, params));
  const uint32_t end = uint32_t(Call(G(820C97D8), ctx, base, params)) * 0x118 + record;
  for (; record != end; record += 0x118)
    for (const GmActorIds& a : kGmActorIds) {
      const uint32_t id = Load32(base, record + a.record);
      if (S32(id) > 0) Call(G(82174870), ctx, base, id, a.capacity, f.At(a.count), 4, f.At(a.array));
    }
  for (const GmActorIds& a : kGmActorIds)
    Call(G(82174908), ctx, base, Load32(base, f.At(a.count)), 4, f.At(a.array));
  const uint32_t path = f.At(0xA0);
  for (const GmActorFile& file : kGmActorFiles) {
    const GmActorIds& a = kGmActorIds[file.ids];
    if (Load32(base, f.At(a.count)) == 0) continue;
    uint32_t i = 0;
    do {
      const uint32_t at = f.At(a.array) + i * 4;
      CallPure(G(82209E00), ctx, base, path, file.path, Load32(base, at));
      Call(file.add, ctx, base, Load32(base, kGmManager + file.field), path, Load32(base, at));
      ++i;
    } while (i != Load32(base, f.At(a.count)));
  }
  const uint32_t curves = f.At(0x50);
  if (S32(Load32(base, curves)) > 0) {
    Call(G(820C6D58), ctx, base, Load32(base, kGmManager + 0xD0), Load32(base, curves));
    for (int32_t i = 0; i < S32(Load32(base, curves)); ++i) {
      const uint32_t id = Load32(base, f.At(0x320) + uint32_t(i) * 4);
      if (S32(id) > 0) Call(G(820C6E70), ctx, base, Load32(base, kGmManager + 0xD0), id);
    }
  }
  Call(G(820C6300), ctx, base, Load32(base, kGmResMgr), 0);
}

// (): everything GlobalManager loads at start-up, holding AppResMgr's owner lock (owner: the
// GlobalManager): the UI, then from INIT.xaf the parameters, tables and mission data, then the
// actor files. 821815B8 (GetProcessHeap) is called first and last.
void Native_GlobalManager_LoadAll(PPCContext& ctx, u8* base) {
  Frame f(ctx, base, 0x80);
  Call(G(821815B8), ctx, base);
  uint32_t res = Load32(base, kGmResMgr);
  const uint32_t owner = Load32(base, res + kResOwner);
  if (owner != 0 && owner != kGmManager) {
    Store32(base, res + kResOwned, 0);
  } else {
    Store32(base, res + kResOwner, kGmManager);
    Store32(base, res + kResOwned, 1);
  }
  Call(G(820C0ED0), ctx, base);
  const uint32_t pack = uint32_t(Call(G(8217AC00), ctx, base, Load32(base, kGmXafPacks), 0x82000BA4));  // INIT.xaf
  Call(G(820C6300), ctx, base, Load32(base, kGmResMgr), pack);
  Call(G(820C0358), ctx, base);
  Call(G(820C03D8), ctx, base);
  Call(G(820C1020), ctx, base);
  Call(G(8217A6B0), ctx, base, Load32(base, kGmXafPacks), pack);
  Call(G(820C10C0), ctx, base);
  res = Load32(base, kGmResMgr);
  if (Load32(base, res + kResOwner) == kGmManager) {
    Store32(base, res + kResOwner, 0);
    Store32(base, res + kResOwned, 0);
  }
  Call(G(821815B8), ctx, base);
}

// (): clears what a scene left in the GlobalManager: the fade, scene objects, effects, sky, lens
// flare, the two big work areas, the model and animation cache indexes, the sound (BGM, sounds,
// sound effects), the post effect, and the engine state. Each part is skipped when not there.
void Native_GlobalManager_ResetSceneState(PPCContext& ctx, u8* base) {
  Frame f(ctx, base, 0x70);
  auto reset = [&](uint32_t at, GuestRef fn) {
    if (const uint32_t p = Load32(base, at)) Call(fn, ctx, base, p);
  };
  const uint32_t gm = kGmManager;
  reset(gm + 0x24, G(8212D0B8));
  reset(gm + 0x114, G(820DCE10));
  if (const uint32_t p = Load32(base, gm + 0xF8)) Call(G(820D8E58), ctx, base, p, 1);
  reset(gm + 0xB4, G(821290D8));
  reset(0x825E1804, G(820CCF28));
  reset(gm + 0x18, G(820C7C50));
  reset(gm + 0x1C, G(820C8450));
  reset(gm + 0x20, G(8212E628));
  reset(gm + 0x8, G(82123498));
  reset(gm + 0xC, G(820D7410));
  if (const uint32_t p = Load32(base, gm + 0xC8)) Call(G(820CB710), ctx, base, p + 8);
  if (const uint32_t p = Load32(base, gm + 0xCC)) Call(G(820CB710), ctx, base, p + 8);
  if (const uint32_t audio = Load32(base, 0x825E2834)) {
    Call(G(8217D5D8), ctx, base, audio);
    Call(G(8217D650), ctx, base, Load32(base, 0x825E2834));
    Call(G(8217D7C8), ctx, base, Load32(base, 0x825E2834));
  }
  if (const uint32_t p = Load32(base, gm + 0xDC)) Store32(base, p, 0);
  Call(G(8217AE00), ctx, base, uint32_t(Call(G(8217ADF0), ctx, base)));
  reset(gm + 0xE4, G(820DDF88));
  if (const uint32_t p = Load32(base, gm + 0x100)) {
    Store32(base, p + 0x0, 0);
    Store32(base, p + 0x8, 0);
    Store32(base, p + 0xC, 0);
    Store32(base, p + 0x10, 0);
    CallPure(G(82209D60), ctx, base, p + 0x14, 0, 0x20);
  }
  reset(gm + 0xF0, G(820D5358));
  reset(gm + 0xE8, G(821F5BC0));
  Call(G(821F49B0), ctx, base, Load32(base, 0x825E89E4));
}

constexpr uint32_t kGmCameraCtrl = 0x825E2118;  // the camera controller*: +20 position, +30 target, +60 shake
// A vector register's 16 bytes: lvx / stvx (the address rounded down to 16), lane 0 first.
void GmCopy16(u8* base, uint32_t to, uint32_t from) {
  to &= ~0xFu;
  from &= ~0xFu;
  for (uint32_t i = 0; i < 16; i += 4) Store32(base, to + i, Load32(base, from + i));
}
void GmStore4(u8* base, uint32_t to, uint32_t a, uint32_t b, uint32_t c, uint32_t d) {
  to &= ~0xFu;
  Store32(base, to, a);
  Store32(base, to + 4, b);
  Store32(base, to + 8, c);
  Store32(base, to + 12, d);
}
uint32_t GmFloatBits(float v) {
  uint32_t u;
  std::memcpy(&u, &v, 4);
  return u;
}
double GmLoadF64(const u8* base, uint32_t a) {
  const uint64_t u = Load64(base, a);
  double d;
  std::memcpy(&d, &u, 8);
  return d;
}

// (out): out = x, y, z of the vector at `at` of the camera controller (through the red zone at
// r1-10, as lvx / stvx / lfs / stfs do).
void GmGetCameraVector(PPCContext& ctx, u8* base, uint32_t at) {
  const uint32_t out = ctx.r3.u32, tmp = ctx.r1.u32 - 0x10;
  GmCopy16(base, tmp, Load32(base, kGmCameraCtrl) + at);
  const float x = LoadF32(base, tmp), y = LoadF32(base, tmp + 4), z = LoadF32(base, tmp + 8);
  StoreF32(base, out + 8, z);
  StoreF32(base, out + 4, y);
  StoreF32(base, out + 0, x);
}
void Native_CameraCtrl_GetPosition(PPCContext& ctx, u8* base) { GmGetCameraVector(ctx, base, 0x20); }
void Native_CameraCtrl_GetTarget(PPCContext& ctx, u8* base) { GmGetCameraVector(ctx, base, 0x30); }
// (?, position): the camera position becomes {x, y, z, 0 (82000CDC)}. Returns 1.
void Native_CameraCtrl_SetPosition(PPCContext& ctx, u8* base) {
  const uint32_t from = ctx.r4.u32;
  const uint32_t w = GmFloatBits(float(K(base, 0x82000CDC)));
  Store32(base, ctx.r1.u32 - 0x10, w);
  GmStore4(base, Load32(base, kGmCameraCtrl) + 0x20, Load32(base, from), Load32(base, from + 4), Load32(base, from + 8), w);
  Ret(ctx, 1);
}

// (view, eye, target): CameraView_Apply, then the view keeps the eye and target vectors at +100
// and +110.
void Native_CameraView_SetAndApply(PPCContext& ctx, u8* base) {
  const uint32_t view = ctx.r3.u32, eye = ctx.r4.u32, target = ctx.r5.u32;
  Frame f(ctx, base, 0x70);
  Call(G(820C5DC0), ctx, base, view, eye, target);
  GmCopy16(base, view + 0x100, eye);
  GmCopy16(base, view + 0x110, target);
}

// (out vector, input, moved*): the stick vector of the input (+10, 16 bytes) and in *moved
// whether one of its x, y, z is not 0. An input that is not the active pad (+120 set, +128 not
// +120 and not [825C0108]) gives the zero vector and *moved = 0.
void Native_Input_StickVector(PPCContext& ctx, u8* base) {
  const uint32_t out = ctx.r3.u32, input = ctx.r4.u32, moved = ctx.r5.u32;
  const uint32_t active = Load32(base, input + 0x120), pad = Load32(base, input + 0x128);
  if (active != 0 && active != pad && pad != Load32(base, 0x825C0108)) {
    const uint32_t zero = GmFloatBits(float(K(base, 0x82000CDC)));
    Store32(base, ctx.r1.u32 - 0x10, zero);
    Store32(base, ctx.r1.u32 - 0xC, zero);
    if (moved != 0) Store32(base, moved, 0);
    GmStore4(base, out, zero, zero, zero, zero);
    return;
  }
  if (moved != 0) {
    const double zero = K(base, 0x82000CDC);
    const bool any = K(base, input + 0x10) != zero || K(base, input + 0x14) != zero || K(base, input + 0x18) != zero;
    Store32(base, moved, any ? 1 : 0);
  }
  GmCopy16(base, out, input + 0x10);
}

// (shake, dt f1): a running camera shake {+0 on, +4 strength, +8 period, +C length, +10 time,
// +14 next change, +20 direction}: at each change +14 += length / period and a new random
// direction (Random_Below(-1) * [82000E54] per axis, rand() after the 2nd and 3rd, normalized).
// The camera's +60 becomes direction * amp, amp = sin(period * t * [E58]) * strength * F32([E60] -
// sin(t * [E68])), t = time / length; past its length the shake ends (+0 = 0) and the offset
// clears when 820C8AC0(params) says so. Then time += dt.
void Native_CameraShake_Update(PPCContext& ctx, u8* base) {
  const uint32_t s = ctx.r3.u32;
  const double dt = ctx.f1.f64;
  Frame f(ctx, base, 0xB0);
  if (LoadS32(base, s) == 0) return;
  const double zero = K(base, 0x82000CDC);
  if (!(K(base, s + 0xC) > zero)) return;
  if (!(K(base, s + 8) > zero)) return;
  const uint32_t params = Load32(base, uint32_t(CallPure(G(820C0038), ctx, base)) + 0xC0);
  const double next = K(base, s + 0x14);
  if (!(K(base, s + 0x10) < next)) {
    const double step = F32(K(base, s + 0xC) / K(base, s + 8));
    StoreF32(base, s + 0x14, float(F32(step + next)));
    const double scale = K(base, 0x82000E54);
    auto random = [&] {
      const uint32_t r = uint32_t(Call(G(82176170), ctx, base, 0xFFFFFFFFu));
      return float(F32(F32(double(r)) * scale));
    };
    StoreF32(base, s + 0x20, random());
    StoreF32(base, s + 0x24, random());
    Call(G(8220A650), ctx, base);
    StoreF32(base, s + 0x28, random());
    Call(G(8220A650), ctx, base);
    Call(G(820C76D0), ctx, base, s + 0x20, s + 0x20);
  }
  const double t = F32(K(base, s + 0x10) / K(base, s + 0xC));
  ctx.f1.f64 = t * GmLoadF64(base, 0x82000E68);
  CallPure(G(8220A460), ctx, base);
  const double fade = F32(GmLoadF64(base, 0x82000E60) - ctx.f1.f64);
  ctx.f1.f64 = (K(base, s + 8) * t) * GmLoadF64(base, 0x82000E58);
  CallPure(G(8220A460), ctx, base);
  const double amp = F32(ctx.f1.f64 * K(base, s + 4) * fade);
  const uint32_t tmp = f.At(0x50);
  StoreF32(base, tmp, float(zero));
  const uint32_t w = Load32(base, tmp);
  const float z = float(K(base, s + 0x28) * amp), x = float(K(base, s + 0x20) * amp), y = float(K(base, s + 0x24) * amp);
  StoreF32(base, tmp, z);
  StoreF32(base, f.At(0x60), x);
  StoreF32(base, f.At(0x64), y);
  GmStore4(base, Load32(base, kGmCameraCtrl) + 0x60, GmFloatBits(x), GmFloatBits(y), GmFloatBits(z), w);
  if (K(base, s + 0x10) > K(base, s + 0xC)) {
    Store32(base, s, 0);
    if (S32(Call(G(820C8AC0), ctx, base, params)) != 0) {
      for (uint32_t at : {0x58u, 0x60u, 0x50u, 0x54u}) StoreF32(base, f.At(at), float(zero));
      GmStore4(base, Load32(base, kGmCameraCtrl) + 0x60, w, w, w, w);
    }
  }
  StoreF32(base, s + 0x10, float(F32(K(base, s + 0x10) + dt)));
}

// What GlobalManager_CreateAll makes, in its order. `line` is the allocator's GlobalManager.cpp
// line (82000CBC); each new object goes to the GlobalManager word `field`.
enum class GmCreate {
  kNew,      // p = alloc; field = p ? ctor(p) : 0
  kNew1,     // the same with ctor(p, 1)
  kRaw,      // field = alloc (no constructor, no test)
  kZero,     // field = p, memset(p, 0, size) when not null
  kByte0,    // field = p, *(u8*)p = 0 when not null
  kInner10,  // field = p, ctor(p + 10) when not null (the lens flare)
  kWords0,   // field = p, its 6 doublewords zeroed when not null
  kBlock100, // field = p, words +0, +8, +C, +10 zeroed and memset(p + 14, 0, 20) when not null
  kGet,      // field = fn() (a singleton's create; no allocation)
};
struct GmCreateStep {
  GmCreate how;
  uint32_t field;  // GlobalManager offset
  uint32_t size;
  uint32_t line;
  GuestRef fn;
};
const GmCreateStep kGmCreateSteps[] = {
    {GmCreate::kNew, 0x0, 0x140, 0xF6, G(820C70A0)},       // input
    {GmCreate::kNew, 0x14, 0x130, 0xF7, G(823A73A8)},      // camera view (constructor empty)
    {GmCreate::kGet, 0x4, 0, 0, G(820C0A18)},              // the 825E17FC singleton
    {GmCreate::kNew1, 0x2C, 0x30, 0xFD, G(820C3020)},      // description tables
    {GmCreate::kNew1, 0x30, 0x30, 0xFE, G(820C3020)},
    {GmCreate::kNew1, 0x34, 0x2C, 0xFF, G(820C3110)},
    {GmCreate::kNew1, 0x38, 0x2C, 0x100, G(820C3110)},
    {GmCreate::kNew1, 0x3C, 0x30, 0x101, G(820C3020)},
    {GmCreate::kNew1, 0x40, 0x30, 0x102, G(820C3020)},
    {GmCreate::kNew1, 0x44, 0x2C, 0x103, G(820C3110)},
    {GmCreate::kNew1, 0x70, 0x30, 0x104, G(820C3020)},
    {GmCreate::kNew1, 0x48, 0x2C, 0x108, G(820C3110)},     // 10 domain tables +48..+6C (a loop)
    {GmCreate::kNew1, 0x4C, 0x2C, 0x108, G(820C3110)},
    {GmCreate::kNew1, 0x50, 0x2C, 0x108, G(820C3110)},
    {GmCreate::kNew1, 0x54, 0x2C, 0x108, G(820C3110)},
    {GmCreate::kNew1, 0x58, 0x2C, 0x108, G(820C3110)},
    {GmCreate::kNew1, 0x5C, 0x2C, 0x108, G(820C3110)},
    {GmCreate::kNew1, 0x60, 0x2C, 0x108, G(820C3110)},
    {GmCreate::kNew1, 0x64, 0x2C, 0x108, G(820C3110)},
    {GmCreate::kNew1, 0x68, 0x2C, 0x108, G(820C3110)},
    {GmCreate::kNew1, 0x6C, 0x2C, 0x108, G(820C3110)},
    {GmCreate::kNew1, 0x74, 0x38, 0x10A, G(820C4628)},     // characters
    {GmCreate::kNew1, 0x78, 0x28, 0x10B, G(820C4088)},     // abilities
    {GmCreate::kNew1, 0x7C, 0x28, 0x10C, G(820C4128)},     // skills
    {GmCreate::kNew1, 0x80, 0x28, 0x10D, G(820C41B0)},     // things
    {GmCreate::kNew1, 0x84, 0x5C, 0x10E, G(820C4248)},     // items
    {GmCreate::kNew1, 0x88, 0x5C, 0x10F, G(820C42E0)},     // equipment
    {GmCreate::kNew1, 0x8C, 0x28, 0x110, G(820C4378)},     // legions
    {GmCreate::kNew1, 0x90, 0x28, 0x111, G(820C4408)},     // domains
    {GmCreate::kNew1, 0x94, 0x30, 0x113, G(820C3800)},     // mission text: only when +94 is null
    {GmCreate::kNew1, 0xAC, 0x30, 0x115, G(820C1F98)},     // roster
    {GmCreate::kGet, 0, 0, 0, G(821F4B50)},                // (no result kept)
    {GmCreate::kNew, 0xE8, 0x20, 0x11A, G(821F5B98)},
    {GmCreate::kNew, 0xEC, 0x20, 0x11B, G(821F5B98)},
    {GmCreate::kZero, 0x8, 0x1400, 0x11D, {}},
    {GmCreate::kZero, 0xC, 0xA00, 0x11E, {}},
    {GmCreate::kNew, 0x10, 0xB8, 0x11F, G(820C7A08)},      // ease curves
    {GmCreate::kRaw, 0xB4, 0x7C, 0x120, {}},               // battle map data
    {GmCreate::kByte0, 0xB0, 1, 0x121, {}},
    {GmCreate::kZero, 0xC0, 0x3834, 0x122, {}},            // parameters
    {GmCreate::kNew, 0xC4, 0x6B80, 0x123, G(820CA848)},    // progress
    {GmCreate::kNew1, 0xC8, 0x30, 0x125, G(820C2808)},     // model cache
    {GmCreate::kNew1, 0xCC, 0x30, 0x126, G(820C28B0)},     // animation cache
    {GmCreate::kNew1, 0xD0, 0x30, 0x127, G(820C2958)},     // weapon curve cache
    {GmCreate::kNew1, 0x98, 0xBE0, 0x129, G(820D4B28)},    // motions
    {GmCreate::kNew1, 0x9C, 0xF8, 0x12A, G(82122E80)},     // states
    {GmCreate::kNew1, 0xA0, 0x988, 0x12B, G(8212ECC8)},    // state traits
    {GmCreate::kNew1, 0xA4, 0x168, 0x12C, G(820D9D48)},    // level-up curves
    {GmCreate::kNew1, 0xA8, 0x2C, 0x12E, G(820C31E8)},     // battle dialogue
    {GmCreate::kRaw, 0x18, 0xC, 0x130, {}},                // sky
    {GmCreate::kInner10, 0x1C, 0x40, 0x131, G(820C8098)},  // lens flare
    {GmCreate::kRaw, 0x20, 0x40, 0x132, {}},
    {GmCreate::kNew, 0x24, 0x180, 0x133, G(8212D368)},     // fade
    {GmCreate::kWords0, 0x28, 0x30, 0x134, {}},
    {GmCreate::kGet, 0xB8, 0, 0, G(82130688)},             // 825E211C
    {GmCreate::kGet, 0xBC, 0, 0, G(82131750)},             // 825E2120
    {GmCreate::kNew, 0xE0, 0x190, 0x139, G(823A73A8)},
    {GmCreate::kGet, 0xD4, 0, 0, G(820CD738)},             // effects (825E1804)
    {GmCreate::kNew, 0xD8, 0xA0, 0x13C, G(820D3F40)},      // stage objects
    {GmCreate::kNew, 0xDC, 0x24, 0x13D, G(823A73A8)},
    {GmCreate::kNew, 0xE4, 0x9D0, 0x13E, G(820DDFE0)},     // lights
    {GmCreate::kNew, 0xF0, 0x10F8, 0x140, G(820D58C8)},    // dialogues
    {GmCreate::kNew, 0xF4, 0x38, 0x142, G(820D92D8)},      // dialogue table
    {GmCreate::kNew, 0xF8, 0x57C, 0x143, G(820D8CA8)},     // message boxes
    {GmCreate::kGet, 0xFC, 0, 0, G(820C0A88)},             // loader thread (825E1800)
    {GmCreate::kBlock100, 0x100, 0x34, 0x145, {}},
    {GmCreate::kNew, 0x104, 0x124, 0x148, G(820DA0A0)},
    {GmCreate::kNew, 0x108, 8, 0x149, G(82206E60)},        // BGM
    {GmCreate::kNew, 0x114, 0x304, 0x14A, G(820DCAD8)},    // icons
    {GmCreate::kGet, 0x10C, 0, 0, G(82160308)},            // 825E21FC
    {GmCreate::kGet, 0x110, 0, 0, G(82181450)},            // rich presence
    {GmCreate::kGet, 0, 0, 0, G(8212FAF8)},                // (no result kept)
};
// (): creates everything the GlobalManager owns (kGmCreateSteps), then initializes the camera
// view, resets the input, runs +20's init and 820DEF68, and normalizes the 6 weight tables of 6
// entries at 825C01A0 (0x18 bytes each).
void Native_GlobalManager_CreateAll(PPCContext& ctx, u8* base) {
  Frame f(ctx, base, 0x80);
  constexpr uint32_t file = 0x82000CBC;  // ".\Module\GlobalManager.cpp"
  auto alloc = [&](uint32_t size, uint32_t line) {
    return uint32_t(CallPtr(ctx, base, Load32(base, kGmAllocator), size, 0, file, line));
  };
  for (const GmCreateStep& s : kGmCreateSteps) {
    const uint32_t field = kGmManager + s.field;
    if (s.how == GmCreate::kGet) {
      const uint32_t v = uint32_t(Call(s.fn, ctx, base));
      if (s.field != 0) Store32(base, field, v);
      continue;
    }
    if (s.field == 0x94 && Load32(base, field) != 0) continue;
    const uint32_t p = alloc(s.size, s.line);
    uint32_t v = p;
    switch (s.how) {
      case GmCreate::kNew: v = p != 0 ? uint32_t(Call(s.fn, ctx, base, p)) : 0; break;
      case GmCreate::kNew1: v = p != 0 ? uint32_t(Call(s.fn, ctx, base, p, 1)) : 0; break;
      case GmCreate::kRaw: break;
      case GmCreate::kZero:
        if (p != 0) CallPure(G(82209D60), ctx, base, p, 0, s.size);
        break;
      case GmCreate::kByte0:
        if (p != 0) Store8(base, p, 0);
        break;
      case GmCreate::kInner10:
        if (p != 0) Call(s.fn, ctx, base, p + 0x10);
        break;
      case GmCreate::kWords0:
        if (p != 0)
          for (uint32_t i = 0; i < 0x30; i += 8) Store64(base, p + i, 0);
        break;
      case GmCreate::kBlock100:
        if (p != 0) {
          Store32(base, p + 0x0, 0);
          Store32(base, p + 0x8, 0);
          Store32(base, p + 0xC, 0);
          Store32(base, p + 0x10, 0);
          CallPure(G(82209D60), ctx, base, p + 0x14, 0, 0x20);
        }
        break;
      case GmCreate::kGet: break;
    }
    Store32(base, field, v);
  }
  if (const uint32_t view = Load32(base, kGmManager + 0x14)) Call(G(820C5BE8), ctx, base, view);
  if (const uint32_t input = Load32(base, kGmManager)) Call(G(820C7018), ctx, base, input);
  if (const uint32_t p = Load32(base, kGmManager + 0x20)) Call(G(8212E5E0), ctx, base, p);
  Call(G(820DEF68), ctx, base);
  for (uint32_t w = 0x825C01A0; w != 0x825C0230; w += 0x18) Call(G(82174808), ctx, base, 6, w);
}

// What GlobalManager_DestroyAll does, in its order: each entry tests the word at `at`; when it is
// not null, destroys it and clears `clear` (the same word, except for the two camera objects,
// whose GlobalManager copies at +B8 / +BC are cleared). Every `at` is re-read: the destructors may
// change other fields.
enum class GmDestroy { kCall, kFree, kDelete, kNoArg, kAlways };
struct GmDestroyStep {
  GmDestroy how;   // kCall fn(p), kFree allocator free(p), kDelete p vt[0](), kNoArg fn(), kAlways fn() untested
  uint32_t at;     // the pointer's address
  GuestRef fn;
  uint32_t clear;  // the word cleared afterwards (0: `at`)
};
constexpr uint32_t Gm(uint32_t offset) { return 0x825E16E0 + offset; }
const GmDestroyStep kGmDestroySteps[] = {
    {GmDestroy::kAlways, 0, G(8212FE48), 0},
    {GmDestroy::kAlways, 0, G(820DE3E8), 0},
    {GmDestroy::kAlways, 0, G(820DEFD8), 0},
    {GmDestroy::kCall, Gm(0x114), G(820C18F8), 0},  // icons
    {GmDestroy::kCall, Gm(0x104), G(82144310), 0},
    {GmDestroy::kFree, Gm(0x108), {}, 0},
    {GmDestroy::kCall, Gm(0x10C), G(82160458), 0},
    {GmDestroy::kCall, Gm(0x110), G(821812F8), 0},  // rich presence
    {GmDestroy::kCall, Gm(0x100), G(820C2610), 0},
    {GmDestroy::kDelete, Gm(0xFC), {}, 0},
    {GmDestroy::kCall, Gm(0xF8), G(820C1940), 0},   // message boxes
    {GmDestroy::kCall, Gm(0xF4), G(820C1988), 0},   // dialogue table
    {GmDestroy::kCall, Gm(0xF0), G(820C19D0), 0},   // dialogues
    {GmDestroy::kCall, Gm(0xD8), G(820C1A18), 0},   // stage objects
    {GmDestroy::kNoArg, Gm(0xD4), G(820CD800), 0},  // effects (FxManager_Destroy frees 825E1804)
    {GmDestroy::kCall, Gm(0xE0), G(820C1C60), 0},
    {GmDestroy::kCall, Gm(0xDC), G(820C1C60), 0},
    {GmDestroy::kCall, Gm(0xE4), G(820C1A60), 0},   // lights
    {GmDestroy::kCall, Gm(0x18), G(820C1AA8), 0},   // sky
    {GmDestroy::kCall, Gm(0x1C), G(820C1AF0), 0},   // lens flare
    {GmDestroy::kCall, Gm(0x20), G(820C1B40), 0},
    {GmDestroy::kFree, Gm(0x24), {}, 0},
    {GmDestroy::kFree, Gm(0x28), {}, 0},
    {GmDestroy::kFree, Gm(0x8), {}, 0},
    {GmDestroy::kFree, Gm(0xC), {}, 0},
    {GmDestroy::kFree, Gm(0x10), {}, 0},
    {GmDestroy::kCall, Gm(0xA8), G(820C4580), 0},   // battle dialogue
    {GmDestroy::kCall, Gm(0x9C), G(820C3FD0), 0},   // states
    {GmDestroy::kCall, Gm(0xA0), G(820C5530), 0},   // state traits
    {GmDestroy::kCall, Gm(0xA4), G(820C4700), 0},   // level-up curves
    {GmDestroy::kCall, Gm(0x98), G(820C4538), 0},   // motions
    {GmDestroy::kCall, Gm(0xE8), G(820C1B88), 0},
    {GmDestroy::kCall, Gm(0xEC), G(820C1B88), 0},
    {GmDestroy::kAlways, 0, G(821F5858), 0},
    {GmDestroy::kCall, 0x825E211C, G(820C1C60), Gm(0xB8)},
    {GmDestroy::kCall, 0x825E2120, G(820C1C60), Gm(0xBC)},
    {GmDestroy::kCall, Gm(0x2C), G(820C2658), 0},   // description tables +2C..+44
    {GmDestroy::kCall, Gm(0x30), G(820C2658), 0},
    {GmDestroy::kCall, Gm(0x34), G(820C2658), 0},
    {GmDestroy::kCall, Gm(0x38), G(820C2658), 0},
    {GmDestroy::kCall, Gm(0x3C), G(820C2658), 0},
    {GmDestroy::kCall, Gm(0x40), G(820C2658), 0},
    {GmDestroy::kCall, Gm(0x44), G(820C2658), 0},
    {GmDestroy::kCall, Gm(0x48), G(820C2658), 0},   // the 10 domain tables +48..+6C (a loop)
    {GmDestroy::kCall, Gm(0x4C), G(820C2658), 0},
    {GmDestroy::kCall, Gm(0x50), G(820C2658), 0},
    {GmDestroy::kCall, Gm(0x54), G(820C2658), 0},
    {GmDestroy::kCall, Gm(0x58), G(820C2658), 0},
    {GmDestroy::kCall, Gm(0x5C), G(820C2658), 0},
    {GmDestroy::kCall, Gm(0x60), G(820C2658), 0},
    {GmDestroy::kCall, Gm(0x64), G(820C2658), 0},
    {GmDestroy::kCall, Gm(0x68), G(820C2658), 0},
    {GmDestroy::kCall, Gm(0x6C), G(820C2658), 0},
    {GmDestroy::kCall, Gm(0x94), G(820C1BD0), 0},   // mission text
    {GmDestroy::kCall, Gm(0x70), G(820C2658), 0},   // UI strings
    {GmDestroy::kCall, Gm(0x74), G(820C4748), 0},   // characters
    {GmDestroy::kCall, Gm(0x78), G(820C4580), 0},   // tables +78..+90
    {GmDestroy::kCall, Gm(0x7C), G(820C4580), 0},
    {GmDestroy::kCall, Gm(0x80), G(820C4580), 0},
    {GmDestroy::kCall, Gm(0x84), G(820C4580), 0},
    {GmDestroy::kCall, Gm(0x88), G(820C4580), 0},
    {GmDestroy::kCall, Gm(0x8C), G(820C4580), 0},
    {GmDestroy::kCall, Gm(0x90), G(820C4580), 0},
    {GmDestroy::kFree, Gm(0xB0), {}, 0},
    {GmDestroy::kCall, Gm(0xB4), G(820C1C18), 0},   // battle map
    {GmDestroy::kCall, Gm(0xAC), G(820C26A0), 0},   // roster
    {GmDestroy::kFree, Gm(0xC0), {}, 0},            // parameters
    {GmDestroy::kFree, Gm(0xC4), {}, 0},
    {GmDestroy::kCall, Gm(0xC8), G(820C2EF0), 0},   // model cache
    {GmDestroy::kCall, Gm(0xCC), G(820C26E8), 0},   // animation cache
    {GmDestroy::kCall, Gm(0xD0), G(820C2730), 0},   // weapon curve cache
    {GmDestroy::kDelete, Gm(0x4), {}, 0},
    {GmDestroy::kCall, Gm(0x14), G(820C1C60), 0},   // camera view
};
// (): destroys everything GlobalManager_CreateAll made (see kGmDestroySteps); last the input
// object at +0 (its empty 823A73A8, then PlainObject_Destroy).
void Native_GlobalManager_DestroyAll(PPCContext& ctx, u8* base) {
  Frame f(ctx, base, 0x70);
  for (const GmDestroyStep& s : kGmDestroySteps) {
    if (s.how == GmDestroy::kAlways) {
      Call(s.fn, ctx, base);
      continue;
    }
    const uint32_t p = Load32(base, s.at);
    if (p == 0) continue;
    switch (s.how) {
      case GmDestroy::kCall: Call(s.fn, ctx, base, p); break;
      case GmDestroy::kFree: CallPtr(ctx, base, Load32(base, kGmAllocator + 4), p); break;
      case GmDestroy::kDelete: CallVirtual(ctx, base, p, 0); break;
      case GmDestroy::kNoArg: Call(s.fn, ctx, base); break;
      case GmDestroy::kAlways: break;
    }
    Store32(base, s.clear != 0 ? s.clear : s.at, 0);
  }
  if (const uint32_t input = Load32(base, kGmManager)) {
    Call(G(823A73A8), ctx, base, input);
    Call(G(820C1C60), ctx, base, Load32(base, kGmManager));
    Store32(base, kGmManager, 0);
  }
}

// ---- Drawing (round 2) ---------------------------------------------------------------------------
// A guest call with its registers already set in ctx; the integer registers in `ints` (bit 0 = r3)
// and the float registers in `floats` (bit 0 = f1) are the ones compared in a replay.
uint64_t CallSet(GuestRef fn, PPCContext& ctx, u8* base, uint32_t ints, uint32_t floats) {
  return GuestCall(fn.address, fn.fn, ctx, base, ints, floats);
}

constexpr uint32_t kDraw2DQuad = 0x825E2768;      // 4 vertices of 0x18 bytes: x y z colour u v
constexpr uint32_t kDraw2DQuadTint = 0x825E2708;  // the same, with the colours set per call
constexpr uint32_t kDraw2DIndices = 0x825C0A14;   // 6 indices, two triangles
constexpr uint32_t kFloatOne = 0x82000CEC, kFloatZero = 0x82000CDC;

// Draw2D_DrawTextShadowed(text, -, -, string, align, colour, shadow colour; f1 x, f2 y): Text_Draw
// one pixel right and down in the shadow colour, then at x, y in the colour. The second call
// passes r4 and r5 as the first left them, like the original.
void Native_Draw2D_DrawTextShadowed(PPCContext& ctx, u8* base) {
  const PPCContext in = ctx;
  Frame f(ctx, base, 0xE0);
  const double one = K(base, kFloatOne);
  ctx.r8.u64 = in.r9.u64;
  ctx.f1.f64 = F32(in.f1.f64 + one);
  ctx.f2.f64 = F32(in.f2.f64 + one);
  CallSet(G(821788B8), ctx, base, 0x39, 3);
  ctx.r3.u64 = in.r3.u64;
  ctx.r6.u64 = in.r6.u64;
  ctx.r7.u64 = in.r7.u64;
  ctx.r8.u64 = in.r8.u64;
  ctx.f1.f64 = in.f1.f64;
  ctx.f2.f64 = in.f2.f64;
  ctx.f3.f64 = in.f3.f64;
  ctx.f4.f64 = in.f4.f64;
  ctx.f5.f64 = in.f5.f64;
  ctx.f6.f64 = in.f6.f64;
  ctx.f7.f64 = in.f7.f64;
  ctx.f8.f64 = in.f8.f64;
  CallSet(G(821788B8), ctx, base, 0x39, 3);
}

// Draw2D_Destructor(draw2d): releases each node's texture (list +48, texture +C), destroys the
// node list (+3C) and clears the singleton [825E17FC].
void Native_Draw2D_Destructor(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  Frame f(ctx, base, 0x70);
  Store32(base, self, 0x8200697C);
  for (uint32_t node = Load32(base, self + 0x48); node != 0; node = Load32(base, node))
    Call(G(821E08F8), ctx, base, Load32(base, node + 0xC));
  Store32(base, self + 0x3C, 0x820067C4);
  Call(G(82178860), ctx, base, self + 0x3C);
  Store32(base, self, 0x8200697C);
  Store32(base, 0x825E17FC, 0);
}

// Draw2D_SetTexture(draw2d, id): selects a texture by id: a node of the list +48 ({next, -, id,
// texture, width, height}), else id 1 the texture +4 (size +8, +C), id 7 the texture +10 (size
// +14, +18; +1C cleared after it is set), id 0 or another none (another: size 1 x 1). The size goes
// to +20/+24 and the texture to +1C; the texture is set on stage 0. Returns the setter's result.
void Native_Draw2D_SetTexture(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32, id = ctx.r4.u32;
  Frame f(ctx, base, 0x60);
  uint32_t texture = 0;
  bool found = false;
  for (uint32_t node = Load32(base, self + 0x48); node != 0; node = Load32(base, node))
    if (Load32(base, node + 8) == id) {
      const uint32_t e = node + 8;
      Store32(base, self + 0x20, Load32(base, e + 8));
      texture = Load32(base, e + 4);
      Store32(base, self + 0x24, Load32(base, e + 0xC));
      found = true;
      break;
    }
  if (!found) {
    if (id == 1) {
      Store32(base, self + 0x20, Load32(base, self + 8));
      texture = Load32(base, self + 4);
      Store32(base, self + 0x24, Load32(base, self + 0xC));
    } else if (id == 7) {
      Store32(base, self + 0x20, Load32(base, self + 0x14));
      Store32(base, self + 0x24, Load32(base, self + 0x18));
      Call(G(821DFFE8), ctx, base, Load32(base, self + 0x10), 0);
      Store32(base, self + 0x1C, 0);
      return;
    } else if (id != 0) {
      const uint32_t one = Load32(base, kFloatOne);
      Store32(base, self + 0x20, one);
      Store32(base, self + 0x24, one);
    }
  }
  Store32(base, self + 0x1C, texture);
  Call(G(821DFFE8), ctx, base, texture, 0);
}

// The quad's four corners: x, y, z (the float 82000CDC) at +0/+4/+8 of each 0x18-byte vertex.
void Draw2DCorners(u8* base, uint32_t quad, double x0, double y0, double x1, double y1) {
  const uint32_t z = Load32(base, kFloatZero);
  const double xs[4] = {x0, x1, x0, x1}, ys[4] = {y0, y0, y1, y1};
  for (uint32_t i = 0; i < 4; ++i) {
    StoreF32(base, quad + i * 0x18, float(xs[i]));
    StoreF32(base, quad + i * 0x18 + 4, float(ys[i]));
    Store32(base, quad + i * 0x18 + 8, z);
  }
}
void Draw2DDrawQuad(PPCContext& ctx, u8* base, uint32_t quad) {
  Call(G(821E0128), ctx, base, 4, 2, quad, 4, kDraw2DIndices, 6);
}

// Draw2D_DrawSprite / _DrawSpriteTinted(draw2d, texture id; f1 u, f2 v, f3 uw, f4 vh in texels,
// f5 x, f6 y, f7 w, f8 h): sets the texture, then the quad (the tinted one keeps the colours set
// in 825E2708) with u/v divided by the texture's size, drawn.
void Draw2DSprite(PPCContext& ctx, u8* base, uint32_t quad) {
  const uint32_t self = ctx.r3.u32;
  const double u = ctx.f1.f64, v = ctx.f2.f64, uw = ctx.f3.f64, vh = ctx.f4.f64, x = ctx.f5.f64, y = ctx.f6.f64,
               w = ctx.f7.f64, h = ctx.f8.f64;
  Frame f(ctx, base, 0xB0);
  Call(G(82178D18), ctx, base, self, ctx.r4.u64);
  const double v1 = F32(v + vh), u1 = F32(u + uw), y1 = F32(y + h), x1 = F32(x + w);
  const double one = K(base, kFloatOne);
  const double su = F32(one / K(base, self + 0x20)), sv = F32(one / K(base, self + 0x24));
  Draw2DCorners(base, quad, x, y, x1, y1);
  const double u0 = F32(su * u), u1s = F32(u1 * su), v0 = F32(sv * v), v1s = F32(v1 * sv);
  const double us[4] = {u0, u1s, u0, u1s}, vs[4] = {v0, v0, v1s, v1s};
  for (uint32_t i = 0; i < 4; ++i) {
    StoreF32(base, quad + i * 0x18 + 0x10, float(us[i]));
    StoreF32(base, quad + i * 0x18 + 0x14, float(vs[i]));
  }
  Draw2DDrawQuad(ctx, base, quad);
}
void Native_Draw2D_DrawSprite(PPCContext& ctx, u8* base) { Draw2DSprite(ctx, base, kDraw2DQuad); }
void Native_Draw2D_DrawSpriteTinted(PPCContext& ctx, u8* base) { Draw2DSprite(ctx, base, kDraw2DQuadTint); }

// Draw2D_FillRectGradientH / V(draw2d, -, -, -, -, colour 1, colour 2; f1 x, f2 y, f3 w, f4 h):
// no texture, the quad 825E2708 with colour 1 on the left (top) and colour 2 on the right
// (bottom), drawn.
void Draw2DFill(PPCContext& ctx, u8* base, bool vertical) {
  const uint32_t self = ctx.r3.u32, c1 = ctx.r8.u32, c2 = ctx.r9.u32;
  const double x = ctx.f1.f64, y = ctx.f2.f64, w = ctx.f3.f64, h = ctx.f4.f64;
  Frame f(ctx, base, 0xC0);
  Call(G(82178D18), ctx, base, self, 0);
  const uint32_t quad = kDraw2DQuadTint;
  Draw2DCorners(base, quad, x, y, F32(x + w), F32(y + h));
  const uint32_t colors[4] = {c1, vertical ? c1 : c2, vertical ? c2 : c1, c2};
  for (uint32_t i = 0; i < 4; ++i) Store32(base, quad + i * 0x18 + 0xC, colors[i]);
  Draw2DDrawQuad(ctx, base, quad);
}
void Native_Draw2D_FillRectGradientH(PPCContext& ctx, u8* base) { Draw2DFill(ctx, base, false); }
void Native_Draw2D_FillRectGradientV(PPCContext& ctx, u8* base) { Draw2DFill(ctx, base, true); }

// Draw2D_DrawNumber(draw2d, texture id, -, -, -, -, -, number; f1 u, f2 v, f3 digit uw, f4 vh,
// f5 the digits' u step, f6 x, f7 y, f8 w, f9 h, f10 spacing; stack: +74 plain sprites, +84
// left-aligned, +8C passed on): the number's digits as sprites of a digit strip ('-' is the
// glyph after 9, 0x3E - '0'), right-aligned at x unless +84. A negative w or h (or NaN h) uses
// the texel size instead.
void Native_Draw2D_DrawNumber(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32, id = ctx.r4.u32, entry = ctx.r1.u32;
  const int32_t number = S32(ctx.r10.u64);
  const double u = ctx.f1.f64, v = ctx.f2.f64, uw = ctx.f3.f64, vh = ctx.f4.f64, step = ctx.f5.f64, y = ctx.f7.f64;
  double x = ctx.f6.f64, w = ctx.f8.f64, h = ctx.f9.f64, spacing = ctx.f10.f64;
  Frame f(ctx, base, 0x120);
  const double zero = K(base, kFloatZero);
  if (w < zero || !(h >= zero)) {
    w = uw;
    h = vh;
  }
  const double advance = F32(w + spacing);
  const uint32_t text = f.At(0x80);
  CallPure(G(82209E00), ctx, base, text, 0x820017BC, ctx.r10.u64);  // "%d"
  const int32_t len = int32_t(GlobalStrlen(base, text));
  if (number < 0) Store8(base, text, 0x3E);
  if (LoadS32(base, entry + 0x84) == 0) {
    const double n = double(float(double(int64_t(len))));
    x = F32(x - double(float(std::fma(n, advance, -spacing))));
  }
  for (int32_t i = 0; i < len; ++i) {
    const uint32_t pass = Load32(base, entry + 0x8C);
    const double cell = F32(uw + step);
    const int64_t digit = int64_t(int8_t(Load8(base, text + uint32_t(i)))) - 0x30;
    const bool plain = LoadS32(base, entry + 0x74) != 0;
    Store32(base, f.At(0x64), pass);
    ctx.f1.f64 = double(float(std::fma(double(float(double(digit))), cell, u)));
    ctx.f2.f64 = v;
    ctx.f3.f64 = uw;
    ctx.f4.f64 = vh;
    ctx.f5.f64 = x;
    ctx.f6.f64 = y;
    ctx.f7.f64 = w;
    ctx.f8.f64 = h;
    CallF(plain ? G(82178E08) : G(82178F28), ctx, base, 0xFF, self, id);
    x = F32(advance + x);
  }
}

constexpr uint32_t kD3DDevice = 0x825E86D8;

// LensFlare_Draw(flare, x, y, width, height, hidden): unless disabled (+20), draws the flare's
// elements (+2C, +24 of 16 bytes: texture, size (times width), position along the line from the
// light at x, y through the screen centre, colour) as additive quads. Their alpha is the element's
// times a fade (+0 near the edge to +4 at the centre; how far the light is outside the screen over
// +8 times the height), at most the float at 82001998, and 0 when `hidden`. The render states are
// put back afterwards.
void Native_LensFlare_Draw(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  const int32_t x = S32(ctx.r4.u64), y = S32(ctx.r5.u64), width = S32(ctx.r6.u64), height = S32(ctx.r7.u64);
  const int32_t hidden = S32(ctx.r8.u64);
  Frame f(ctx, base, 0x1B0);
  if (LoadS32(base, self + 0x20) != 0) return;
  const uint32_t saved[5][2] = {{0x28, 0x64}, {0x30, 0x5C}, {0x48, 0x60}, {0x4C, 0x68}, {0x3C, 0x58}};
  for (const auto& s : saved) Call(G(820CD020), ctx, base, s[0], f.At(s[1]));
  auto device = [&]() { return Load32(base, kD3DDevice); };
  Call(G(82187588), ctx, base, device(), 0);
  Call(G(821875C8), ctx, base, device(), 0);
  Call(G(82187018), ctx, base, device(), 6);
  Call(G(821870A8), ctx, base, device(), 1);
  Call(G(82186EF8), ctx, base, device(), 1);
  Call(G(821E0300), ctx, base, 0, 0);
  auto to_float = [](int32_t v) { return double(float(double(int64_t(v)))); };
  auto sub = [](int32_t a, int32_t b) { return int32_t(uint32_t(a) - uint32_t(b)); };  // 32-bit wrap
  auto add = [](int32_t a, int32_t b) { return int32_t(uint32_t(a) + uint32_t(b)); };
  const int32_t out_x = x < 0 ? sub(0, x) : (x > width ? sub(x, width) : 0);
  const int32_t out_y = y < 0 ? sub(0, y) : (y > height ? sub(y, height) : 0);
  const int32_t out = out_x > out_y ? out_x : out_y;
  double fade = to_float(out);
  const double limit = F32(K(base, self + 8) * to_float(height));
  if (fade > limit) fade = limit;
  fade = F32(fade / limit);
  const double near = K(base, self), span = F32(K(base, self + 4) - near);
  const int32_t cx = width / 2, cy = height / 2;
  const int32_t dx = sub(cx, x), dy = sub(cy, y);
  const double one = K(base, kFloatOne);
  const double alpha_scale = F32(std::fma(F32(one - fade), span, near));
  const uint32_t quad = f.At(0x80);
  CallPure(G(82209D60), ctx, base, quad, 0, 0x60);
  const uint32_t first = Load32(base, self + 0x2C);
  const uint32_t end = first + (Load32(base, self + 0x24) << 4);
  if (first != end) {
    const double zero = K(base, kFloatZero), alpha_max = K(base, 0x82001998), half = K(base, 0x82000E0C);
    const uint32_t zero_bits = Load32(base, kFloatZero), one_bits = Load32(base, kFloatOne);
    for (uint32_t e = first; e != end; e += 0x10) {
      const uint32_t texture = Load32(base, e);
      if (texture == 0) continue;
      const double position = K(base, e + 8);
      const double size = F32(K(base, e + 4) * to_float(width));
      const double px = F32(-std::fma(to_float(dx), position, -to_float(cx)));
      const double py = F32(-std::fma(to_float(dy), position, -to_float(cy)));
      const double half_size = F32(size * half);
      double alpha = F32(to_float(int32_t(Load8(base, e + 0xC))) * alpha_scale);
      const int32_t ix = MainToInt32(px), iy = MainToInt32(py), ih = MainToInt32(half_size);
      if (alpha > alpha_max) alpha = alpha_max;
      if (!(alpha >= zero)) alpha = zero;
      if (hidden != 0 && LoadS32(base, self + 0x24) != 0) alpha = zero;
      const uint32_t a = uint32_t(uint8_t(ToInt64TowardZero(alpha)));
      const uint32_t color = (a << 24) | (Load32(base, e + 0xC) & 0xFFFFFF);
      const double x0 = to_float(sub(ix, ih)), x1 = to_float(add(ih, ix)), y0 = to_float(sub(iy, ih)), y1 = to_float(add(ih, iy));
      const double xs[4] = {x0, x0, x1, x1}, ys[4] = {y0, y1, y0, y1};
      const bool us[4] = {false, false, true, true}, vs[4] = {false, true, false, true};
      for (uint32_t i = 0; i < 4; ++i) {
        const uint32_t vtx = quad + i * 0x18;
        StoreF32(base, vtx, float(xs[i]));
        StoreF32(base, vtx + 4, float(ys[i]));
        Store32(base, vtx + 8, zero_bits);
        Store32(base, vtx + 0xC, color);
        Store32(base, vtx + 0x10, us[i] ? one_bits : zero_bits);
        Store32(base, vtx + 0x14, vs[i] ? one_bits : zero_bits);
      }
      Call(G(821DFFE8), ctx, base, texture, 0);
      Call(G(82188910), ctx, base, device(), 0, 1);
      Call(G(82188768), ctx, base, device(), 0, 1);
      Call(G(821E0030), ctx, base, 6, 2, quad, 4);
    }
  }
  Call(G(82187588), ctx, base, device(), Load32(base, f.At(0x64)));
  Call(G(821875C8), ctx, base, device(), Load32(base, f.At(0x5C)));
  Call(G(82187018), ctx, base, device(), Load32(base, f.At(0x60)));
  Call(G(821870A8), ctx, base, device(), Load32(base, f.At(0x68)));
  Call(G(82186EF8), ctx, base, device(), Load32(base, f.At(0x58)));
}

constexpr uint32_t kAppRoot = 0x825E2484;  // +134 the camera, +13C the frame's scene object

// LoadingScreen_DrawGlobalLayer(screen): advances the timer (+1C), which returns the seconds. The first time
// it finds the "Global" scene's node (82001BC4) and keeps it (+A78) with its colour bytes
// (+A7C..+A7F). Later it draws it: the icon animated, the colour set (vtable +54) with the alpha
// times the fade (+A80), then the node drawn.
void Native_LoadingScreen_DrawGlobalLayer(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  Frame f(ctx, base, 0x80);
  Call(G(821DE438), ctx, base, self + 0x1C);
  const double seconds = ctx.f1.f64;  // the timer's result: the time since the last frame
  if (Load32(base, self + 0xA78) == 0) {
    const uint32_t gm = uint32_t(CallPure(G(820C0038), ctx, base));
    const uint32_t scene = uint32_t(Call(G(821F5B20), ctx, base, Load32(base, gm + 0xEC), 0x82000B38));  // "Global"
    const uint32_t node = uint32_t(Call(G(821F64F0), ctx, base, scene, 0x82001BC4));
    Store32(base, self + 0xA78, node);
    Store8(base, self + 0xA7D, Load8(base, node + 0x41));
    Store8(base, self + 0xA7E, Load8(base, node + 0x42));
    Store8(base, self + 0xA7F, Load8(base, node + 0x43));
    Store8(base, self + 0xA7C, Load8(base, node + 0x40));
    return;
  }
  Call(G(82186EF8), ctx, base, Load32(base, kD3DDevice), 1);
  ctx.f1.f64 = seconds;
  CallF(G(82179C40), ctx, base, 1, self);
  const double alpha = F32(double(float(double(int64_t(Load8(base, self + 0xA7C))))) * K(base, self + 0xA80));
  const uint32_t a = uint32_t(uint8_t(ToInt64TowardZero(alpha)));
  CallVirtual(ctx, base, Load32(base, self + 0xA78), 0x54, Load8(base, self + 0xA7D), Load8(base, self + 0xA7E),
              Load8(base, self + 0xA7F), a);
  Call(G(821FE0D8), ctx, base, Load32(base, self + 0xA78));
}

// LoadingScreen_DrawFrame(screen): one frame of the loading screen: begins the render target's
// frame, the scene object's begin (vtable +10); when the camera's begin (+28) works, additive
// blending, the background (+30; alpha +70 0x60, 0 when done +A88), the icon (+554; alpha +594 =
// (82001650 - fade) * 82006998, 0 when done), the Global layer unless done, the camera's end
// (+2C). Then the target's end, the scene object's end (+20) and the present.
void Native_LoadingScreen_DrawFrame(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  Frame f(ctx, base, 0x90);
  const uint32_t target = uint32_t(Call(G(821E3600), ctx, base));
  Call(G(821E39E8), ctx, base, target);
  const uint32_t scene = Load32(base, Load32(base, kAppRoot) + 0x13C);
  CallVirtual(ctx, base, scene, 0x10);
  if (S32(CallVirtual(ctx, base, Load32(base, Load32(base, kAppRoot) + 0x134), 0x28)) != 0) {
    Call(G(82186EF8), ctx, base, Load32(base, kD3DDevice), 1);
    Call(G(82187018), ctx, base, Load32(base, kD3DDevice), 6);
    Call(G(821870A8), ctx, base, Load32(base, kD3DDevice), 1);
    Store8(base, self + 0x70, LoadS32(base, self + 0xA88) != 0 ? 0 : 0x60);
    Call(G(821FE0D8), ctx, base, self + 0x30);
    if (LoadS32(base, self + 0xA88) != 0) {
      Store8(base, self + 0x594, 0);
    } else {
      const double v = F32(F32(K(base, 0x82001650) - K(base, self + 0xA80)) * K(base, 0x82006998));
      Store8(base, self + 0x594, uint8_t(ToInt64TowardZero(v)));
    }
    Call(G(821FE0D8), ctx, base, self + 0x554);
    Call(G(821870A8), ctx, base, Load32(base, kD3DDevice), 7);
    if (LoadS32(base, self + 0xA88) == 0) Call(G(82179E20), ctx, base, self);  // f1 as the calls left it
    CallVirtual(ctx, base, Load32(base, Load32(base, kAppRoot) + 0x134), 0x2C);
  }
  Call(G(821E3A60), ctx, base, target);
  CallVirtual(ctx, base, scene, 0x20);
  Call(G(821E3B60), ctx, base, target);
}


// An object's release (vtable +4) and deleting destructor (+0, 1) when it is there, then cleared.
void XafRelease(PPCContext& ctx, u8* base, uint32_t at) {
  if (Load32(base, at) == 0) return;
  CallVirtual(ctx, base, Load32(base, at), 4);
  if (Load32(base, at) != 0) CallVirtual(ctx, base, Load32(base, at), 0, 1);
  Store32(base, at, 0);
}

// XafManager_Destructor(manager): waits for the loading thread (+8) and closes it, then for each
// of the six packs releases the archive (+74), the stream (+5C), frees the data (+44, App_Free) and
// releases +2C and +14. The base vtable 820069D0 and [825E17F8] = 0.
void Native_XafManager_Destructor(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  Frame f(ctx, base, 0x80);
  Store32(base, self, 0x820069EC);
  Call(G(82181700), ctx, base, Load32(base, self + 8), -1);
  Call(G(82181708), ctx, base, Load32(base, self + 8));
  for (uint32_t i = 0; i < 6; ++i) {
    const uint32_t at = self + 0x5C + i * 4;
    XafRelease(ctx, base, at + 0x18);
    XafRelease(ctx, base, at);
    const uint32_t data = Load32(base, at - 0x18);
    if (data != 0) {
      Call(G(82175498), ctx, base, data);
      Store32(base, at - 0x18, 0);
    }
    XafRelease(ctx, base, at - 0x30);
    XafRelease(ctx, base, at - 0x48);
  }
  Store32(base, self, 0x820069D0);
  Store32(base, 0x825E17F8, 0);
}

// XafManager_LoadPack(manager, index): loads pack `index` (0..5) whole into memory (+44, size
// rounded up to 2 KB) and opens it as an archive (+74) over a memory stream (+5C, vtable
// 820069D4). From another thread than the loader it first checks the loader is done (+8 signalled,
// else 0). 0 for a bad index, a pack already loaded, a file that cannot be opened (flags 0x201, then
// 1), read or opened as an archive; 1 when loaded.
void Native_XafManager_LoadPack(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  const int32_t index = S32(ctx.r4.u64);
  Frame f(ctx, base, 0x1A0);
  const uint32_t file_at = f.At(0x50), path = f.At(0x60);
  Call(G(821815B8), ctx, base);
  if (uint32_t(Call(G(82181678), ctx, base)) != Load32(base, self + 0x10) &&
      uint32_t(Call(G(82181700), ctx, base, Load32(base, self + 8), 0)) == 0x102)
    return Ret(ctx, 0);
  if (index >= 6) return Ret(ctx, 0);
  const uint32_t archive_at = self + uint32_t(index + 0x1D) * 4, data_at = self + uint32_t(index + 0x11) * 4,
                 stream_at = self + uint32_t(index + 0x17) * 4;
  if (Load32(base, archive_at) != 0) return Ret(ctx, 0);
  const uint32_t name = 0x825C0A30 + uint32_t(index) * 32;
  const uint32_t root = uint32_t(CallVirtual(ctx, base, Load32(base, kResMgr), 8));
  CallPure(G(82209E00), ctx, base, path, 0x82000B40, root, name);  // "%s%s"
  if (S32(Call(G(821E18C0), ctx, base, path, 0x201, file_at, 0, 0)) < 0 &&
      S32(Call(G(821E18C0), ctx, base, path, 1, file_at, 0, 0)) < 0)
    return Ret(ctx, 0);
  const uint32_t size = (uint32_t(Call(G(821E1BF0), ctx, base, Load32(base, file_at))) + 0x7FF) & 0xFFFFF800;
  const uint32_t data = uint32_t(Call(G(82175448), ctx, base, size));
  Store32(base, data_at, data);
  if (data == 0) {
    Call(G(821E19D0), ctx, base, Load32(base, file_at));
    return Ret(ctx, 0);
  }
  if (S32(Call(G(821E1AE0), ctx, base, Load32(base, file_at), data, size)) < 0) {
    Call(G(821E19D0), ctx, base, Load32(base, file_at));
    Call(G(82175498), ctx, base, Load32(base, data_at));
    Store32(base, data_at, 0);
    return Ret(ctx, 0);
  }
  uint32_t stream = uint32_t(Call(G(821DD698), ctx, base, 0x10));
  if (stream != 0) {
    Store32(base, stream + 4, 0);
    Store32(base, stream + 8, 0);
    Store32(base, stream, 0x820069D4);
  }
  const uint32_t stream_data = Load32(base, data_at);
  Store32(base, stream_at, stream);
  Call(G(821E10E8), ctx, base, stream, 1, stream_data, size);
  const uint32_t memory = uint32_t(Call(G(821DD698), ctx, base, 0x58));
  const uint32_t archive = memory != 0 ? uint32_t(Call(G(821E17D8), ctx, base, memory)) : 0;
  const int32_t opened = S32(Call(G(821E13C8), ctx, base, archive, Load32(base, stream_at)));
  if (opened == 0) {
    Call(G(821E19D0), ctx, base, Load32(base, file_at));
    CallVirtual(ctx, base, Load32(base, stream_at), 4);
    if (Load32(base, stream_at) != 0) CallVirtual(ctx, base, Load32(base, stream_at), 0, 1);
    Store32(base, stream_at, 0);
    Call(G(82175498), ctx, base, Load32(base, data_at));
    Store32(base, data_at, 0);
    return Ret(ctx, 0);
  }
  Call(G(821E19D0), ctx, base, Load32(base, file_at));
  Store32(base, archive_at, archive);
  Call(G(821815B8), ctx, base);
  Ret(ctx, 1);
}


// PostEffect_DrawFogLightDebug(effect): the fog and light debug text on the scene object
// ([[825E2484]+13C]): its begin (vtable +C), "Fog: ON/OFF" (+9C) at 50,200, "Fog Distance: %.2f"
// (+A4) at 50,220, the fog, light ambient and scene ambient colours (+A8..+C8 as integers) from
// 50,240 every 20, and a marker at 30, (+98 + 10) * 20 (vtable +18). The labels are wide strings
// copied into 0x40-byte buffers.
void Native_PostEffect_DrawFogLightDebug(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  Frame f(ctx, base, 0x560);
  struct Label { uint32_t at, text, size; };
  static constexpr Label kLabels[] = {
      {0x60, 0x82006B70, 0xC},   {0xA0, 0x82006B50, 0x1E},  {0xE0, 0x82006B34, 0x1A},  {0x120, 0x82006B18, 0x1A},
      {0x160, 0x82006AFC, 0x1A}, {0x1A0, 0x82006AD8, 0x22}, {0x1E0, 0x82006AB4, 0x22}, {0x220, 0x82006A90, 0x22},
      {0x260, 0x82006A6C, 0x22}, {0x2A0, 0x82006A48, 0x22}, {0x2E0, 0x82006A24, 0x22}};
  for (const Label& l : kLabels) {
    CallPure(G(8220A910), ctx, base, f.At(l.at), l.text, l.size);
    CallPure(G(82209D60), ctx, base, f.At(l.at + l.size), 0, 0x40 - l.size);
  }
  const uint32_t line = f.At(0x320);
  const uint32_t scene = Load32(base, Load32(base, kAppRoot) + 0x13C);
  CallVirtual(ctx, base, scene, 0xC, 0x825C8E54, 0x825C8E50);
  const uint32_t state = LoadS32(base, self + 0x9C) != 0 ? 0x82006A1C : 0x82006A14;
  Call(G(820C8758), ctx, base, line, 0x82004D4C, f.At(0x60), state);  // L"%s %s"
  CallVirtual(ctx, base, scene, 0x1C, 0x32, 0xC8, line);
  const double distance = K(base, self + 0xA4);
  const uint64_t bits = std::bit_cast<uint64_t>(distance);
  Store64(base, f.At(0x28), bits);
  ctx.f1.f64 = distance;
  CallF(G(820C8758), ctx, base, 1, line, 0x82006A04, f.At(0xA0), bits);  // L"%s %.2f"
  CallVirtual(ctx, base, scene, 0x1C, 0x32, 0xDC, line);
  for (uint32_t i = 0; i < 9; ++i) {
    const int32_t v = MainToInt32(K(base, self + 0xA8 + i * 4));
    Call(G(820C8758), ctx, base, line, 0x82005F3C, f.At(0xE0 + i * 0x40), uint32_t(v));  // L"%s %d"
    CallVirtual(ctx, base, scene, 0x1C, 0x32, 0xF0 + i * 0x14, line);
  }
  const uint32_t y = (Load32(base, self + 0x98) + 0xA) * 0x14;
  Ret(ctx, uint32_t(CallVirtual(ctx, base, scene, 0x18, 0x1E, y, 0x82006A00)));
}

// PostEffect_Create(effect): loads PostProcess.obj ([825E27D0]) and makes the post effect
// ([825E27D4], 0x2C bytes) for the render target's ([825E7EB8]) height and width (vtable +18,
// +14, as integers); the two colours +50 and +60 from 825C8DD0. 1 when it was made.
void Native_PostEffect_Create(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  Frame f(ctx, base, 0x190);
  const uint32_t path = f.At(0x60);
  const uint32_t root = uint32_t(CallVirtual(ctx, base, Load32(base, kResMgr), 8));
  CallPure(G(82209E00), ctx, base, path, 0x82000B40, root, 0x82006B94);  // "%s%s", "PostProcess.obj"
  Store32(base, 0x825E27D0, uint32_t(Call(G(821E7E70), ctx, base, path, 0)));
  const uint32_t effect = uint32_t(Call(G(821DD698), ctx, base, 0x2C));
  if (effect != 0) {
    const uint32_t target = Load32(base, 0x825E7EB8);
    CallVirtual(ctx, base, target, 0x18);
    const uint32_t height = uint32_t(ToInt64TowardZero(ctx.f1.f64));
    CallVirtual(ctx, base, target, 0x14);
    const uint32_t width = uint32_t(ToInt64TowardZero(ctx.f1.f64));
    Store32(base, 0x825E27D4, uint32_t(Call(G(821E5750), ctx, base, effect, Load32(base, 0x825E27D0), width, height)));
  } else {
    Store32(base, 0x825E27D4, 0);
  }
  for (uint32_t i = 0; i < 4; ++i) {  // raw copies (lfs/stfs)
    Store32(base, self + 0x50 + i * 4, Load32(base, 0x825C8DD0 + i * 4));
    Store32(base, self + 0x60 + i * 4, Load32(base, 0x825C8DD0 + i * 4));
  }
  Ret(ctx, Load32(base, 0x825E27D4) != 0 ? 1 : 0);
}

// TileHighlight_Draw(highlight): compacts it if a layer went (+B4); when shown (+C) draws each
// layer (+B0, next +1C) that has tiles (+4): unless fixed (+8 bit 1) its colour (+C) gets the
// alpha times the shader's fade ([shader+30] top byte; the shader [825E89E4]+190 #3 is kept at +0,
// its fade set from +10) into every vertex (+18, +14 tiles of 6 vertices); additive (+8 bit 0) or
// alpha blending; drawn as an indexed list with 825E7F80. The render states are left as the game
// wants them after.
void Native_TileHighlight_Draw(PPCContext& ctx, u8* base) {
  const uint32_t hl = ctx.r3.u32;
  Frame f(ctx, base, 0xA0);
  if (LoadS32(base, hl + 0xB4) != 0) Call(G(8217C250), ctx, base, hl);
  if (LoadS32(base, hl + 0xC) == 0) return;
  auto device = [&]() { return Load32(base, kD3DDevice); };
  Call(G(82187588), ctx, base, device(), 1);
  Call(G(821875C8), ctx, base, device(), 0);
  Call(G(82187018), ctx, base, device(), 6);
  Call(G(821870A8), ctx, base, device(), 7);
  Call(G(82186EF8), ctx, base, device(), 1);
  Call(G(82187B20), ctx, base, device(), 0xF);
  Call(G(821DFFE8), ctx, base, 0, 0);
  Store32(base, hl, uint32_t(Call(G(821F66C8), ctx, base, Load32(base, 0x825E89E4) + 0x190, 3)));
  for (uint32_t layer = Load32(base, hl + 0xB0); layer != 0; layer = Load32(base, layer + 0x1C)) {
    if (LoadS32(base, layer + 4) == 0) continue;
    if ((Load32(base, layer + 8) & 2) == 0) {
      const uint32_t colour = Load32(base, layer + 0xC);
      uint32_t alpha = colour >> 24;
      if (Load32(base, hl) != 0) {
        ctx.f1.f64 = K(base, layer + 0x10);
        CallF(G(821FF238), ctx, base, 1, Load32(base, hl));
        const uint32_t fade = Load32(base, Load32(base, hl) + 0x30);
        Store32(base, f.At(0x50), fade);
        alpha = (((fade >> 24) * alpha) >> 8) & 0xFF;
      }
      const int32_t tiles = LoadS32(base, layer + 0x14);
      const uint32_t value = (alpha << 24) | (colour & 0xFFFFFF);
      for (int32_t i = 0; i < tiles; ++i) {
        const uint32_t v = Load32(base, layer + 0x18) + uint32_t(i) * 0x90;
        for (uint32_t k = 0; k < 6; ++k) Store32(base, v + 0xC + k * 0x18, value);
      }
    }
    const bool additive = (Load32(base, layer + 8) & 1) != 0;
    Call(G(82187018), ctx, base, device(), additive ? 8 : 6);
    Call(G(821870A8), ctx, base, device(), additive ? 1 : 7);
    const uint32_t tiles = Load32(base, layer + 0x14);
    Call(G(821E0528), ctx, base, 4, tiles << 1, Load32(base, layer + 0x18), tiles * 6, 0x825E7F80, 0);
  }
  Call(G(82187018), ctx, base, device(), 6);
  Call(G(821870A8), ctx, base, device(), 7);
  Call(G(82186EF8), ctx, base, device(), 0);
  Call(G(821875C8), ctx, base, device(), 1);
  Call(G(82187B20), ctx, base, device(), 7);
}

// JobQueue_Push(queue, job): puts the job in the first free slot from +88 on (its event (+8)
// not set: WaitForSingleObject at 0 times out) and sets the event; 0 when all sixteen are busy.
void Native_JobQueue_Push(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32, job = ctx.r4.u32;
  Frame f(ctx, base, 0x80);
  for (int32_t i = 0; i < 0x10; ++i) {
    const int32_t n = int32_t(Load32(base, self + 0x88) + uint32_t(i));
    const int32_t slot = n - (n / 16) * 16;  // srawi/addze: toward zero
    if (uint32_t(Call(G(82181700), ctx, base, Load32(base, self + uint32_t(slot + 2) * 4), 0)) == 0x102) {
      Store32(base, self + uint32_t(slot + 0x12) * 4, job);
      Call(G(82181688), ctx, base, Load32(base, self + uint32_t(slot + 2) * 4));
      return Ret(ctx, 1);
    }
  }
  Ret(ctx, 0);
}


// JobQueue_Destructor(queue): closes the sixteen events and frees the jobs still there (+48),
// closes the thread (+4); the base vtable 82006CB4 and [825E2114] = 0.
void Native_JobQueue_Destructor(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  Frame f(ctx, base, 0x70);
  Store32(base, self, 0x82006CB8);
  for (uint32_t i = 0; i < 0x10; ++i) {
    Call(G(82181708), ctx, base, Load32(base, self + 8 + i * 4));
    const uint32_t job = Load32(base, self + 0x48 + i * 4);
    if (job != 0) {
      Call(G(821E88B8), ctx, base, job);
      Store32(base, self + 0x48 + i * 4, 0);
    }
  }
  Call(G(82181708), ctx, base, Load32(base, self + 4));
  Store32(base, self, 0x82006CB4);
  Store32(base, 0x825E2114, 0);
}

// Sf3Media_OpenMemory(media): opens the player (+0) on its memory; when that works copies the
// screen rectangle ([825E2840]+44..+50) to +8..+14 and stops the player there. 0 without a
// player or when the open fails (E_FAIL), else 1.
void Native_Sf3Media_OpenMemory(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  Frame f(ctx, base, 0x60);
  if (Load32(base, self) == 0) return Ret(ctx, 0);
  if (uint32_t(Call(G(82208360), ctx, base, Load32(base, self))) == 0x80004005) return Ret(ctx, 0);
  const uint32_t screen = Load32(base, kMovieScreen);
  for (uint32_t i = 0; i < 4; ++i) Store32(base, self + 8 + i * 4, Load32(base, screen + 0x44 + i * 4));
  Call(G(82206C88), ctx, base, Load32(base, self), screen + 0x44);
  Ret(ctx, 1);
}

// PostEffect_DrawDebug(effect): with the fog page on (+94) PostEffect_DrawFogLightDebug; else on
// the scene object (begin, vtable +C) the bloom and saturate colours, haze amplitude and speed
// (+1C..+40 as integers) from 50,200 every 20, "Haze: %d" (+70) under them, and a marker at 30,
// (+14 + 10) * 20 (vtable +1C). The labels are wide strings copied into 0x200-byte buffers.
void Native_PostEffect_DrawDebug(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  Frame f(ctx, base, 0x16A0);
  if (LoadS32(base, self + 0x94) != 0) return Ret(ctx, uint32_t(Call(G(8217B0D8), ctx, base, self)));
  struct Label { uint32_t text, size; };
  static constexpr Label kLabels[] = {
      {0x82006CA4, 0x10}, {0x82006C94, 0x10}, {0x82006C84, 0x10}, {0x82006C74, 0x10}, {0x82006C5C, 0x16},
      {0x82006C44, 0x16}, {0x82006C2C, 0x16}, {0x82006C14, 0x16}, {0x82006BF4, 0x1E}, {0x82006BDC, 0x16}};
  for (uint32_t i = 0; i < 10; ++i) {
    const uint32_t at = f.At(0x260 + i * 0x200);
    CallPure(G(8220A910), ctx, base, at, kLabels[i].text, kLabels[i].size);
    CallPure(G(82209D60), ctx, base, at + kLabels[i].size, 0, 0x200 - kLabels[i].size);
  }
  const uint32_t line = f.At(0x60);
  const uint32_t scene = Load32(base, Load32(base, kAppRoot) + 0x13C);
  CallVirtual(ctx, base, scene, 0xC, 0x825C8E54, 0x825C8E50);
  uint32_t y = 0xC8;
  for (uint32_t i = 0; i < 10; ++i, y += 0x14) {
    const int32_t v = MainToInt32(K(base, self + 0x1C + i * 4));
    Call(G(820C8758), ctx, base, line, 0x82005F3C, f.At(0x260 + i * 0x200), uint32_t(v));  // L"%s %d"
    CallVirtual(ctx, base, scene, 0x1C, 0x32, y, line);
  }
  Call(G(820C8758), ctx, base, line, 0x82006BC4, Load32(base, self + 0x70));  // L"Haze:    %d"
  CallVirtual(ctx, base, scene, 0x1C, 0x32, y, line);
  const uint32_t marker = (Load32(base, self + 0x14) + 0xA) * 0x14;
  Ret(ctx, uint32_t(CallVirtual(ctx, base, scene, 0x1C, 0x1E, marker, 0x82006BC0)));
}

// --- Scene settings, data tables and stage objects ------------------------------------------------

constexpr uint32_t kFxManager = 0x825E1804;  // the effects manager (820CD738)
constexpr uint32_t kFxSlotSize = 0x17C, kFxCount = 0x3C4D8, kFxTemporary = 0x3C4DC;
constexpr uint32_t kSceneArchive = 0x825E89E8;   // the archive files are looked up in
constexpr uint32_t kLoadFlag = 0x825E7FE8;       // cleared while effects load, then put back
// A table's virtual base: [table+4] is the offset table, its second word the offset.
uint32_t TableBase(const u8* base, uint32_t table) { return table + Load32(base, Load32(base, table + 4) + 4); }

// (entry {model, angle, speed}, f1 dt): turns a sky box about (0,1,0) and puts it at the camera.
void Native_SkyBox_Update(PPCContext& ctx, u8* base) {
  const uint32_t entry = ctx.r3.u32;
  const double dt = ctx.f1.f64;
  Frame f(ctx, base, 0x90);
  if (Load32(base, entry) == 0) return;
  double angle = double(float(std::fma(K(base, entry + 8), dt, K(base, entry + 4))));
  StoreF32(base, entry + 4, float(angle));
  const double full = K(base, 0x82000CD8);  // 360
  if (angle > full) StoreF32(base, entry + 4, float(angle - full));
  const uint32_t camera = Load32(base, Load32(base, kMainAGApp) + 0x134);
  const uint32_t position = uint32_t(CallVirtual(ctx, base, Load32(base, camera + 8), 4)) + 0x30;
  const uint32_t model = Load32(base, Load32(base, entry) + 8);
  angle = K(base, entry + 4);
  const float zero = LoadF32(base, 0x82000CDC), one = LoadF32(base, 0x82000CEC);
  uint32_t mode = 0;
  if (angle != double(zero)) {
    StoreF32(base, f.At(0x50), zero);
    StoreF32(base, f.At(0x54), zero);
    StoreF32(base, f.At(0x58), zero);
    StoreF32(base, f.At(0x5C), one);
    StoreF32(base, f.At(0x60), zero);
    StoreF32(base, f.At(0x64), one);
    StoreF32(base, f.At(0x68), zero);
    StoreF32(base, f.At(0x6C), zero);
    ctx.f1.f64 = angle;
    CallVirtualF(ctx, base, model, 0x28, 1, f.At(0x60));
    mode = 2;
  }
  CallVirtual(ctx, base, model, 0x20, position, mode);
}

// (list {count, entries}, f1 dt)
void Native_SkyBox_UpdateAll(PPCContext& ctx, u8* base) {
  const uint32_t list = ctx.r3.u32;
  const double dt = ctx.f1.f64;
  Frame f(ctx, base, 0x70);
  const uint32_t first = Load32(base, list + 4), end = first + Load32(base, list) * 12;
  for (uint32_t entry = first; entry != end; entry += 12) {
    ctx.f1.f64 = dt;
    CallF(G(820C7DF8), ctx, base, 1, entry);
  }
}

// (list): unless +8 is set, draws every sky box behind everything, in full ambient light.
void Native_SkyBox_DrawAll(PPCContext& ctx, u8* base) {
  const uint32_t list = ctx.r3.u32;
  Frame f(ctx, base, 0x80);
  if (Load32(base, list + 8) != 0) return;
  Call(G(82187588), ctx, base, Load32(base, kD3DDevice), 0);
  Call(G(821875C8), ctx, base, Load32(base, kD3DDevice), 0);
  const uint32_t ambient = uint32_t(Call(G(82174DE0), ctx, base, Load32(base, kMainScene)));
  Call(G(82174D48), ctx, base, Load32(base, kMainScene), 0xFFFFFFFFu);
  CallVirtual(ctx, base, Load32(base, Load32(base, kMainScene) + 8), 0x28);
  const uint32_t first = Load32(base, list + 4), end = first + Load32(base, list) * 12;
  for (uint32_t entry = first; entry != end; entry += 12)
    if (const uint32_t model = Load32(base, entry)) CallVirtual(ctx, base, model, 0x10, 0);
  Call(G(82174D48), ctx, base, Load32(base, kMainScene), ambient);
  CallVirtual(ctx, base, Load32(base, Load32(base, kMainScene) + 8), 0x28);
  Call(G(82187588), ctx, base, Load32(base, kD3DDevice), 1);
  Call(G(821875C8), ctx, base, Load32(base, kD3DDevice), 1);
}

// (spots, width, height, r6): where the flare's origin (+10) is on the screen, and if it is in front
// of the camera the flare drawn from there. +20 turns it off.
void Native_LensFlareSpots_Draw(PPCContext& ctx, u8* base) {
  const uint32_t spots = ctx.r3.u32, width = ctx.r4.u32, height = ctx.r5.u32, extra = ctx.r6.u32;
  Frame f(ctx, base, 0xA0);
  if (Load32(base, spots + 0x20) != 0) return;
  const uint32_t at = uint32_t(Call(G(8217DE40), ctx, base, f.At(0x60), spots + 0x10, 0));
  Store64(base, f.At(0x50), Load64(base, at));
  Store64(base, f.At(0x58), Load64(base, at + 8));
  const double depth = K(base, f.At(0x58)), zero = K(base, 0x82000CDC);
  if (depth == zero || F32(K(base, 0x82000CEC) / depth) < zero) return;
  const uint32_t x = uint32_t(MainToInt32(K(base, f.At(0x50)))), y = uint32_t(MainToInt32(K(base, f.At(0x54))));
  Call(G(821795C0), ctx, base, spots, x, y, width, height, extra);
}

// (flare {count, textures}): gives the textures back and frees them and the spots (+10).
void Native_LensFlare_Free(PPCContext& ctx, u8* base) {
  const uint32_t flare = ctx.r3.u32;
  Frame f(ctx, base, 0x80);
  if (Load32(base, flare + 4) != 0) {
    for (int32_t i = 0; i < LoadS32(base, flare); ++i) {
      const uint32_t texture = Load32(base, Load32(base, flare + 4) + uint32_t(i) * 4);
      if (texture == 0) continue;
      CallVirtual(ctx, base, Load32(base, kResMgr), 0x44, texture);
      Store32(base, Load32(base, flare + 4) + uint32_t(i) * 4, 0);
    }
    Call(G(82175498), ctx, base, Load32(base, flare + 4));
    Store32(base, flare + 4, 0);
  }
  Call(G(820C80D0), ctx, base, flare + 0x10);
}

// (flare): LensFlareSpots_Draw with the platform's screen size.
void Native_LensFlareSet_Draw(PPCContext& ctx, u8* base) {
  const uint32_t flare = ctx.r3.u32;
  Frame f(ctx, base, 0x80);
  const uint32_t first = uint32_t(CallPure(G(82175438), ctx, base));
  const uint32_t second = uint32_t(CallPure(G(82175438), ctx, base));
  CallVirtual(ctx, base, first, 0x18);
  const uint32_t height = uint32_t(MainToInt32(ctx.f1.f64));
  CallVirtual(ctx, base, second, 0x14);
  const uint32_t width = uint32_t(MainToInt32(ctx.f1.f64));
  Call(G(820C81F0), ctx, base, flare + 0x10, width, height, 0);
}

// (flare, node): the element callback for L"LensFlare": its textures and spots, position,
// intensities (0 to 1) and border size. 1 always.
void Native_LensFlare_ReadXml(PPCContext& ctx, u8* base) {
  const uint32_t flare = ctx.r3.u32, node = ctx.r4.u32;
  Frame f(ctx, base, 0xC0);
  const uint32_t name = uint32_t(Call(G(82123970), ctx, base, node));
  if (uint32_t(CallPure(G(8220A690), ctx, base, name, 0x82000F80)) != 0) return Ret(ctx, 1);
  Call(G(820C8450), ctx, base, flare);
  const uint32_t textures = uint32_t(Call(G(82123BA8), ctx, base, node, 0x82000F20));  // L"Texture"
  if (int32_t(textures << 2) <= 0) return Ret(ctx, 1);
  Store32(base, flare + 4, uint32_t(Call(G(82175450), ctx, base, textures << 2)));
  const uint32_t spots = uint32_t(Call(G(82123C10), ctx, base, node, 0x82000EF8));  // L"Spot"
  Call(G(820C8120), ctx, base, flare + 0x10, spots);
  Store32(base, flare, textures);
  Store64(base, f.At(0x70), 0);  // the walker's cursors: {textures, 0, 0, spots}
  Store64(base, f.At(0x78), 0);
  Store32(base, f.At(0x7C), flare + 0x10);
  Store32(base, f.At(0x70), Load32(base, flare + 4));
  Call(G(821239F0), ctx, base, node, 0x820C8388, f.At(0x70));  // LensFlareXml_ReadTexture
  const float zero = LoadF32(base, 0x82000CDC);
  for (uint32_t i = 0; i < 12; i += 4) StoreF32(base, f.At(0x60 + i), zero);
  Call(G(82123AD0), ctx, base, node, 0x82000EF0, f.At(0x60));  // L"Pos"
  for (uint32_t i = 0; i < 12; i += 4) StoreF32(base, f.At(0x80 + i), LoadF32(base, f.At(0x60 + i)));
  StoreF32(base, f.At(0x50), LoadF32(base, 0x82000CEC));
  Store64(base, flare + 0x20, Load64(base, f.At(0x80)));  // the fourth word is what the stack held
  Store64(base, flare + 0x28, Load64(base, f.At(0x88)));
  Call(G(82123A40), ctx, base, node, 0x82000F64, f.At(0x50));  // L"IntensityMax"
  ctx.f1.f64 = K(base, f.At(0x50));
  CallF(G(82173D50), ctx, base, 1);
  float value = float(ctx.f1.f64);
  StoreF32(base, f.At(0x50), value);
  StoreF32(base, f.At(0x54), zero);
  StoreF32(base, flare + 0x14, value);
  Call(G(82123A40), ctx, base, node, 0x82000F48, f.At(0x54));  // L"IntensityMin"
  ctx.f1.f64 = K(base, f.At(0x54));
  CallF(G(82173D50), ctx, base, 1);
  value = float(ctx.f1.f64);
  StoreF32(base, f.At(0x54), value);
  StoreF32(base, flare + 0x10, value);
  StoreF32(base, f.At(0x58), LoadF32(base, 0x82000E50));
  Call(G(82123A40), ctx, base, node, 0x82000F30, f.At(0x58));  // L"BorderSize"
  StoreF32(base, flare + 0x18, LoadF32(base, f.At(0x58)));
  Ret(ctx, 1);
}

// (keep): starts the progress over: the best records and play time stay if keep, then the armies,
// roster, level-ups, missions and events as at the start.
void Native_Progress_Reset(PPCContext& ctx, u8* base) {
  const uint32_t keep = ctx.r3.u32;
  Frame f(ctx, base, 0x80);
  auto globals = [&] { return uint32_t(CallPure(G(820C0038), ctx, base)); };
  const uint32_t progress = Load32(base, globals() + 0xC4);
  const uint32_t block = Load32(base, globals() + 0xC0);
  const uint32_t roster = Load32(base, globals() + 0xAC);
  if (keep != 0) {
    Call(G(820CABB0), ctx, base, progress);
    const uint32_t play_time = Load32(base, progress + 0x10);
    Call(G(820CA888), ctx, base, progress);
    Store32(base, progress + 0x10, play_time);
  } else {
    Store16(base, progress + 0x147E, 0);
    Call(G(820CA8E0), ctx, base, progress);
  }
  Call(G(820CB090), ctx, base, progress);
  CallVirtual(ctx, base, Load32(base, kMainPlatformObj), 0x1C);
  Store32(base, block + 0x37A8, uint32_t(MainToInt32(ctx.f1.f64)));
  Call(G(820D3168), ctx, base, roster);
  Call(G(820D44F8), ctx, base);
  Call(G(820D4538), ctx, base, 0x200B21, 0);
  Call(G(82131060), ctx, base, Load32(base, globals() + 0xBC));
  Call(G(8212FFF0), ctx, base, Load32(base, globals() + 0xB8));
  Store32(base, Load32(base, globals() + 0xC0) + 0x379C, 0);
  Store32(base, Load32(base, globals() + 0xC0) + 0x37A0, 0);
}

// (index): one {id, record} pair per record at +18, sorted by id, and the smallest and largest id.
void Native_SortedIdIndex_Build(PPCContext& ctx, u8* base) {
  const uint32_t index = ctx.r3.u32;
  Frame f(ctx, base, 0x80);
  Call(G(820CB750), ctx, base, index + 4);
  const uint32_t bytes = Load32(base, index + 8) << 3;
  if (int32_t(bytes) <= 0) return Ret(ctx, 0);
  Call(G(820CB250), ctx, base, index);
  uint32_t pair = uint32_t(Call(G(82175450), ctx, base, bytes));
  uint32_t record = Load32(base, index + 0xC);
  Store32(base, index + 0x18, pair);
  for (const uint32_t end = pair + (Load32(base, index + 8) << 3); pair != end; pair += 8) {
    const uint32_t id = uint32_t(CallVirtual(ctx, base, index, 0, record));
    Store32(base, pair + 4, record);
    Store32(base, pair, id);
    if (LoadS32(base, index + 0x10) > int32_t(id)) Store32(base, index + 0x10, id);
    if (LoadS32(base, index + 0x14) < int32_t(id)) Store32(base, index + 0x14, id);
    record += Load32(base, index + 4);
  }
  CallAgain(G(8220AE40), ctx, base, Load32(base, index + 0x18), Load32(base, index + 8), 8, 0x821748D8);  // qsort
  Ret(ctx, 1);
}

// (index): one record pointer per slot at +18; the first record of a slot stays.
void Native_IdSlotIndex_Build(PPCContext& ctx, u8* base) {
  const uint32_t index = ctx.r3.u32;
  Frame f(ctx, base, 0x80);
  if (const uint32_t old = Load32(base, index + 0x18)) {
    Call(G(82175498), ctx, base, old);
    Store32(base, index + 0x18, 0);
  }
  const uint32_t bytes = uint32_t(CallVirtual(ctx, base, index, 0)) << 2;
  if (int32_t(bytes) <= 0) return Ret(ctx, 0);
  const uint32_t slots = uint32_t(Call(G(82175450), ctx, base, bytes));
  const int32_t count = LoadS32(base, index + 8);
  Store32(base, index + 0x18, slots);
  for (int32_t i = 0; i < count; ++i) {
    const uint32_t record = uint32_t(Call(G(820CB220), ctx, base, index + 4, uint32_t(i)));
    if (record == 0) continue;
    const uint32_t id = uint32_t(CallVirtual(ctx, base, index, 8, record));
    const uint32_t at = Load32(base, index + 0x18) + (uint32_t(CallVirtual(ctx, base, index, 4, id)) << 2);
    if (Load32(base, at) == 0) Store32(base, at, record);
  }
  Ret(ctx, 1);
}

// (array, size, count, constructor): the compiler's loop over the elements of an array.
void Native_VectorConstructorIterator(PPCContext& ctx, u8* base) {
  const uint32_t array = ctx.r3.u32, size = ctx.r4.u32, constructor = ctx.r6.u32;
  const int32_t count = S32(ctx.r5.u64);
  Frame f(ctx, base, 0x80);
  for (int32_t i = 0; i < count; ++i) CallPtr(ctx, base, constructor, array + uint32_t(i) * size);
}

// A slot of the effects manager holds an effect when its state (+160) is 2 (ready) or 3 (playing).
bool FxLoaded(const u8* base, uint32_t slot) {
  const uint32_t state = Load32(base, slot + 0x160);
  return state == 3 || state == 2;
}

// (manager): releases the temporary effects, which are the last ones.
void Native_FxManager_FreeTemporary(PPCContext& ctx, u8* base) {
  const uint32_t fx = ctx.r3.u32;
  Frame f(ctx, base, 0x90);
  const int32_t first = S32(Load32(base, fx + kFxCount) - Load32(base, fx + kFxTemporary));
  for (int32_t i = first; i < LoadS32(base, fx + kFxCount); ++i) {
    const uint32_t slot = fx + uint32_t(i) * kFxSlotSize;
    if (Load32(base, slot + 0x170) == 0) continue;
    if (FxLoaded(base, slot)) Call(G(821FAFE0), ctx, base, slot);
    Store32(base, slot + 0x160, 0);
  }
  Store32(base, fx + kFxCount, uint32_t(first));
  Store32(base, fx + kFxTemporary, 0);
}

// (manager, f1 dt, r5): advances the playing effects, slower while they fade (+168 = 2); one that
// ended is stopped (vtable +2C).
void Native_FxManager_Update(PPCContext& ctx, u8* base) {
  const uint32_t fx = ctx.r3.u32;
  const uint64_t extra = ctx.r5.u64;
  const double dt = ctx.f1.f64;
  Frame f(ctx, base, 0x90);
  const double fading = K(base, 0x82001120);
  for (int32_t i = 0; i < LoadS32(base, fx + kFxCount); ++i) {
    const uint32_t slot = fx + uint32_t(i) * kFxSlotSize;
    const uint32_t mode = Load32(base, slot + 0x168);
    if (Load32(base, slot + 0x160) != 3 || (mode != 1 && mode != 2)) continue;
    ctx.f1.f64 = mode == 1 ? dt : F32(dt * fading);
    ctx.r5.u64 = extra;
    if (S32(CallF(G(820CCB30), ctx, base, 1, slot)) == 0) CallVirtual(ctx, base, slot, 0x2C);
  }
}

// (manager): takes each loaded effect's object (+8) off its parent.
void Native_FxManager_DetachAll(PPCContext& ctx, u8* base) {
  const uint32_t fx = ctx.r3.u32;
  Frame f(ctx, base, 0x80);
  for (int32_t i = 0; i < LoadS32(base, fx + kFxCount); ++i) {
    const uint32_t slot = fx + uint32_t(i) * kFxSlotSize;
    if (!FxLoaded(base, slot)) continue;
    const uint32_t object = Load32(base, slot + 8);
    if (object == 0) continue;
    if (const uint32_t parent = uint32_t(CallVirtual(ctx, base, object, 0xC)))
      CallVirtual(ctx, base, parent, 0x18, object);
  }
}

// (manager): releases every effect.
void Native_FxManager_Clear(PPCContext& ctx, u8* base) {
  const uint32_t fx = ctx.r3.u32;
  Frame f(ctx, base, 0x80);
  for (int32_t i = 0; i < LoadS32(base, fx + kFxCount); ++i) {
    const uint32_t slot = fx + uint32_t(i) * kFxSlotSize;
    if (FxLoaded(base, slot)) Call(G(821FAFE0), ctx, base, slot);
    Store32(base, slot + 0x160, 0);
  }
  Store32(base, fx + kFxCount, 0);
  Store32(base, fx + kFxTemporary, 0);
}

// Loads the requested effects (state 1) from slot `first` on, those with +170 (temporary) or those
// without: a copy of the slot before if that is the same effect, else its model, animation, UV
// animation and .CSE file from its folder. One that fails is switched off.
void FxLoadSlots(PPCContext& ctx, u8* base, Frame& f, uint32_t fx, int32_t first, bool temporary) {
  const uint32_t folder = f.At(0x50), model = f.At(0x350), motion = f.At(0x250), uv = f.At(0x150);
  for (int32_t i = first; i < LoadS32(base, fx + kFxCount); ++i) {
    const uint32_t slot = fx + uint32_t(i) * kFxSlotSize, before = slot - kFxSlotSize;
    if (Load32(base, slot + 0x160) != 1 || (Load32(base, slot + 0x170) != 0) != temporary) continue;
    if (i != 0 && Load32(base, before + 0x16C) == Load32(base, slot + 0x16C) && Load32(base, before + 0x160) == 2 &&
        S32(Call(G(820CCBA8), ctx, base, slot, before)) != 0)
      continue;
    const uint32_t id = Load32(base, slot + 0x16C);
    const uint32_t root = uint32_t(CallVirtual(ctx, base, Load32(base, kResMgr), 8));
    CallPure(G(82209E00), ctx, base, folder, 0x82001384, root, 0x82001380, id);  // "%s%s%07d\"
    Call(G(821E0028), ctx, base, folder);
    CallPure(G(82209E00), ctx, base, model, 0x82001390, folder, Load32(base, slot + 0x16C));   // "%s%07d.XXM"
    CallPure(G(82209E00), ctx, base, motion, 0x8200139C, folder, Load32(base, slot + 0x16C));  // "%s%07d.XXA"
    CallPure(G(82209E00), ctx, base, uv, 0x820013A8, folder, Load32(base, slot + 0x16C));      // "%s%07d.XUV"
    CallPure(G(82209E00), ctx, base, folder, 0x820013B4, folder, Load32(base, slot + 0x16C));  // "%s%07d.CSE"
    if (S32(Call(G(821F87C0), ctx, base, slot, model, motion, uv)) == 0 ||
        S32(Call(G(821FABB0), ctx, base, slot, folder)) == 0) {
      Call(G(820CCA80), ctx, base, slot, 0);
      continue;
    }
    if (const uint32_t node = Load32(base, slot + 0x13C)) Store32(base, node + 0x1C, Load32(base, 0x825E2474));
    Call(G(821F7C40), ctx, base, slot, Load32(base, 0x825E247C));
    Call(G(821F85C8), ctx, base, slot, 1);
    Store32(base, slot + 0x160, 2);
  }
}

// (manager): sorts the requests and loads the lasting effects from the FX archive.
void Native_FxManager_LoadAll(PPCContext& ctx, u8* base) {
  const uint32_t fx = ctx.r3.u32;
  Frame f(ctx, base, 0x4D0);
  Call(G(821815B8), ctx, base);
  const uint32_t flag = Load32(base, kLoadFlag);
  const uint32_t packs = Load32(base, 0x825E17F8);
  Store32(base, kLoadFlag, 0);
  const uint32_t pack = uint32_t(Call(G(8217A7B8), ctx, base, packs, 3));
  Call(G(821E06E0), ctx, base, pack);
  Store32(base, kSceneArchive, pack);
  Call(G(820CCCB0), ctx, base, fx);
  FxLoadSlots(ctx, base, f, fx, 0, false);
  Store32(base, kLoadFlag, flag);
  Call(G(821815B8), ctx, base);
}

// (manager): loads the temporary effects, holding the resource manager's archive (+224, +228) if it
// is free.
void Native_FxManager_LoadTemporary(PPCContext& ctx, u8* base) {
  const uint32_t fx = ctx.r3.u32;
  Frame f(ctx, base, 0x4E0);
  uint32_t files = Load32(base, kResMgr);
  const uint32_t flag = Load32(base, kLoadFlag);
  const int32_t first = S32(Load32(base, fx + kFxCount) - Load32(base, fx + kFxTemporary));
  Store32(base, kLoadFlag, 0);
  const uint32_t owner = Load32(base, files + 0x228);
  if (owner == 0 || owner == fx) {
    Store32(base, files + 0x228, fx);
    Store32(base, files + 0x224, 1);
  } else {
    Store32(base, files + 0x224, 0);
  }
  const uint32_t pack = uint32_t(Call(G(8217A7B8), ctx, base, Load32(base, 0x825E17F8), 3));
  Call(G(821E06E0), ctx, base, pack);
  Store32(base, kSceneArchive, pack);
  FxLoadSlots(ctx, base, f, fx, first, true);
  files = Load32(base, kResMgr);
  Store32(base, kLoadFlag, flag);
  if (Load32(base, files + 0x228) != fx) return;
  Store32(base, files + 0x228, 0);
  Store32(base, files + 0x224, 0);
}

// (manager): draws the playing effects with alpha writes on.
void Native_FxManager_Draw(PPCContext& ctx, u8* base) {
  const uint32_t fx = ctx.r3.u32;
  Frame f(ctx, base, 0x80);
  Call(G(82187B20), ctx, base, Load32(base, kD3DDevice), 0xF);
  Call(G(820CD020), ctx, base, 0x38, f.At(0x50));
  Call(G(82186E60), ctx, base, Load32(base, kD3DDevice), 0);
  for (int32_t i = 0; i < LoadS32(base, fx + kFxCount); ++i) {
    const uint32_t slot = fx + uint32_t(i) * kFxSlotSize;
    const uint32_t mode = Load32(base, slot + 0x168);
    if (Load32(base, slot + 0x160) == 3 && (mode == 1 || mode == 2) && Load32(base, slot + 0x164) != 0)
      CallVirtual(ctx, base, slot, 0x10, 0);
  }
  Call(G(82186E60), ctx, base, Load32(base, kD3DDevice), Load32(base, f.At(0x50)));
  Call(G(82187B20), ctx, base, Load32(base, kD3DDevice), 7);
}

// (): the effects manager, made the first time.
void Native_FxManager_Create(PPCContext& ctx, u8* base) {
  Frame f(ctx, base, 0x80);
  uint32_t fx = Load32(base, kFxManager);
  if (fx == 0) {
    fx = uint32_t(CallPtr(ctx, base, Load32(base, kMainAllocator), 0x3C4E0, 0, 0x820013C0, 0x249));
    if (fx != 0)
      for (uint32_t i = 0; i < 650; ++i) Call(G(820CC9A8), ctx, base, fx + i * kFxSlotSize);
    Store32(base, kFxManager, fx);
  }
  Ret(ctx, fx);
}

// (roster): an entry (0xB8 bytes) for each character with a nation, on its saved record, and room for
// 32 more.
void Native_Roster_Build(PPCContext& ctx, u8* base) {
  const uint32_t roster = ctx.r3.u32;
  Frame f(ctx, base, 0x90);
  const uint32_t tables = Load32(base, uint32_t(CallPure(G(820C0038), ctx, base)) + 0xC0);
  const uint32_t progress = Load32(base, uint32_t(CallPure(G(820C0038), ctx, base)) + 0xC4);
  const uint32_t room = uint32_t(Call(G(820C9108), ctx, base, tables)) + 32;
  if (int32_t(room * 0xB8) <= 0) return;
  const uint32_t entries = uint32_t(Call(G(82175450), ctx, base, room * 0xB8));
  const uint32_t v = TableBase(base, roster);
  Store32(base, v + 0x10, entries);
  Store32(base, roster + 0xC, room);
  Store32(base, v + 0xC, 0);
  uint32_t entry = Load32(base, v + 0x10);
  const int32_t count = S32(Call(G(820C97D8), ctx, base, tables));
  for (int32_t i = 0; i < count; ++i) {
    const uint32_t character = uint32_t(Call(G(820C99E0), ctx, base, tables, uint32_t(i)));
    if (character == 0 || Load8(base, character + 1) == 0) continue;
    const uint32_t record = uint32_t(Call(G(820CA958), ctx, base, progress, Load32(base, v + 0xC)));
    Call(G(820D1300), ctx, base, entry, character, record);
    Call(G(820D1338), ctx, base, entry);
    entry += 0xB8;
    Store32(base, v + 0xC, Load32(base, v + 0xC) + 1);
  }
  Store32(base, roster + 0x10, Load32(base, v + 0xC));
  Call(G(820CB620), ctx, base, v + 4, 0, Load32(base, v + 0xC) - 1);
}

// The first of node and its followers in list called `name`, passing those called `skip`; 0 if none.
uint32_t FindSection(PPCContext& ctx, u8* base, uint32_t list, uint32_t node, uint32_t name, uint32_t skip = 0) {
  for (; node != 0; node = uint32_t(Call(G(82123980), ctx, base, list))) {
    const uint32_t is = uint32_t(Call(G(82123970), ctx, base, node));
    if (skip != 0 && uint32_t(CallPure(G(8220A690), ctx, base, is, skip)) == 0) continue;
    if (uint32_t(CallPure(G(8220A690), ctx, base, is, name)) == 0) return node;
  }
  return 0;
}

// (manager): one step of loading a stage's .gwd file (+84), numbered by +88: 1 the stage object and
// its models, 2 the clips, 3 waits for the models, 4 the objects' second pass, 5 the clips' second
// pass and the file closed (+88 = 10). 0 if there is nothing to load or a section is missing.
void Native_StageObjects_LoadStep(PPCContext& ctx, u8* base) {
  const uint32_t stage = ctx.r3.u32;
  Frame f(ctx, base, 0x90);
  const uint32_t file = Load32(base, stage + 0x84);
  if (file == 0) return Ret(ctx, 0);
  const uint32_t root = uint32_t(Call(G(82123970), ctx, base, file));
  const uint32_t list = uint32_t(Call(G(821239A0), ctx, base, root));
  const uint32_t first = uint32_t(Call(G(82123978), ctx, base, list));
  constexpr uint32_t kObjects = 0x820016D4, kWorld = 0x820016C8, kClips = 0x820016B0;
  const uint32_t step = Load32(base, stage + 0x88);
  if (step == 3) {
    if (S32(Call(G(821FBF70), ctx, base, Load32(base, stage + 0x1C))) != 0) Store32(base, stage + 0x88, 4);
    return Ret(ctx, 1);
  }
  if (step == 0 || step > 5) return Ret(ctx, 0);
  const uint32_t section = FindSection(ctx, base, list, first, step == 1 || step == 4 ? kObjects : kClips, step == 1 ? kWorld : 0);
  if (section == 0) return Ret(ctx, 0);
  if (step == 1) {
    uint32_t objects = uint32_t(Call(G(821DD698), ctx, base, 0x34));
    if (objects != 0) objects = uint32_t(Call(G(821FB480), ctx, base, objects));
    Store32(base, stage + 0x1C, objects);
    Call(G(821FC340), ctx, base, objects, section);
    Store32(base, stage + 0x88, 2);
    uint32_t effects = uint32_t(Call(G(821DD698), ctx, base, 0x10));
    if (effects != 0) effects = uint32_t(Call(G(821FCE10), ctx, base, effects));
    Store32(base, Load32(base, stage + 0x1C) + 8, effects);
    Call(G(820CD3F0), ctx, base, Load32(base, kFxManager));
  } else if (step == 2) {
    Call(G(821FB278), ctx, base, Load32(base, stage + 0x20), section);
    Store32(base, stage + 0x88, 3);
  } else if (step == 4) {
    Call(G(821FC470), ctx, base, Load32(base, stage + 0x1C), section);
    Store32(base, stage + 0x88, 5);
  } else {
    Call(G(821FB330), ctx, base, Load32(base, stage + 0x20), section);
    const uint32_t done = Load32(base, stage + 0x84);
    Store32(base, stage + 0x88, 0x10);
    CallVirtual(ctx, base, Load32(base, kResMgr), 0x54, done);
    Store32(base, stage + 0x88, 0x10);
    Store32(base, stage + 0x84, 0);
  }
  Ret(ctx, 1);
}

// (manager): draws the stage's objects while it plays (+24).
void Native_StageObjects_DrawObjects(PPCContext& ctx, u8* base) {
  const uint32_t stage = ctx.r3.u32;
  const uint32_t objects = Load32(base, stage + 0x24) != 0 ? Load32(base, stage + 0x1C) : 0;
  if (objects == 0) return Ret(ctx, 0);
  Ret(ctx, uint32_t(Call(G(821FC090), ctx, base, objects)));
}

// (manager): the stage's camera back as it was, the objects and clips deleted, their effects freed.
void Native_StageObjects_Unload(PPCContext& ctx, u8* base) {
  const uint32_t stage = ctx.r3.u32;
  Frame f(ctx, base, 0x70);
  if (const uint32_t camera = Load32(base, stage + 0x28)) {
    CallVirtual(ctx, base, Load32(base, camera + 8), 0x2C, stage + 0x30, 0);
    ctx.f4.f64 = K(base, stage + 0x78);
    ctx.f3.f64 = K(base, stage + 0x74);
    ctx.f2.f64 = K(base, stage + 0x80);
    ctx.f1.f64 = K(base, stage + 0x7C);
    CallVirtualF(ctx, base, Load32(base, stage + 0x28), 0x30, 0xF, Load32(base, stage + 0x70));
  }
  if (const uint32_t objects = Load32(base, stage + 0x1C)) {
    Call(G(821FC118), ctx, base, objects);
    Call(G(821E88B8), ctx, base, objects);
    Store32(base, stage + 0x1C, 0);
  }
  if (const uint32_t clips = Load32(base, stage + 0x20)) {
    CallVirtual(ctx, base, clips, 0, 1);
    Store32(base, stage + 0x20, 0);
  }
  Call(G(820CCD40), ctx, base, Load32(base, kFxManager));
}

// (manager, number, camera, r6): opens InGame\<number>.gwd for StageObjects_LoadStep and keeps the
// camera's matrix (+30) and lens (+70) for StageObjects_Unload. 0 if the file is empty.
void Native_StageObjects_Load(PPCContext& ctx, u8* base) {
  const uint32_t stage = ctx.r3.u32, number = ctx.r4.u32, camera = ctx.r5.u32, extra = ctx.r6.u32;
  Frame f(ctx, base, 0xA0);
  if (Load32(base, stage + 0x20) != 0) Call(G(820D3F88), ctx, base, stage);
  Call(G(820D3B20), ctx, base, stage);
  uint32_t clips = uint32_t(Call(G(821DD698), ctx, base, 0x10));
  if (clips != 0) clips = uint32_t(Call(G(821FB1B0), ctx, base, clips));
  Store32(base, stage + 0x20, clips);
  Store32(base, stage + 0x2C, extra);
  Store32(base, stage + 0x28, camera);
  const uint32_t matrix = uint32_t(CallVirtual(ctx, base, Load32(base, camera + 8), 8));
  for (uint32_t i = 0; i < 0x40; i += 0x10) MainCopy16(base, stage + 0x30 + i, matrix + i);
  const uint32_t lens = Load32(base, stage + 0x28) + 0x1C;
  for (uint32_t i = 0; i < 0x14; i += 4) Store32(base, stage + 0x70 + i, Load32(base, lens + i));
  CallPure(G(82209E00), ctx, base, f.At(0x50), 0x8200171C, number);
  const uint32_t file = uint32_t(CallVirtual(ctx, base, Load32(base, kResMgr), 0x50, f.At(0x50)));
  Store32(base, stage + 0x84, file);
  if (file != 0 && uint32_t(Call(G(82123970), ctx, base, file)) == 0) {
    CallVirtual(ctx, base, Load32(base, kResMgr), 0x54, Load32(base, stage + 0x84));
    Store32(base, stage + 0x84, 0);
    return Ret(ctx, 0);
  }
  Store32(base, stage + 0x88, 1);
  Ret(ctx, 1);
}

// (manager, f1 dt): a loading step, or the clips and objects advanced; at the last clip's end it
// stops and unloads. 1 while there is a stage.
void Native_StageObjects_Update(PPCContext& ctx, u8* base) {
  const uint32_t stage = ctx.r3.u32;
  const double dt = ctx.f1.f64;
  Frame f(ctx, base, 0x70);
  if ((Load32(base, stage + 0x88) & 0xF) != 0) {
    Call(G(820D3BA0), ctx, base, stage);
    return Ret(ctx, 1);
  }
  if (Load32(base, stage + 0x24) == 0) return Ret(ctx, Load32(base, stage + 0x20) != 0);
  const double time = F32(dt * K(base, 0x82000E0C));
  ctx.f1.f64 = time;
  CallF(G(821FB3A8), ctx, base, 1, Load32(base, stage + 0x20));
  ctx.f1.f64 = time;
  CallF(G(821FC018), ctx, base, 1, Load32(base, stage + 0x1C));
  if (S32(Call(G(821FB3C0), ctx, base, Load32(base, stage + 0x20))) != 0) {
    Store32(base, stage + 0x24, 0);
    if (S32(Call(G(821FB3E8), ctx, base, Load32(base, stage + 0x20))) != 0) Call(G(820D3F88), ctx, base, stage);
  }
  Ret(ctx, 1);
}

// (rect): the two bars of a screen transition, the first blended over the picture (rows +14 to +18,
// colours +4, +8), the second added to it (rows +1C to +20, greys +F, +13).
void Native_ScreenRect_Draw(PPCContext& ctx, u8* base) {
  const uint32_t rect = ctx.r3.u32;
  Frame f(ctx, base, 0xA0);
  if (Load32(base, rect) == 0) return;
  const double screen = K(base, Load32(base, 0x825E89E4));
  const uint32_t draw = Load32(base, uint32_t(CallPure(G(820C0038), ctx, base)) + 4);
  const double width = double(float(MainToInt32(screen)));
  auto device = [&] { return Load32(base, kD3DDevice); };
  auto bar = [&](uint32_t top, uint32_t bottom, uint32_t from, uint32_t to) {
    ctx.f1.f64 = K(base, 0x82000CDC);
    ctx.f2.f64 = double(float(LoadS32(base, top)));
    ctx.f3.f64 = width;
    ctx.f4.f64 = double(float(S32(Load32(base, bottom) - Load32(base, top))));
    ctx.r8.u64 = from;  // the floats take the places of r4 to r7
    ctx.r9.u64 = to;
    CallF(G(82179158), ctx, base, 0xF, draw);
  };
  auto grey = [&](uint32_t at) { return Load8(base, at) * 0x10101u; };
  Call(G(82187588), ctx, base, device(), 0);
  Call(G(821875C8), ctx, base, device(), 0);
  Call(G(821E0300), ctx, base, 0, 0);
  Call(G(82186EF8), ctx, base, device(), 1);
  Call(G(82187018), ctx, base, device(), 6);
  Call(G(821870A8), ctx, base, device(), 7);
  bar(rect + 0x14, rect + 0x18, Load32(base, rect + 4), Load32(base, rect + 8));
  const uint32_t from = grey(rect + 0xF), to = grey(rect + 0x13);
  Call(G(82187018), ctx, base, device(), 8);
  Call(G(821870A8), ctx, base, device(), 1);
  bar(rect + 0x1C, rect + 0x20, from, to);
  Call(G(82186EF8), ctx, base, device(), 0);
  Call(G(82187588), ctx, base, device(), 1);
  Call(G(821875C8), ctx, base, device(), 1);
  Call(G(82187018), ctx, base, device(), 6);
  Call(G(821870A8), ctx, base, device(), 7);
}

// (set, xml): a motion set from its file: the keys (8 bytes each) and behind them the motions.
void Native_MotionSet_LoadXml(PPCContext& ctx, u8* base) {
  const uint32_t set = ctx.r3.u32, xml = ctx.r4.u32;
  Frame f(ctx, base, 0x90);
  const uint32_t root = uint32_t(Call(G(82123970), ctx, base, xml));
  if (root == 0) return Ret(ctx, 0);
  const uint32_t keys = uint32_t(Call(G(82123C10), ctx, base, root, 0x82001740));     // L"Key"
  const uint32_t motions = uint32_t(Call(G(82123BA8), ctx, base, root, 0x82001760));  // L"Motion"
  const uint32_t bytes = (motions << 3) + (keys << 3);
  if (int32_t(bytes) <= 0) return Ret(ctx, 0);
  const uint32_t block = uint32_t(Call(G(82175450), ctx, base, bytes));
  const uint32_t v = TableBase(base, set);
  Store32(base, v + 0x10, block);
  Store32(base, set + 0x1C, block + (keys << 3));
  Store32(base, f.At(0x54), Load32(base, v + 0x10));
  Store32(base, f.At(0x50), block + (keys << 3));
  Call(G(821239F0), ctx, base, root, 0x820D45D8, f.At(0x50));  // MotionSetXml_ReadEntry
  Store32(base, v + 0xC, keys);
  Store32(base, set + 0x18, motions);
  Call(G(820CB620), ctx, base, v + 4, 0, Load32(base, v + 0xC) - 1);
  Call(G(820CB9E8), ctx, base, set);
  Ret(ctx, 1);
}

// (table, path, id): loads a motion file into the next of the 50 sets. (A file that does not load
// stays open, as in the original.)
void Native_MotionTable_LoadFile(PPCContext& ctx, u8* base) {
  const uint32_t table = ctx.r3.u32, path = ctx.r4.u32;
  const int32_t id = S32(ctx.r5.u64);
  Frame f(ctx, base, 0x80);
  const uint32_t xml = uint32_t(CallVirtual(ctx, base, Load32(base, kResMgr), 0x50, path));
  if (xml == 0) return Ret(ctx, 0);
  const uint32_t v = TableBase(base, table);
  if (LoadS32(base, v + 0xC) >= 50) return Ret(ctx, 0);
  if (S32(Call(G(820D4728), ctx, base, table + 0xC + Load32(base, v + 0xC) * 0x3C, xml)) == 0) return Ret(ctx, 0);
  Store32(base, table + 0x20 + Load32(base, v + 0xC) * 0x3C, uint32_t(id));
  Store32(base, v + 0xC, Load32(base, v + 0xC) + 1);
  if (LoadS32(base, v + 0x18) < id) Store32(base, v + 0x18, uint32_t(id));
  if (LoadS32(base, v + 0x14) > id) Store32(base, v + 0x14, uint32_t(id));
  CallVirtual(ctx, base, Load32(base, kResMgr), 0x54, xml);
  Ret(ctx, 1);
}

// (table, whole object): the motion table's constructor: its bases, then the 50 sets at +C.
void Native_MotionTable_Construct(PPCContext& ctx, u8* base) {
  const uint32_t table = ctx.r3.u32;
  const bool whole = ctx.r4.u32 != 0;
  Frame f(ctx, base, 0x80);
  if (whole) {
    Store32(base, table + 4, 0x82001790);
    Store32(base, table + 8, 0x82001788);
    Store32(base, table + 0xBC8, 0x82001B00);
  }
  Store32(base, table, 0x82004B44);
  Store32(base, TableBase(base, table) + 4, 0x820008FC);
  Call(G(820D4930), ctx, base, table + 8, 0);
  Store32(base, table + 8 + Load32(base, Load32(base, table + 8) + 4), 0x82001B00);
  for (uint32_t i = 0; i < 50; ++i) Call(G(820D4A20), ctx, base, table + 0xC + i * 0x3C, 1);
  Store32(base, table, 0x82004B44);
  const uint32_t v = TableBase(base, table);
  Store32(base, v + 4, 0x82001780);
  Store32(base, v, v - table - 0xBC4);
  Store32(base, v + 0x10, table + 0xC);
  Call(G(820CB750), ctx, base, v + 8);
  Ret(ctx, table);
}

// --- Check ----------------------------------------------------------------------------------------

using Ranges = std::vector<Range>;

uint32_t RandSeed(PPCContext& ctx, u8* base) {
  const PPCContext saved = ctx;
  const uint32_t ptd = uint32_t(Call(G(8220CAD0), ctx, base));
  ctx = saved;
  return ptd + 0x14;
}

// What each Compare function may write, from its arguments.
#define OUT(name) Ranges Out_##name([[maybe_unused]] PPCContext& ctx, [[maybe_unused]] u8* base)
OUT(Random_FloatBetween) { return {{RandSeed(ctx, base), 4}}; }
OUT(Random_Below) { return {{kRandom, 0xE4}}; }
OUT(Weights_PickRandom) { return {{kRandom, 0xE4}}; }
OUT(Float_ClampUnit) { return {}; }
OUT(Vec2_DistanceSquared) { return {}; }
OUT(Weights_Normalize) { return {{ctx.r4.u32, std::min(ctx.r3.u32, 0x1000u) * 4}}; }
OUT(Array_AddUnique) {
  const uint32_t n = uint32_t(std::clamp(LoadS32(base, ctx.r5.u32), 0, 0x10000));
  return {{ctx.r5.u32, 4}, {n * ctx.r6.u32 + ctx.r7.u32, 4}};
}
OUT(Object_SetName) {
  uint32_t n = 0;
  while (n < 0x10000 && Load8(base, ctx.r4.u32 + n) != 0) ++n;
  return {{ctx.r3.u32 + 0x14, n + 1}};
}
OUT(Color_ToArgb) { return {}; }
OUT(BytePairs_Contains) { return {}; }
OUT(BytePairs_Find) { return {}; }
OUT(Float_LerpClamped) { return {}; }
OUT(SceneData_ReadElement) {
  const uint32_t env = Load32(base, kSceneEnv), pp = Load32(base, kPostProcess);
  return {{env + 0x160, 0x14}, {Load32(base, env + 8) + 0x20, 0x10}, {pp + 0x40, 0x60}};
}
// A group's children, their +C..+13 (parent, dirty bits), its list header and the node pool.
Ranges WidgetGroup_ListRanges(u8* base, uint32_t group, uint32_t child_offset, uint32_t child_size) {
  Ranges r;
  uint32_t guard = 0;
  for (uint32_t node = Load32(base, group + 0x44); node != 0 && guard < 0x10000; node = Load32(base, node), ++guard)
    r.push_back({Load32(base, node + 8) + child_offset, child_size});
  r.push_back({group + 0x44, 0x14});
  r.push_back({Load32(base, group + 0x40), std::min(Load32(base, group + 0x58), 0x10000u) * 12});
  return r;
}
OUT(Widget_ComputeAnchoredPos) { return {{ctx.r3.u32, 8}}; }
OUT(WidgetGroup_DetachAll) { return WidgetGroup_ListRanges(base, ctx.r3.u32, 0xC, 8); }
OUT(WidgetGroup_UpdatePosition) {
  Ranges r = WidgetGroup_ListRanges(base, ctx.r3.u32, 0x10, 4);
  r.resize(r.size() - 2);  // the list itself is not written
  r.push_back({ctx.r3.u32 + 0x10, 4});
  r.push_back({ctx.r3.u32 + 0x20, 8});
  return r;
}
OUT(WidgetGroup_UpdateColor) {
  Ranges r = WidgetGroup_ListRanges(base, ctx.r3.u32, 0x10, 4);
  r.resize(r.size() - 2);
  r.push_back({ctx.r3.u32 + 0x10, 4});
  r.push_back({ctx.r3.u32 + 0x34, 4});
  return r;
}
OUT(WidgetGroup_RemoveInactive) { return WidgetGroup_ListRanges(base, ctx.r3.u32, 0xC, 8); }
OUT(AGList_InsertBefore) {
  const uint32_t list = ctx.r3.u32, node = ctx.r4.u32;
  uint32_t at = ctx.r5.u32;
  bool found = false;
  uint32_t guard = 0;
  if (at != 0)
    for (uint32_t n = Load32(base, list); n != 0 && guard < 0x10000; n = Load32(base, n), ++guard)
      if (n == at) {
        found = true;
        break;
      }
  if (!found) at = Load32(base, list);
  const uint32_t prev = at != 0 ? Load32(base, at + 4) : 0;
  Ranges r = {{list, 8}, {node, 8}};
  if (prev != 0) r.push_back({prev, 4});
  if (at != 0) r.push_back({at + 4, 4});
  return r;
}
Ranges AGList_Ranges(u8* base, uint32_t list) {
  return {{list + 0xC, 0x14}, {Load32(base, list + 8), std::min(Load32(base, list + 0x20), 0x10000u) * 12}};
}
OUT(AGList_Erase) {
  Ranges r = AGList_Ranges(base, ctx.r4.u32);
  r.push_back({ctx.r3.u32, 4});
  return r;
}
OUT(AGList_RemoveValue) { return AGList_Ranges(base, ctx.r3.u32); }
OUT(RandomState_Seed) { return {{ctx.r3.u32, 0xE4}}; }
OUT(GridMesh_BuildCells) {
  const uint32_t n = GridMesh_CountCells(base, ctx.r3.u32);
  return {{ctx.r6.u32, n * kGridMeshCellVertices}, {ctx.r7.u32, n * kGridMeshCellIndices}, {ctx.r8.u32, 4}, {ctx.r9.u32, 4}};
}
OUT(Draw2D_ResetTextureNodes) {
  const uint32_t list = ctx.r3.u32;
  const uint32_t n = uint32_t(std::clamp(LoadS32(base, list + 0x20), 0, 0x1000));
  return {{list + 0xC, 0x14}, {Load32(base, list + 8), n * 0x18}};
}
OUT(ModelTint_Capture) { return {{ctx.r3.u32, 0x34}}; }
OUT(PostEffect_UpdateFade) { return {{ctx.r3.u32 + 0x50, 0x20}, {ctx.r3.u32 + 0x80, 4}, {kFadeActive, 8}}; }
OUT(TileHighlight_Compact) { return {{ctx.r3.u32, kTileHighlightSize}}; }
OUT(TileHighlight_Remove) { return {{ctx.r3.u32, kTileHighlightSize}, {ctx.r4.u32, 0x20}}; }
OUT(TileHighlight_Update) { return {{ctx.r3.u32, kTileHighlightSize}}; }
OUT(Sf3Audio_AddSfx) {
  const uint32_t slot = DmsFreeSfxSlot(base, ctx.r3.u32);
  uint32_t n = 0;
  while (n < 0x1A0 && Load8(base, ctx.r4.u32 + n) != 0) ++n;
  return {{slot + 4, n + 1}, {slot + 0x1B0, 8}};
}
OUT(Sf3Audio_AddTempSfx) { return Out_Sf3Audio_AddSfx(ctx, base); }
OUT(ModelColor_GetMaterialCallback) { return {{ctx.r4.u32, 4}}; }
OUT(Platform_Get) { return {}; }
OUT(Storage_FindDlc) { return {}; }
OUT(Platform_IsAchievementNew) { return {}; }
OUT(XUserSetContext_Callback) { return {}; }
OUT(XUserSetContext_8001) { return {}; }
OUT(Platform_GetProfileSettingText) {
  const uint32_t setting = ctx.r3.u32 + kProfileSettings + std::min(ctx.r4.u32, 25u) * 0x28;
  return {{ctx.r3.u32 + kProfileText, kProfileTextChars * 2}, {setting + 0x20, 4}, {ctx.r5.u32, 4}};
}
OUT(RecordId32_Get) { return {}; }
OUT(AppResMgr_SetRootPath) {
  const uint32_t n = std::min(GlobalStrlen(base, ctx.r4.u32), 0x1000u) + 1;
  return {{ctx.r3.u32 + kResRoot, n}, {kGlobalEngineRoot, n}};
}
OUT(AppResMgr_AddDefaultExtension) {
  const uint32_t self = ctx.r3.u32;
  const uint32_t n = std::min(GlobalStrlen(base, ctx.r4.u32), 0x1000u);
  const uint32_t ext = std::min(GlobalStrlen(base, self + kResExt), 0x100u);
  return {{ctx.r4.u32 + n, 2 + ext}};
}
OUT(AppResMgr_MakePath) {
  const uint32_t self = ctx.r3.u32;
  const uint32_t n = std::min(GlobalStrlen(base, self + kResRoot) + GlobalStrlen(base, ctx.r4.u32), 0x1000u) + 1;
  return {{self + kResPath, n}};
}
OUT(AppResMgr_TextureDirOf) {
  return {{ctx.r4.u32, std::min(GlobalStrlen(base, ctx.r5.u32), 0x1000u) + 10}};
}
OUT(AppResMgr_SetDefaultExtension) {
  return {{ctx.r3.u32 + kResExt, std::min(GlobalStrlen(base, ctx.r4.u32), 0x1000u) + 1}};
}
OUT(Global_EmptyFunction) { return {}; }
OUT(Vec3_Normalize) { return {{ctx.r3.u32, 12}}; }
OUT(EaseCurveSet_Constructor) { return {{ctx.r3.u32, 0xB8}}; }
OUT(LensFlareSpots_Add) {
  const uint32_t set = ctx.r3.u32;
  return {{set + 0x24, 4}, {(Load32(base, set + 0x24) << 4) + Load32(base, set + 0x2C), 16}};
}
OUT(LevelUp_FormatGains) { return {{ctx.r8.u32, std::min(ctx.r7.u32, 0x10000u) * 2}}; }
OUT(Game_ProgressWord147E) { return {}; }
OUT(Params_ReadAudioVolumes) { return {{ctx.r3.u32 + 0x38, 0x3C}}; }
OUT(Params_ReadGameSettings) { return {{ctx.r3.u32, 0x88}}; }
OUT(Party_FindFreeRecord) { return {}; }
OUT(Party_FindRecord) { return {}; }
OUT(Progress_InitArmies) { return {{ctx.r3.u32 + 4, 0x1484}}; }
OUT(MainScene_FreeBufferTable) { return {{0x825E2324, 0x18}}; }
// The flag of a waiting loaded save is watched too: the original clears it, and the replay reads it.
OUT(AppFlow_CreateStage) {
  std::vector<Range> out = {{ctx.r3.u32 + 0xC, 8}};
  if (const uint32_t loaded = Load32(base, 0x825E16E0 + 0xC0)) out.push_back({loaded, 4});
  return out;
}
OUT(AppFlow_Update) { return {{ctx.r3.u32 + 0x14, 4}}; }
OUT(MainScene_Init) {
  return {{ctx.r3.u32 + 8, 4}, {ctx.r3.u32 + 0x114, 4}, {kMainFontHandle, 4}, {kMainAppFlow, 4}};
}
OUT(MainScene_SetWorld) { return {{ctx.r3.u32, 4}, {Load32(base, kMainAGApp) + 0x130, 4}}; }
OUT(MainScene_CopyCameraVectors) { return {{(ctx.r3.u32 + 0x120) & ~0xFu, 0x30}}; }
// With the children's vtable words: their destructors change them, and the replay reads them.
OUT(StateMachine_Destructor) {
  const uint32_t machine = ctx.r3.u32;
  std::vector<Range> out = {{machine, 4}, {machine + 0x18, 0x14}};
  for (int32_t i = 0; i < LoadS32(base, machine + 0x24); ++i)
    out.push_back({Load32(base, Load32(base, machine + 0x20) + uint32_t(i) * 4), 4});
  return out;
}
OUT(WidgetGroup_UpdateChildren) { return {}; }
OUT(WidgetGroup_Destructor) { return {{ctx.r3.u32, 4}, {ctx.r3.u32 + 0x38, 0x24}}; }
OUT(WidgetGroup_DrawChildren) { return {}; }
OUT(File_ReadAll) { return {{ctx.r4.u32, 4}}; }
OUT(AppPlatform_GetTimeSeconds) { return {}; }
OUT(GridMesh_InitTransform) { return {{(ctx.r3.u32 + 0x20) & ~0xFu, 0x40}}; }
OUT(AGApp_ReadPad) { return {{Load32(base, ctx.r3.u32 + 0x148), 0x24}}; }
OUT(AGApp_Update) {
  Ranges r = {{kMainUsersFirst, 4}, {kMainUserNames, 0x210}, {kMainLastUserState, 4}};
  if (const uint32_t flow = Load32(base, kMainAppFlow)) {
    r.push_back({flow + 0xC, 4});
    if (const uint32_t stage = Load32(base, flow + 4)) r.push_back({stage + 4, 4});
  }
  return r;
}
OUT(Battle_DrawUnitShadows) { return {}; }
OUT(AGApp_Shutdown) {
  return {{kMainScene, 4}, {0x825E2834, 4}, {0x825E2830, 4}, {0x825E27D8, 4}, {0x825E2838, 4}, {ctx.r3.u32 + 0x134, 0x14}};
}
OUT(GridMesh_BuildNetwork) { return {{ctx.r3.u32 + 0xCAC, 4}}; }
OUT(SaveFiles_CheckForPad) { return {{ctx.r3.u32, 8}}; }
OUT(Text_Draw) { return {}; }
OUT(Text_DrawInRect) { return {}; }
OUT(AGApp_Init) {
  return {{ctx.r3.u32 + 0x134, 0x18}, {0x825E2840, 4}, {kMainScene, 4}, {0x825E2834, 4}, {0x825E2830, 4},
          {0x825E2838, 4}, {0x825E27D8, 4}, {0x825E2480, 4}, {0x825E2468, 0x18}, {0x825E7FE8, 4}};
}
OUT(GridMesh_BuildQuad) { return {{ctx.r3.u32 + 0xCB4, 4}}; }
// The matrix a model's getter (vtable slot at `slot`) returns: the turning functions read it before
// they change it, so the check has to put it back before the replay.
Range MatrixOf(const PPCContext& ctx, u8* base, uint32_t model, uint32_t slot) {
  PPCContext copy = ctx;
  copy.r1.u64 -= 0x400;  // below the checked function's frame
  copy.r3.u64 = model;
  rex::ppc::ResolveFunction(Load32(base, Load32(base, model) + slot))(copy, base);
  return {copy.r3.u32, 0x40};
}
OUT(Actor_TurnToDirection) {
  std::vector<Range> out = {{ctx.r3.u32, 0xC}};
  if (ctx.r4.u32 != 0) out.push_back(MatrixOf(ctx, base, Load32(base, ctx.r4.u32 + 8), 4));
  return out;
}
OUT(Model_LookAtPoint) { return {MatrixOf(ctx, base, ctx.r3.u32, 8)}; }
OUT(Model_LookAtModel) { return {MatrixOf(ctx, base, ctx.r3.u32, 8)}; }
OUT(Actor_SetPosition) { return {}; }
// The platform object's storage fields; the destination of a read.
OUT(Storage_ReadFile) {
  const uint32_t self = ctx.r3.u32, size_ptr = ctx.r7.u32;
  Ranges r = {{self + 0x14, 4}, {self + 0x1140, 0x58}};
  if (size_ptr >= 0x10000) {
    r.push_back({size_ptr, 4});
    r.push_back({ctx.r6.u32, std::min(Load32(base, size_ptr), 0x100000u)});
  }
  return r;
}
OUT(Storage_ReadFileOpen) {
  const uint32_t self = ctx.r3.u32;
  return {{self + 0x1140, 0x58}, {Load32(base, self + 0x1194), 4},
          {Load32(base, self + 0x1190), std::min(Load32(base, self + 0x118C), 0x100000u)}};
}
OUT(Storage_WriteFileOpen) { return {{ctx.r3.u32 + 0xF7C, 0x94}}; }
OUT(Storage_SetThumbnail) { return {{ctx.r3.u32 + 0xF7C, 4}, {ctx.r3.u32 + 0xFC0, 0x44}}; }
OUT(Storage_SetThumbnailRead) { return {{ctx.r3.u32 + 0xF7C, 4}, {ctx.r3.u32 + 0xFC0, 0x44}}; }
OUT(Storage_EnumerateDlc) { return {{ctx.r3.u32 + 0x1198, 0x34}}; }
OUT(Storage_ReadDlcFileOpen) {
  const uint32_t self = ctx.r3.u32;
  return {{self + 0x11CC, 0x40}, {self + 0x1310, 4},
          {Load32(base, self + 0x1318), std::min(Load32(base, self + 0x1314), 0x100000u)}};
}
OUT(Platform_UpdateSignin) { return {{ctx.r3.u32 + 0x38, 0x214}}; }
OUT(Platform_AwardAchievement) {
  const uint32_t self = ctx.r3.u32;
  return {{self + 0x278, 4}, {Load32(base, self + 0x288), std::min(Load32(base, self + 0x284), 0x1000u) * 0x38}};
}
OUT(Platform_UpdateAchievements) {
  const uint32_t self = ctx.r3.u32;
  return {{self + 0x278, 4}, {Load32(base, self + 0x288), std::min(Load32(base, self + 0x284), 0x1000u) * 0x38}};
}
OUT(Platform_SetAchievementQueueSize) { return {{ctx.r3.u32 + 0x280, 0xC}}; }
// The settings, and the buffers of the string and binary ones.
Ranges ProfileRanges(u8* base, uint32_t self) {
  Ranges r = {{self + kProfileSettings, 26 * 0x28}, {self + 0x724, 4}};
  for (uint32_t i = 0; i < 26; ++i) {
    const uint32_t dst = self + kProfileSettings + i * 0x28;
    const uint32_t type = Load32(base, kProfileSettingIds + i * 4) >> 28;
    if (type == 4 || type == 6) r.push_back({Load32(base, dst + 0x24), std::min(Load32(base, dst + 0x20), 0x400u) * 2});
  }
  return r;
}
OUT(Platform_ReadProfileSettings) {
  Ranges r = ProfileRanges(base, ctx.r3.u32);
  r.push_back({ctx.r3.u32 + 0x2CC, 0x1C});
  return r;
}
OUT(Platform_PollProfileSettings) { return ProfileRanges(base, ctx.r3.u32); }
OUT(Platform_WriteProfileSetting) {
  const uint32_t self = ctx.r3.u32;
  const uint32_t s = self + kProfileSettings + std::min(ctx.r5.u32, 25u) * 0x28;
  return {{self + 0x2E8, 0x24}, {s + 0x20, 8}, {self + 0x728, 4}, {Load32(base, s + 0x24), 0xA}};
}
// Its fields, except those Platform_UpdatePads and Platform_UpdateSignin write (+18..+24C).
OUT(Platform_Init) {
  const uint32_t self = ctx.r3.u32;
  return {{self, 0x18}, {self + 0x2C, 0xC}, {self + 0x24C, 4}, {self + 0x26C, 4}, {self + 0x278, 0x18}, {self + 0x304, 4},
          {self + kProfileSettings, 26 * 0x28}, {self + 0x720, 0xC}, {self + 0xEFC, 4}, {self + 0xF10, 0x18},
          {self + 0xF44, 8}, {self + 0xF6C, 0x14}, {self + 0xFA0, 4}, {self + 0xFB8, 8}, {self + 0xFD8, 4},
          {self + 0xFF8, 4}, {self + 0x1004, 0xD}, {self + 0x1039, 1}, {self + 0x113C, 8}, {self + 0x1168, 4},
          {self + 0x1180, 0x10}, {self + 0x11B4, 4}, {self + 0x11C0, 0xC}, {self + 0x11EC, 4}, {self + 0x1204, 8},
          {self + 0x1310, 8}};
}
// Its pointers and counts; not the freed memory.
OUT(Platform_Shutdown) {
  const uint32_t self = ctx.r3.u32;
  return {{self + 0x280, 4}, {self + 0x288, 4}, {self + 0x304, 4}, {self + 0x720, 4}, {self + 0xF10, 8},
          {self + 0xF78, 4}, {self + 0x11C0, 4}, {self + 0x11C8, 4}};
}
OUT(Storage_WriteFile) {
  const uint32_t self = ctx.r3.u32;
  return {{self + 0x14, 4}, {self + 0xF7C, 0x28}, {self + 0x1004, 0x135}};
}
OUT(Sf3Media_LoadMovie) { return {{ctx.r3.u32 + 8, 0x10}}; }
OUT(Sf3Media_LoadMovieNumbered) { return {{ctx.r3.u32 + 8, 0x10}}; }
OUT(Sf3Audio_LoadVoiceBank) { return {{ctx.r3.u32, 0x21C}, {kSoundManager, 4}}; }
// The sound manager with the parts of its player, voices, waves and of the last file read that the
// calls change and the functions read again: the check puts them back before the replay.
// `loads`: the function reads files itself; otherwise the last file read is another thread's.
std::vector<Range> SoundObjects(const u8* base, uint32_t self, bool loads = false) {
  std::vector<Range> out = {{self + 0x1E4, 0x38}, {Load32(base, self) + 4, 4}};
  if (loads) out.push_back({Load32(base, kResMgr) + 0x218, 8});
  for (uint32_t i = 0; i < 16; ++i) out.push_back({Load32(base, self + 4 + i * 4) + 0x108, 4});
  for (uint32_t i = 0; i < 2; ++i) out.push_back({Load32(base, self + 0x48 + i * 4) + 0x14, 4});
  for (uint32_t i = 0; i < 100; ++i) {
    const uint32_t wave = Load32(base, self + 0x50 + i * 4);
    out.push_back({wave + 0x150, 4});
    out.push_back({wave + 0x1B0, 8});
  }
  return out;
}
OUT(Sf3Audio_LoadSfxWav) { return SoundObjects(base, ctx.r3.u32, true); }
OUT(Sf3Audio_PlayCue) { return SoundObjects(base, ctx.r3.u32); }
OUT(Sf3Audio_PlayBgmWma) {
  const uint32_t self = ctx.r3.u32;
  uint32_t n = 0;
  while (n < 0x100 && Load8(base, ctx.r4.u32 + n) != 0) ++n;
  std::vector<Range> out = SoundObjects(base, self);
  out.push_back({self + 0x21C, n});  // the song's name behind it
  return out;
}
OUT(Sf3Audio_StopAllSounds) { return SoundObjects(base, ctx.r3.u32); }
OUT(Sf3Audio_Update) { return SoundObjects(base, ctx.r3.u32); }
OUT(Sf3Audio_UnloadAllSfx) { return SoundObjects(base, ctx.r3.u32); }
OUT(Sf3Audio_LoadTempSfx) { return SoundObjects(base, ctx.r3.u32, true); }
OUT(Sf3Audio_UnloadTempSfx) { return SoundObjects(base, ctx.r3.u32); }
OUT(Sf3Audio_Destroy) { return {}; }
OUT(Platform_UpdatePads) { return {{ctx.r3.u32 + 0x1C, 0x10}}; }
OUT(Pad_FindStartPressed) { return {}; }
OUT(Pad_AnyAOrStartPressed) { return {}; }
OUT(Storage_UserHasSaves) { return {}; }
OUT(Storage_EnumerateSaves) { return {{ctx.r3.u32 + 0x14, 4}, {ctx.r3.u32 + 0xF4C, 0x2C}}; }
OUT(StateTableSet_Destructor) { return {{ctx.r3.u32 + 0xC, 0xD0}}; }
OUT(LevelUpTableSet_DestructTables) { return {{ctx.r3.u32, 0x140}}; }
OUT(MotionTableSet_Destructor) { return {{ctx.r3.u32 + 0xC, 0xBB8}}; }
OUT(StateTraitTableSet_DestructTables) { return {{ctx.r3.u32, 0x960}}; }
OUT(GlobalUi_LoadTexture) {
  const uint32_t res = Load32(base, kGmResMgr);
  return {{ctx.r3.u32 + 4, 4}, {res + kResOwned, 8}};
}
OUT(ModelCache_DetachAll) { return {}; }
OUT(ResourceCache_ReleaseAll) { return {{ctx.r3.u32 + 8, 4}}; }
OUT(ResourceCache_Acquire) {
  const uint32_t cache = ctx.r3.u32, v = GmVirtualBase(base, cache + 4, cache);
  const uint32_t slot = Load32(base, v + 0xC) * Load32(base, v + 8) + Load32(base, v + 0x10);
  return {{v + 0xC, 0x10}, {slot, 8}};
}
OUT(Input_Poll) { return {{ctx.r3.u32, 0x1C}, {ctx.r3.u32 + 0x120, 4}}; }
OUT(AppResMgr_LoadModelNode) { return {{kGmLoadingModel, 4}}; }
OUT(AppResMgr_LoadModel) { return {{kGmLoadingModel, 4}}; }
OUT(AppResMgr_LoadTexture) { return {{kGmLoadingModel, 4}}; }
// With the file's byte order mark, which the call that swaps the text changes.
OUT(AppResMgr_ReadFile) {
  return {{ctx.r3.u32 + kResLastRead, 8}, {Load32(base, ctx.r3.u32 + kResBuffer), 2}};
}
OUT(GlobalManager_LoadParams) { return {}; }
OUT(GlobalManager_LoadTables) { return {}; }
OUT(GlobalManager_LoadMissionData) { return {}; }
OUT(GlobalManager_LoadActorFiles) { return {}; }
OUT(GlobalManager_LoadAll) { return {{Load32(base, kGmResMgr) + kResOwned, 8}}; }
OUT(GlobalManager_ResetSceneState) {
  Ranges out;
  if (const uint32_t p = Load32(base, kGmManager + 0xDC)) out.push_back({p, 4});
  if (const uint32_t p = Load32(base, kGmManager + 0x100)) out.push_back({p, 0x34});
  return out;
}
OUT(CameraCtrl_GetPosition) { return {{ctx.r3.u32, 0xC}}; }
OUT(CameraCtrl_GetTarget) { return {{ctx.r3.u32, 0xC}}; }
OUT(CameraCtrl_SetPosition) { return {{(Load32(base, kGmCameraCtrl) + 0x20) & ~0xFu, 0x10}}; }
OUT(CameraView_SetAndApply) { return {{(ctx.r3.u32 + 0x100) & ~0xFu, 0x20}}; }
OUT(Input_StickVector) {
  Ranges out = {{ctx.r3.u32 & ~0xFu, 0x10}};
  if (ctx.r5.u32 != 0) out.push_back({ctx.r5.u32, 4});
  return out;
}
OUT(CameraShake_Update) { return {{ctx.r3.u32, 0x2C}, {(Load32(base, kGmCameraCtrl) + 0x60) & ~0xFu, 0x10}}; }
OUT(GlobalManager_CreateAll) { return {{kGmManager, 0x118}}; }
OUT(GlobalManager_DestroyAll) { return {{kGmManager, 0x118}}; }
OUT(Draw2D_DrawTextShadowed) { return {}; }
OUT(Draw2D_Destructor) { return {{ctx.r3.u32, 4}, {ctx.r3.u32 + 0x3C, 4}, {0x825E17FC, 4}}; }
OUT(Draw2D_SetTexture) { return {{ctx.r3.u32 + 0x1C, 0xC}}; }
OUT(Draw2D_DrawSprite) { return {{kDraw2DQuad, 0x60}}; }
OUT(Draw2D_DrawSpriteTinted) { return {{kDraw2DQuadTint, 0x60}}; }
OUT(Draw2D_FillRectGradientH) { return {{kDraw2DQuadTint, 0x60}}; }
OUT(Draw2D_FillRectGradientV) { return {{kDraw2DQuadTint, 0x60}}; }
OUT(Draw2D_DrawNumber) { return {}; }
OUT(LensFlare_Draw) { return {}; }
OUT(LoadingScreen_DrawGlobalLayer) { return {{ctx.r3.u32 + 0xA78, 0x10}}; }
OUT(LoadingScreen_DrawFrame) { return {{ctx.r3.u32 + 0x70, 1}, {ctx.r3.u32 + 0x594, 1}, {ctx.r3.u32 + 0xA80, 0xC}}; }
OUT(XafManager_Destructor) { return {{ctx.r3.u32, 4}, {ctx.r3.u32 + 0x14, 0x78}, {0x825E17F8, 4}}; }
OUT(XafManager_LoadPack) { return {{ctx.r3.u32 + 0x44, 0x48}}; }
OUT(PostEffect_DrawFogLightDebug) { return {}; }
OUT(PostEffect_Create) { return {{ctx.r3.u32 + 0x50, 0x20}, {0x825E27D0, 8}}; }
OUT(TileHighlight_Draw) { return {{ctx.r3.u32, 4}}; }
OUT(JobQueue_Push) { return {{ctx.r3.u32 + 0x48, 0x40}}; }
OUT(JobQueue_Destructor) { return {{ctx.r3.u32, 4}, {ctx.r3.u32 + 0x48, 0x40}, {0x825E2114, 4}}; }
OUT(Sf3Media_OpenMemory) { return {{ctx.r3.u32 + 8, 0x10}}; }
OUT(PostEffect_DrawDebug) { return {}; }
OUT(SkyBox_Update) { return {{ctx.r3.u32 + 4, 4}}; }
OUT(SkyBox_UpdateAll) { return {}; }
OUT(SkyBox_DrawAll) { return {}; }
OUT(LensFlareSpots_Draw) { return {}; }
OUT(LensFlare_Free) { return {{ctx.r3.u32, 8}, {Load32(base, ctx.r3.u32 + 4), Load32(base, ctx.r3.u32) * 4}}; }
OUT(LensFlareSet_Draw) { return {}; }
OUT(LensFlare_ReadXml) { return {{ctx.r3.u32, 0x40}}; }
OUT(Progress_Reset) {
  const uint32_t progress = Load32(base, 0x825E16E0 + 0xC4), block = Load32(base, 0x825E16E0 + 0xC0);
  return {{progress + 0x10, 4}, {progress + 0x147E, 2}, {block + 0x379C, 0x10}};
}
OUT(SortedIdIndex_Build) { return {{ctx.r3.u32, 0x1C}}; }
OUT(IdSlotIndex_Build) { return {{ctx.r3.u32, 0x1C}}; }
// The effects manager's counts and, of each slot in use, the object, the node and the state words.
std::vector<Range> FxSlots(const u8* base, uint32_t fx) {
  std::vector<Range> out = {{fx + kFxCount, 8}};
  for (int32_t i = 0; i < LoadS32(base, fx + kFxCount); ++i) {
    const uint32_t slot = fx + uint32_t(i) * kFxSlotSize;
    out.push_back({slot + 8, 4});
    out.push_back({slot + 0x13C, 4});
    out.push_back({slot + 0x160, 0x1C});
  }
  return out;
}
OUT(VectorConstructorIterator) { return {}; }
OUT(FxManager_FreeTemporary) { return FxSlots(base, ctx.r3.u32); }
// Only the state and mode of the slots that play: the loader thread adds and loads slots meanwhile.
OUT(FxManager_Update) {
  std::vector<Range> out;
  for (int32_t i = 0; i < LoadS32(base, ctx.r3.u32 + kFxCount); ++i) {
    const uint32_t slot = ctx.r3.u32 + uint32_t(i) * kFxSlotSize;
    if (Load32(base, slot + 0x160) == 3) out.push_back({slot + 0x160, 0xC});
  }
  return out;
}
OUT(FxManager_DetachAll) { return FxSlots(base, ctx.r3.u32); }
OUT(FxManager_Clear) { return FxSlots(base, ctx.r3.u32); }
OUT(FxManager_LoadAll) {
  std::vector<Range> out = FxSlots(base, ctx.r3.u32);
  out.push_back({kLoadFlag, 4});
  out.push_back({kSceneArchive, 4});
  return out;
}
OUT(FxManager_LoadTemporary) {
  std::vector<Range> out = Out_FxManager_LoadAll(ctx, base);
  out.push_back({Load32(base, kResMgr) + 0x224, 8});
  return out;
}
OUT(FxManager_Draw) { return {}; }
OUT(FxManager_Create) { return {{kFxManager, 4}}; }
OUT(Roster_Build) { return {{ctx.r3.u32 + 0xC, 8}, {TableBase(base, ctx.r3.u32), 0x1C}}; }
OUT(StageObjects_LoadStep) { return {{ctx.r3.u32 + 0x1C, 0x70}}; }
OUT(StageObjects_DrawObjects) { return {}; }
OUT(StageObjects_Unload) { return {{ctx.r3.u32 + 0x1C, 0x70}}; }
OUT(StageObjects_Load) { return {{ctx.r3.u32 + 0x1C, 0x70}}; }
OUT(StageObjects_Update) { return {{ctx.r3.u32 + 0x1C, 0x70}}; }
OUT(ScreenRect_Draw) { return {}; }
OUT(MotionSet_LoadXml) { return {{ctx.r3.u32 + 0x18, 8}, {TableBase(base, ctx.r3.u32), 0x1C}}; }
OUT(MotionTable_LoadFile) {
  const uint32_t v = TableBase(base, ctx.r3.u32);
  return {{v, 0x1C}, {ctx.r3.u32 + 0xC + Load32(base, v + 0xC) * 0x3C, 0x3C}};
}
OUT(MotionTable_Construct) { return {{ctx.r3.u32, 0xC}, {ctx.r3.u32 + Load32(base, 0x82001794), 0x20}}; }
OUT(App_Malloc) { return {}; }
OUT(App_AllocZeroed) { return {}; }
OUT(App_Free) { return {}; }
#undef OUT

enum class Result { Int, Float, Void };
enum class Check { Compare, Journal, Forward };
using NativeFn = void (*)(PPCContext&, u8*);
using OutFn = Ranges (*)(PPCContext&, u8*);
struct Function {
  const char* name;
  const char* symbol;
  GuestFn original;
  NativeFn native;
  OutFn outputs;
  Result result;
  Check check;
};

// The functions no test session reached (sites/retail/appdata_unreached.h): the original runs,
// except in check mode, which would report the first call.
constexpr const char* kUnreached[] = {
#define SF3_APPDATA_UNREACHED(name) #name,
#include "sites/retail/appdata_unreached.h"
#undef SF3_APPDATA_UNREACHED
};
constexpr bool IsUnreached(std::string_view name) {
  for (const char* n : kUnreached)
    if (name == n) return true;
  return false;
}
#define SF3_APPDATA(name, symbol, result, check) \
  {#name, #symbol, __imp__##symbol, Native_##name, Out_##name, Result::result, Check::check},
const Function kFunctions[] = {
#include "sites/retail/appdata_sites.h"
};
#undef SF3_APPDATA
#define SF3_APPDATA(name, symbol, result, check) kApp_##name,
enum FunctionIndex {
#include "sites/retail/appdata_sites.h"
};
#undef SF3_APPDATA

enum class Mode { kNative, kOff, kCheck };
Mode GetMode() {
  static const Mode mode = [] {
    const char* value = std::getenv("SF3_NATIVE_APPDATA");
    const std::string_view v = value ? value : "";
    const Mode m = v == "off" ? Mode::kOff : v == "check" ? Mode::kCheck : Mode::kNative;
    REXLOG_INFO("[sf3 appdata] application, resources, sound calls, saves and settings: {}",
                m == Mode::kNative  ? "native"
                : m == Mode::kCheck ? "originals, checked against native (SF3_NATIVE_APPDATA=check)"
                                    : "recompiled originals (SF3_NATIVE_APPDATA=off)");
    return m;
  }();
  return mode;
}
enum class Side { kNone, kOriginal, kNative };
thread_local Side t_side = Side::kNone;

std::atomic<uint32_t> g_calls[std::size(kFunctions)];
std::atomic<int> g_failures{0};

void Fail(const char* name, const std::string& what) {
  static std::mutex mutex;
  static std::map<std::string, int> reported;
  ++g_failures;
  std::lock_guard lock(mutex);
  if (reported[name]++ < 3) REXLOG_WARN("[sf3 appdata] {} differs: {}", name, what);
}

bool SameFloat(double a, double b) {
  return std::bit_cast<uint64_t>(a) == std::bit_cast<uint64_t>(b) || (std::isnan(a) && std::isnan(b));
}

void Compare(const Function& f, PPCContext& ctx, u8* base) {
  Ranges ranges = f.outputs(ctx, base);
  std::erase_if(ranges, [](const Range& r) { return r.at < 0x10000 || r.size == 0; });
  thread_local std::vector<u8> before, native;
  before.clear();
  native.clear();
  for (const Range& r : ranges) before.insert(before.end(), base + r.at, base + r.at + r.size);
  const PPCContext args = ctx;
  t_side = Side::kNative;
  f.native(ctx, base);
  const uint32_t n3 = ctx.r3.u32;
  const double nf1 = ctx.f1.f64;
  const uint32_t sp = ctx.r1.u32;
  for (const Range& r : ranges) native.insert(native.end(), base + r.at, base + r.at + r.size);
  const u8* from = before.data() + before.size();
  for (auto r = ranges.rbegin(); r != ranges.rend(); ++r) {
    from -= r->size;
    std::memcpy(base + r->at, from, r->size);
  }
  ctx = args;
  t_side = Side::kOriginal;
  f.original(ctx, base);
  t_side = Side::kNone;
  if (f.result == Result::Int && ctx.r3.u32 != n3)
    Fail(f.name, std::format("r3 is {:08X}, native {:08X} (args {:08X} {:08X} {:08X} {:08X})", ctx.r3.u32, n3,
                             args.r3.u32, args.r4.u32, args.r5.u32, args.r6.u32));
  if (f.result == Result::Float && !SameFloat(ctx.f1.f64, nf1))
    Fail(f.name, std::format("f1 is {}, native {} (args {} {} {:08X})", ctx.f1.f64, nf1, args.f1.f64, args.f2.f64,
                             args.r3.u32));
  if (sp != args.r1.u32) Fail(f.name, "the stack pointer moved");
  const u8* expected = native.data();
  for (const Range& r : ranges) {
    for (uint32_t i = 0; i < r.size; ++i) {
      if (base[r.at + i] == expected[i]) continue;
      Fail(f.name, std::format("memory at {:08X}+{:X} is {:02X}, native {:02X}", r.at, i, base[r.at + i], expected[i]));
      return;
    }
    expected += r.size;
  }
}

// The original once, its calls recorded; then the native version from the same memory and stack, its
// calls answered from the record. The original's result stands.
// The allocators that take the size first: operator new, App_Malloc, App_AllocZeroed, malloc, the engine's.
constexpr bool IsAllocator(uint32_t address) {
  return address == 0x821DD698 || address == 0x82175448 || address == 0x82175450 || address == 0x8220BCD0 || address == 0x821DFC08;
}

// Functions that fill the zeroed block they allocate themselves: the replay starts with it zeroed
// again and the result is compared as well.
bool FillsItsBlock(std::string_view name) { return name == "SortedIdIndex_Build" || name == "IdSlotIndex_Build"; }

void JournalCheck(const Function& f, PPCContext& ctx, u8* base) {
  CallJournal journal;
  journal.frame_top = ctx.r1.u32;
  journal.watch = f.outputs(ctx, base);
  std::erase_if(journal.watch, [](const Range& r) { return r.at < 0x10000 || r.size == 0; });
  Ranges start = journal.watch;
  start.push_back(StackWindow(ctx.r1.u32));
  const std::vector<uint8_t> before = Snapshot(base, start);
  const PPCContext args = ctx;
  CallJournal* const outer = t_journal;
  g_journal_used = true;
  t_journal = &journal;
  f.original(ctx, base);
  t_journal = outer;
  const std::vector<uint8_t> after = Snapshot(base, journal.watch);
  // The blocks the original allocated are live now, and the replay gets the same addresses: what the
  // native code stores in a new block before a call fills it would undo that call.
  Ranges fresh;
  const bool fills = FillsItsBlock(f.name);
  for (const JournalEntry& e : journal.entries)
    if (IsAllocator(e.target) && uint32_t(e.r3_out) >= 0x10000)
      fresh.push_back({uint32_t(e.r3_out), std::min<uint32_t>(uint32_t(e.r[0]), fills ? 0x100000 : 0x1000)});
  const std::vector<uint8_t> filled = Snapshot(base, fresh);
  if (fills)
    for (const Range& r : fresh) std::memset(base + r.at, 0, r.size);

  Restore(base, start, before);
  PPCContext native = args;
  journal.replaying = true;
  t_journal = &journal;
  try {
    f.native(native, base);
  } catch (const ReplayStopped&) {
  }
  t_journal = outer;
  const bool same_block = !fills || Snapshot(base, fresh) == filled;
  Restore(base, fresh, filled);
  std::string why = journal.mismatch;
  if (why.empty() && journal.next != journal.entries.size())
    why = std::format("the original made {} calls, native {}; the first missing is to {:08X}", journal.entries.size(),
                      journal.next, journal.entries[journal.next].target);
  if (why.empty() && f.result == Result::Int && ctx.r3.u32 != native.r3.u32)
    why = std::format("r3 is {:08X}, native {:08X}", ctx.r3.u32, native.r3.u32);
  if (why.empty() && f.result == Result::Float && !SameFloat(ctx.f1.f64, native.f1.f64))
    why = std::format("f1 is {}, native {}", ctx.f1.f64, native.f1.f64);
  if (why.empty() && native.r1.u32 != args.r1.u32) why = "the stack pointer moved";
  if (why.empty() && !same_block) why = "the block it allocated and filled";
  const u8* expected = after.data();
  for (const Range& r : journal.watch) {
    for (uint32_t i = 0; i < r.size && why.empty(); ++i)
      if (base[r.at + i] != expected[i])
        why = std::format("memory at {:08X}+{:X} is {:02X}, native {:02X}", r.at, i, expected[i], base[r.at + i]);
    expected += r.size;
  }
  if (!why.empty()) Fail(f.name, why);
  Restore(base, journal.watch, after);
}

void Checked(uint32_t index, PPCContext& ctx, u8* base) {
  const Function& f = kFunctions[index];
  if (t_side == Side::kNative) return f.native(ctx, base);
  if (t_side == Side::kOriginal || f.check == Check::Forward) return f.original(ctx, base);
  if (f.check == Check::Journal)
    JournalCheck(f, ctx, base);
  else
    Compare(f, ctx, base);
  if (g_calls[index]++ == 0) REXLOG_INFO("[sf3 appdata] first checked call: {} (r3 {:08X})", f.name, ctx.r3.u32);
  static std::atomic<uint32_t> total{0};
  const uint32_t n = ++total;
  if ((n & (n - 1)) == 0 || n % 100000 == 0)
    REXLOG_INFO("[sf3 appdata] {} calls of the game checked, {} differences so far", n, g_failures.load());
}

// Every hook comes here; the first native call of each function is logged, to show which ones a
// session reached.
void Run(uint32_t index, PPCContext& ctx, u8* base) {
  const Function& f = kFunctions[index];
  const Mode mode = GetMode();
  static const std::vector<bool> unreached = [] {
    std::vector<bool> v;
    for (const Function& g : kFunctions) v.push_back(IsUnreached(g.name));
    return v;
  }();
  if (mode == Mode::kOff || (mode == Mode::kNative && unreached[index])) return f.original(ctx, base);
  if (mode == Mode::kCheck) return Checked(index, ctx, base);
  static std::atomic_flag called[std::size(kFunctions)];
  if (!called[index].test(std::memory_order_relaxed) && !called[index].test_and_set())
    REXLOG_INFO("[sf3 appdata] first call: {}", f.name);
  f.native(ctx, base);
}

}  // namespace

using namespace sf3;
#include "sites/retail/appdata_journal_sites.h"

#define SF3_APPDATA_INNER(name, symbol, result, check) \
  extern "C" void sf3_appdata_##name(PPCContext& ctx, u8* base) { Run(kApp_##name, ctx, base); }
#define SF3_APPDATA(name, symbol, result, check)                 \
  REX_HOOK_RAW(symbol) {                                         \
    if (Journaling()) [[unlikely]]                               \
      return JournalCall(AddressOf(#symbol), symbol, ctx, base); \
    Run(kApp_##name, ctx, base);                                 \
  }
#include "sites/retail/appdata_sites.h"

#endif  // SF3_RETAIL
