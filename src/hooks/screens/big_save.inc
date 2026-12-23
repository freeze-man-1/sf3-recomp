// leafgen: calls only.
// sf3 - part of src/hooks/sf3_screens.cpp (included inside its namespace): see there.
// The save list's state machine (Save_Update, the SaveFileList's slot 4): choosing a slot, the
// "overwrite?" box, writing the save (with the achievements it unlocks) and reading the five
// slots back from the storage device. The save list's other functions are in shared.inc.

}  // namespace

#define SF3_GUEST(symbol) extern "C" void symbol(PPCContext& __restrict, u8*);
SF3_GUEST(sub_820C70E0)  // Input_IsPressed(input, button, mode)
SF3_GUEST(sub_820C8758)  // swprintf(out, format, ...)
SF3_GUEST(sub_820C8BA0)  // (progress, stage number): notes where the game was saved
SF3_GUEST(sub_820C8F48)  // Game_ProgressStats(progress): the 0x20-byte play statistics
SF3_GUEST(sub_820C9368)  // (text table, character id): the character's name
SF3_GUEST(sub_820C9770)  // Text_Get(text table, id): a wide string
SF3_GUEST(sub_820C9848)  // PlaceName(text table, area, place): a wide string
SF3_GUEST(sub_820D3210)  // Roster_ListNation(roster, nation, count out, list out)
SF3_GUEST(sub_820D76E8)  // MsgBox_SetSelected(box, index)
SF3_GUEST(sub_820D8D38)  // MsgBoxManager_OpenV(manager, choices, texts, callback, owner, title): the box
SF3_GUEST(sub_820D8EB0)  // MsgBoxManager_OpenMessage(manager, callback, owner, message id): the box
SF3_GUEST(sub_8217E160)  // Sf3Audio_GetManager(): really the storage manager [825E2838]
SF3_GUEST(sub_8217E3A0)  // (storage: XContentGetDeviceState(manager): nonzero once a device is ready)
SF3_GUEST(sub_8217E4F0)  // (storage: starts enumerating the saves (manager, user, 0))
SF3_GUEST(sub_8217E6D0)  // (storage: the display name of enumerated save n (manager, n))
SF3_GUEST(sub_8217E6F8)  // (storage: the file name of enumerated save n (manager, n))
SF3_GUEST(sub_8217E720)  // Storage_ReadFile(manager, user, save, out, size in/out, 0)
SF3_GUEST(sub_8217F878)  // (storage manager, user, achievement, 0, 1, -1): awards an achievement
SF3_GUEST(sub_82180960)  // Storage_WriteFile(manager, user, file, display name, data, size, icon path, 1)
SF3_GUEST(sub_821666C0)  // SaveFileList_ReturnToCaller(list)
SF3_GUEST(sub_821667C8)  // SaveFileList_FormatSlotText(list, slot, save)
SF3_GUEST(sub_82166080)  // SaveFileList_MoveCursor(list)
SF3_GUEST(sub_821681C8)  // SLCharTable_IndexOf(id)
SF3_GUEST(sub_82168458)  // SLCheckDevice_SetState(node, state, flag)
SF3_GUEST(sub_821815C8)  // swprintf (the XAPI copy: a varargs wrapper, hand-hooked)
SF3_GUEST(sub_821FDB18)  // UITexture_Release(binding)
SF3_GUEST(sub_821FDE20)  // UITexture_Set(binding, texture)
SF3_GUEST(sub_821FDF08)  // UITexture_Init(binding)
SF3_GUEST(sub_821FE270)  // UINode_SetTexture(node, binding)
SF3_GUEST(sub_82209E00)  // sprintf
SF3_GUEST(sub_8220A910)  // memcpy
SF3_GUEST(sub_8220B288)  // wcscpy
#undef SF3_GUEST

namespace {

// ================================================================================================
// The save list (SaveFileList, 0x4D18 bytes). Slot i's block is at +i*0x27C: +0x8B4 used, +0x8B8
// broken, +0x8BC game cleared, +0x8C0 the file name, +0x900 the display name, +0x980 the empty
// text, +0xA7C "leader level", +0xA90 the leader's name. +0x88 the five slot icons, +0x9C 41
// character ids per slot, +0x8A0 the enumeration index of each slot (-1 none), +0x884/+0x888 the
// state and the next one, +0x89C the cursor, +0x88C/+0x890/+0x894/+0x898 the enumeration (count,
// "list the files", "read the files", the slot being read), +0x4CCC the "overwrite?" box and
// +0x4CD0 its answer, +0x4CD4 the slot being written, +0x1520/+0x1524 timers, +0x1528 the result
// (0 busy, 1 done, 2 no room, 3 failed, 5 broken), +0x152C/+0x1534 the block read from a file.
// ================================================================================================

constexpr uint32_t kSaveBlockSize = 0x3798;  // the 14232-byte progress block
constexpr uint32_t kSaveStorage = 0x825E2838;
constexpr uint32_t kSaveCheckDevice = 0x825E2210;

uint32_t SaveSlot(uint32_t list, uint32_t i) { return list + i * 0x27C; }
uint32_t SaveIcon(uint32_t list, uint32_t i) { return list + (i + 0x22) * 4; }
uint32_t SaveCharId(uint32_t list, uint32_t i, uint32_t index) { return list + (i * 41 + index + 0x27) * 4; }

uint32_t SaveStorageManager(PPCContext& ctx, u8* base) { return uint32_t(CallPure(ctx, base, 0x8217E160, sub_8217E160)); }

// fctiwz as the recompiled code does it: toward zero; NaN and too small give INT_MIN, too large INT_MAX.
int32_t SaveFctiwz(double v) {
  if (std::isnan(v)) return INT32_MIN;
  if (v >= double(INT32_MAX)) return INT32_MAX;
  if (v < double(INT32_MIN)) return INT32_MIN;
  return int32_t(v);
}

// Awards achievement `id` to the storage manager's user (the manager is asked for twice).
void SaveAward(PPCContext& ctx, u8* base, uint32_t id) {
  const uint32_t user = Load32(base, SaveStorageManager(ctx, base) + 4);
  G(8217F878, SaveStorageManager(ctx, base), user, id, 0, 1, uint32_t(-1));
}

// The character table of a save block (120 entries of 0x3C bytes from `entries`: +0 the level
// (signed byte), +1 the class (low 7 bits; 0xC = in the party), +0x38 the character id): each
// party character found in the 41-id table goes into slot `slot`'s portrait ids. Returns the
// party's highest level and its character (the first one with it). The save path accepts an
// index >= 0, the read path one != -1 (both < 41).
struct SaveLeader {
  int32_t level;
  int32_t id;
};
SaveLeader SaveCollectParty(PPCContext& ctx, u8* base, uint32_t list, uint32_t entries, uint32_t slot_field,
                            bool not_minus_one) {
  SaveLeader best{0, 0};
  for (uint32_t e = entries, n = 0x78; n != 0; --n, e += 0x3C) {
    const int32_t id = S32(Load32(base, e + 0x38));
    if (id <= 0 || (base[e + 1] & 0x7F) != 0xC) continue;
    const int32_t index = S32(uint32_t(G(821681C8, uint32_t(id))));
    if ((not_minus_one ? index != -1 : index >= 0) && index < 41)
      Store32(base, SaveCharId(list, Load32(base, list + slot_field) - (not_minus_one ? 1 : 0), uint32_t(index)),
              uint32_t(id));
    const int32_t level = int8_t(base[e]);
    if (level > best.level) best = {level, id};
  }
  return best;
}

// Slot `slot`'s icon node shows its icon (a texture binding at the frame's +0x360).
void SaveShowIcon(PPCContext& ctx, u8* base, uint32_t list, uint32_t binding, uint32_t cursor_field) {
  G(821FDF08, binding);
  G(821FDE20, binding, Load32(base, SaveIcon(list, Load32(base, list + cursor_field))));
  G(821FE270, Load32(base, list + 0x50), binding);
  G(821FDB18, binding);
}

// Gives back the icon of the slot being written (+0x4CD4).
void SaveReleaseIcon(PPCContext& ctx, u8* base, uint32_t list) {
  const uint32_t icon = Load32(base, SaveIcon(list, Load32(base, list + 0x4CD4)));
  if (icon == 0) return;
  CallVirtual(ctx, base, Load32(base, kResources), 0x44, icon);
  Store32(base, SaveIcon(list, Load32(base, list + 0x4CD4)), 0);
}

// Starts writing slot +0x4CD4 again: state 4 with the timers and the result cleared (the 0.0f
// copied from 82000CDC).
void SaveStartWriting(u8* base, uint32_t list) {
  Store32(base, list + 0x884, 4);
  Store32(base, list + 0x888, 4);
  Store32(base, list + 0x1524, Load32(base, 0x82000CDC));
  Store32(base, list + 0x1520, Load32(base, 0x82000CDC));
  Store32(base, list + 0x1528, 0);
}

// State 4, once: writes the game into slot +0x4CD4. The progress block ([GlobalManager+C4]+4) is
// copied to the frame's +0x7A0 with the play time (+0xC seconds) brought up to date from the
// clock ([825E7EB8] slot 0x1C, less the time noted at the last save, progress +0x37A8) and kept
// under 1000 hours; the display name is "NN. place hhh:mm". Then the result: 1 written (the slot
// texts, its game-clear mark and portraits, the leader's icon, level and name, and the
// achievements of the nation roster (nation 0xC) and the play statistics), 2 no room (every slot
// empty again), 3 failed, 5 the slot is broken; the old icon is given back on any but 1.
void SaveWrite(PPCContext& ctx, u8* base, uint32_t list, const Frame& frame) {
  const uint32_t block = frame.At(0x7A0);
  const uint32_t scratch = frame.At(0x50);
  {
    const uint32_t stage = Load32(base, Load32(base, 0x825E2340) + 0x10);  // g_AppFlow: the stage number
    G(820C8BA0, Load32(base, GM(ctx, base) + 0xC0), stage);
  }
  const uint32_t save = Load32(base, GM(ctx, base) + 0xC4);
  Store32(base, list + 0x1530, save);
  CallPure(ctx, base, 0x8220A910, sub_8220A910, block, save != 0 ? save + 4 : 0, kSaveBlockSize);
  {
    const uint32_t clock = Load32(base, 0x825E7EB8);
    const int32_t noted = S32(Load32(base, Load32(base, GM(ctx, base) + 0xC0) + 0x37A8));
    CallVirtual(ctx, base, clock, 0x1C);
    const double now = ctx.f1.f64;
    const double since = double(float(double(noted)));                          // fcfid, frsp
    const double before = double(float(double(S32(Load32(base, block + 0xC)))));  // fcfid, frsp
    const double played = double(float(double(float(now - since)) + before));    // fsubs, fadds
    const int32_t seconds = SaveFctiwz(played);
    // (the conversion goes through the frame's +0x50, whose low word is left behind there)
    Store64(base, scratch, uint64_t(int64_t(seconds)));
    Store32(base, block + 0xC, uint32_t(seconds));
  }
  int32_t seconds = S32(Load32(base, block + 0xC));
  if (seconds > 3599999) {
    seconds = 3599999;
    Store32(base, block + 0xC, uint32_t(seconds));
  }
  const int32_t hours = DivW(seconds, 3600);
  const int32_t minutes = DivW(seconds - hours * 3600, 60);
  const uint32_t place = uint32_t(
      G(820C9848, Load32(base, GM(ctx, base) + 0xC0), int32_t(int8_t(base[block])), int32_t(int8_t(base[block + 1]))));
  CallPure(ctx, base, 0x8220B288, sub_8220B288, frame.At(0x100), place);
  {
    const uint32_t cursor = Load32(base, list + 0x4CD4);
    // r9 and r10 as the original leaves them: the wrapper homes r5..r10 in this frame's +0x20..
    ctx.r9.u64 = 0xFFFFFFFF82000000ull;
    ctx.r10.u64 = SaveSlot(list, cursor);
    G(821815C8, SaveSlot(list, cursor) + 0x900, 0x820063EC,  // L"%02d. %s %3d:%02d"
      cursor + 1, frame.At(0x100), uint32_t(hours), uint32_t(minutes));
  }
  const uint32_t icon_path = frame.At(0x80);
  const uint32_t directory = uint32_t(CallVirtual(ctx, base, Load32(base, kResources), 8));
  CallPure(ctx, base, 0x82209E00, sub_82209E00, icon_path, 0x82000B40, directory, 0x820063C4);  // "%s%s", AG_SaveIcon.png
  const uint32_t storage = Load32(base, kSaveStorage);
  const uint32_t slot = SaveSlot(list, Load32(base, list + 0x4CD4));
  const uint32_t result = uint32_t(G(82180960, storage, Load32(base, storage + 4), slot + 0x8C0, slot + 0x900, block,
                                     kSaveBlockSize, icon_path, 1));
  if (result == 1) {
    Store32(base, list + 0x1528, 1);
    G(821667C8, list, Load32(base, list + 0x4CD4), block);
    Store32(base, SaveSlot(list, Load32(base, list + 0x4CD4)) + 0x8B4, 1);
    Store32(base, SaveSlot(list, Load32(base, list + 0x4CD4)) + 0x8BC,
            uint32_t(int32_t(int16_t(Load16(base, block + 0x147A)))));
    // The nation's roster: each member whose class is in the table at 82006300 (35 entries) unlocks
    // the achievement beside it (825C0868).
    const uint32_t members = frame.At(0x180);
    Store32(base, scratch, 0x78);
    G(820D3210, Load32(base, GM(ctx, base) + 0xAC), 0xC, scratch, members);
    for (int32_t i = 0; i < S32(Load32(base, scratch)); ++i) {
      const int32_t kind = int16_t(Load16(base, Load32(base, Load32(base, members + 4 * i) + 4) + 2));
      int32_t achievement = -1;
      for (uint32_t j = 0; j < 35; ++j)
        if (S32(Load32(base, 0x82006300 + 4 * j)) == kind) {
          achievement = S32(Load32(base, 0x825C0868 + 4 * j));
          break;
        }
      if (achievement != -1) SaveAward(ctx, base, uint32_t(achievement));
    }
    // The play statistics.
    const uint32_t stats = frame.At(0x60);
    CallPure(ctx, base, 0x8220A910, sub_8220A910, stats,
             uint32_t(G(820C8F48, Load32(base, GM(ctx, base) + 0xC0))), 0x20);
    if (int16_t(Load16(base, stats)) >= 50) SaveAward(ctx, base, 1);
    if (int16_t(Load16(base, stats + 2)) >= 500) SaveAward(ctx, base, 2);
    if (S32(Load32(base, stats + 0xC)) >= 100) SaveAward(ctx, base, 3);
    if (S32(Load32(base, stats + 0x10)) >= 10000) SaveAward(ctx, base, 4);
    if (int16_t(Load16(base, stats + 0x1C)) >= 1) SaveAward(ctx, base, 5);
    // The slot's portraits and its leader.
    for (uint32_t i = 0; i < 41; ++i) Store32(base, SaveCharId(list, Load32(base, list + 0x4CD4), i), uint32_t(-1));
    const SaveLeader leader = SaveCollectParty(ctx, base, list, block + 0x1B78, 0x4CD4, false);
    if (leader.id <= 0) return;
    if (const uint32_t old = Load32(base, SaveIcon(list, Load32(base, list + 0x4CD4))); old != 0) {
      CallVirtual(ctx, base, Load32(base, kResources), 0x44, old);
      Store32(base, SaveIcon(list, Load32(base, list + 0x4CD4)), 0);
      Store32(base, Load32(base, list + 0x50) + 0x49C, 0);
    }
    CallPure(ctx, base, 0x82209E00, sub_82209E00, members, 0x82005F48, uint32_t(leader.id));  // US%03d
    const uint32_t texture = uint32_t(CallVirtual(ctx, base, Load32(base, kResources), 0x40, members, 0));
    Store32(base, SaveIcon(list, Load32(base, list + 0x4CD4)), texture);
    G(820C8758, SaveSlot(list, Load32(base, list + 0x4CD4)) + 0xA7C, 0x82005F3C, Load32(base, list + 0x4D14),
      leader.level);  // L"%s %d"
    const uint32_t name = uint32_t(G(820C9368, Load32(base, GM(ctx, base) + 0xC0), uint32_t(leader.id)));
    CallPure(ctx, base, 0x8220B288, sub_8220B288, SaveSlot(list, Load32(base, list + 0x4CD4)) + 0xA90, name);
    return;
  }
  if (result == 3) {
    Store32(base, list + 0x1528, 3);
  } else if (result == 2) {
    Store32(base, list + 0x1528, 2);
    for (uint32_t i = 0; i < 5; ++i) {
      const uint32_t s = SaveSlot(list, i);
      Store32(base, s + 0x8B4, 0);
      CallPure(ctx, base, 0x8220B288, sub_8220B288, s + 0x900, 0x82001F30);  // L""
      G(820C8758, s + 0x980, 0x82002350, Load32(base, list + 0x4CDC));      // L"%s"
    }
  } else if (result == 5) {
    Store32(base, list + 0x1528, 5);
    Store32(base, SaveSlot(list, Load32(base, list + 0x4CD4)) + 0x8B4, 0);
    Store32(base, SaveSlot(list, Load32(base, list + 0x4CD4)) + 0x8B8, 1);
    CallPure(ctx, base, 0x8220B288, sub_8220B288, SaveSlot(list, Load32(base, list + 0x4CD4)) + 0x900, 0x82001F30);
    G(820C8758, SaveSlot(list, Load32(base, list + 0x4CD4)) + 0x980, 0x82002350, Load32(base, list + 0x4CE0));
  }
  SaveReleaseIcon(ctx, base, list);
}

// State 1, once the enumeration is done (storage +0xF44 set, +0xF48/+0xF6C/+0xF7C clear): +0x88C
// the number of saves (none: result 1). With +0x890 set, the five slots are emptied and each
// enumerated save whose file name matches a slot's (+0x8C0) is put there (+0x8A0 its index, the
// display name). Then, with +0x894 set and the storage not busy (+0x1140), one save per call: the
// slot read last time (+0x898 - 1) gets its texts from the block (+0x1534, read in full: size
// +0x152C 0x3798; else it is broken), portraits, leader icon, level and name; and the next slot's
// file is read. After the fifth, result 1.
void SaveListFiles(PPCContext& ctx, u8* base, uint32_t list, const Frame& frame) {
  const uint32_t storage = Load32(base, kSaveStorage);
  if (Load32(base, storage + 0xF44) == 0 || Load32(base, storage + 0xF48) != 0 || Load32(base, storage + 0xF6C) != 0 ||
      Load32(base, storage + 0xF7C) != 0)
    return;
  const uint32_t count = Load32(base, storage + 0xF74);
  Store32(base, list + 0x88C, count);
  if (S32(count) <= 0) return Store32(base, list + 0x1528, 1);
  if (Load32(base, list + 0x890) != 0) {
    Store32(base, list + 0x898, 0);
    for (uint32_t i = 0; i < 5; ++i) {
      const uint32_t s = SaveSlot(list, i);
      Store32(base, list + 0x8A0 + 4 * i, uint32_t(-1));
      Store32(base, s + 0x8B4, 0);
      CallPure(ctx, base, 0x8220B288, sub_8220B288, s + 0x900, 0x82001F30);  // L""
      G(820C8758, s + 0x980, 0x82002350, Load32(base, list + 0x4CDC));      // L"%s"
    }
    const uint32_t name = frame.At(0x80);
    for (uint32_t n = 0; n < Load32(base, list + 0x88C); ++n) {
      // (the file name is copied to the frame and compared byte by byte, inline in the original)
      uint32_t from = uint32_t(G(8217E6F8, Load32(base, kSaveStorage), n));
      for (uint32_t to = name;; ++from, ++to) {
        base[to] = base[from];
        if (base[to] == 0) break;
      }
      for (uint32_t i = 0; i < 5; ++i) {
        const uint32_t file = SaveSlot(list, i) + 0x8C0;
        uint32_t k = 0;
        while (base[name + k] != 0 && base[name + k] == base[file + k]) ++k;
        if (base[name + k] != base[file + k]) continue;
        Store32(base, list + 0x8A0 + 4 * i, n);
        const uint32_t shown = uint32_t(G(8217E6D0, Load32(base, kSaveStorage), n));
        CallPure(ctx, base, 0x8220B288, sub_8220B288, SaveSlot(list, i) + 0x900, shown);
        break;
      }
    }
    Store32(base, list + 0x890, 0);
  }
  if (Load32(base, list + 0x894) == 0) return;
  if (Load32(base, Load32(base, kSaveStorage) + 0x1140) != 0) return;
  int32_t k = S32(Load32(base, list + 0x898));
  if (k > 5) return;
  if (k > 0) {
    const uint32_t prev = SaveSlot(list, uint32_t(k - 1));
    if (S32(Load32(base, list + 0x8A0 + 4 * uint32_t(k - 1))) == -1) {
      Store32(base, prev + 0x8B4, 0);
    } else if (Load32(base, list + 0x152C) != kSaveBlockSize) {
      Store32(base, prev + 0x8B4, 0);
      Store32(base, SaveSlot(list, Load32(base, list + 0x898) - 1) + 0x8B8, 1);
      G(820C8758, SaveSlot(list, Load32(base, list + 0x898) - 1) + 0x980, 0x82002350, Load32(base, list + 0x4CE0));
    } else {
      Store32(base, prev + 0x8B4, 1);
      Store32(base, SaveSlot(list, Load32(base, list + 0x898) - 1) + 0x8BC,
              uint32_t(int32_t(int16_t(Load16(base, list + 0x29AE)))));
      G(821667C8, list, Load32(base, list + 0x898) - 1, list + 0x1534);
      const SaveLeader leader = SaveCollectParty(ctx, base, list, list + 0x30AC, 0x898, true);
      if (leader.id > 0) {
        const uint32_t path = frame.At(0x180);
        CallPure(ctx, base, 0x82209E00, sub_82209E00, path, 0x82005F48, uint32_t(leader.id));  // US%03d
        const uint32_t texture = uint32_t(CallVirtual(ctx, base, Load32(base, kResources), 0x40, path, 0));
        Store32(base, SaveIcon(list, Load32(base, list + 0x898) - 1), texture);
        const uint32_t s = SaveSlot(list, Load32(base, list + 0x898) - 1);
        G(820C8758, s + 0xA7C, 0x82005F3C, Load32(base, list + 0x4D14), leader.level);  // L"%s %d"
        const uint32_t name = uint32_t(G(820C9368, Load32(base, GM(ctx, base) + 0xC0), uint32_t(leader.id)));
        CallPure(ctx, base, 0x8220B288, sub_8220B288, SaveSlot(list, Load32(base, list + 0x898) - 1) + 0xA90, name);
      }
    }
    k = S32(Load32(base, list + 0x898));
    if (k == 5) {
      Store32(base, list + 0x894, 0);
      Store32(base, list + 0x1528, 1);
    }
  }
  if (k >= 5) return;
  const uint32_t index = Load32(base, list + 0x8A0 + 4 * uint32_t(k));
  if (S32(index) != -1) {
    Store32(base, list + 0x152C, kSaveBlockSize);
    const uint32_t manager = Load32(base, kSaveStorage);
    G(8217E720, manager, Load32(base, manager + 4), index, list + 0x1534, list + 0x152C, 0);
  }
  Store32(base, list + 0x898, Load32(base, list + 0x898) + 1);
}

// Save_Update(list, f1 dt): takes the next state (+0x888 -> +0x884), then
//   1: lists the saves on the device (starting the enumeration while the timer +0x1524 is not
//      above 0), then counts the timer up; once the result (+0x1528) is set and 3 seconds have
//      passed, goes to 2 and shows the selected slot's icon;
//   2: the slot choice: A (OK sound) with a ready device writes into the cursor's slot (state 4),
//      or asks first (state 3) if it is used; without a device the device check goes to 3. B
//      (cancel sound) leaves (from the game-clear flow, caller 3, through the "not saved" message
//      0xF), button 4 goes back to the device check (2). Then the cursor moves;
//   3: the "overwrite?" Yes/No box (texts 0x27B7, 0x27B6, title +0x4D04, Yes selected): Yes
//      writes (or, with no device, back to the device check, 3), No goes back to 2;
//   4: writes the save the first time (SaveWrite) and counts the timer up; 3 seconds after a
//      result, back to 2 (result 1) or 5, the written slot's icon shown;
//   5: waits for A or B (OK sound), then 2.
void Native_Save_Update(PPCContext& ctx, u8* base) {
  const uint32_t list = ctx.r3.u32;
  const double dt = ctx.f1.f64;
  Frame frame(ctx, base, 0x3FA0);
  const uint32_t input = Load32(base, GM(ctx, base));
  if (Load32(base, list + 0x884) != Load32(base, list + 0x888)) Store32(base, list + 0x884, Load32(base, list + 0x888));
  const uint32_t binding = frame.At(0x360);
  // The timer +0x1524 counts up by dt; the result +0x1528 as it was before.
  auto count_up = [&] {
    const int32_t result = S32(Load32(base, list + 0x1528));
    const float t = float(dt + double(LoadF32(base, list + 0x1524)));
    StoreF32(base, list + 0x1524, t);
    return std::pair{result, double(t)};
  };
  switch (S32(Load32(base, list + 0x884))) {
    case 1: {
      if (!(double(LoadF32(base, list + 0x1524)) > double(LoadF32(base, 0x82000CDC)))) {
        const uint32_t user = Load32(base, SaveStorageManager(ctx, base) + 4);
        G(8217E4F0, SaveStorageManager(ctx, base), user, 0);
      }
      const auto [result, t] = count_up();
      if (result > 0) {
        if (t < double(LoadF32(base, 0x82001638))) return;  // 3 seconds
        Store32(base, list + 0x888, 2);
        if (Load32(base, SaveIcon(list, Load32(base, list + 0x89C))) == 0) return;
        return SaveShowIcon(ctx, base, list, binding, 0x89C);
      }
      return SaveListFiles(ctx, base, list, frame);
    }
    case 2: {
      if (uint32_t(G(820C70E0, input, kButtonA, 0)) != 0) {
        PlayCue(ctx, base, kCueOk);
        if (uint32_t(G(8217E3A0, Load32(base, kSaveStorage))) != 0) {
          const uint32_t cursor = Load32(base, list + 0x89C);
          if (Load32(base, SaveSlot(list, cursor) + 0x8B4) != 0) {
            Store32(base, list + 0x888, 3);
          } else {
            Store32(base, list + 0x4CD4, cursor);
            SaveStartWriting(base, list);
          }
        } else {
          G(82168458, Load32(base, kSaveCheckDevice), 3, 1);
        }
      } else if (uint32_t(G(820C70E0, input, kButtonB, 0)) != 0) {
        PlayCue(ctx, base, kCueCancel);
        if (Load32(base, list + 0x2C) == 3) {
          const uint32_t box = uint32_t(G(820D8EB0, Load32(base, GM(ctx, base) + 0xF8), 0x821670A0, list, 0xF));
          G(820D76E8, box, 0);  // (callback SaveFileList_OnSavedMessage)
        } else {
          G(821666C0, list);
        }
      } else if (uint32_t(G(820C70E0, input, 4, 0)) != 0) {
        G(82168458, Load32(base, kSaveCheckDevice), 2, 1);
      }
      G(82166080, list);
      return;
    }
    case 3: {
      const uint32_t answer = Load32(base, list + 0x4CD0);
      if (answer == 0 && Load32(base, list + 0x4CCC) == 0) {
        Store32(base, frame.At(0x50), Text(ctx, base, Load32(base, GM(ctx, base) + 0xC0), 0x27B7));
        Store32(base, frame.At(0x54), Text(ctx, base, Load32(base, GM(ctx, base) + 0xC0), 0x27B6));
        const uint32_t box = uint32_t(G(820D8D38, Load32(base, GM(ctx, base) + 0xF8), 2, frame.At(0x50), 0x82165428,
                                        list, Load32(base, list + 0x4D04)));  // SaveFileList_OnMessageBox
        Store32(base, list + 0x4CCC, box);
        G(820D76E8, box, 0);
      } else if (answer == 1) {
        if (uint32_t(G(8217E3A0, Load32(base, kSaveStorage))) != 0) {
          Store32(base, list + 0x4CD0, 0);
          Store32(base, list + 0x4CD4, Load32(base, list + 0x89C));
          SaveStartWriting(base, list);
        } else {
          G(82168458, Load32(base, kSaveCheckDevice), 3, 1);
        }
      } else if (answer == 2) {
        Store32(base, list + 0x4CD0, 0);
        Store32(base, list + 0x888, 2);
      }
      return;
    }
    case 4: {
      const auto [result, t] = count_up();
      if (result > 0) {
        if (t < double(LoadF32(base, 0x82001638))) return;  // 3 seconds
        Store32(base, list + 0x888, result == 1 ? 2 : 5);
        if (Load32(base, SaveIcon(list, Load32(base, list + 0x4CD4))) != 0)
          return SaveShowIcon(ctx, base, list, binding, 0x4CD4);
        Store32(base, Load32(base, list + 0x50) + 0x49C, 0);
        return;
      }
      if (result == 0) SaveWrite(ctx, base, list, frame);
      return;
    }
    case 5:
      if (uint32_t(G(820C70E0, input, kButtonA, 0)) != 0 || uint32_t(G(820C70E0, input, kButtonB, 0)) != 0) {
        PlayCue(ctx, base, kCueOk);
        Store32(base, list + 0x888, 2);
      }
      return;
    default:
      return;
  }
}
// The list, the icon node's +0x49C (cleared in state 4), and the storage manager's state that the
// enumeration and Storage_ReadFile change between the reads (shared.inc's W_Storage).
void W_Save_Update(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  w.push_back({c.r3.u32, 0x4D18});
  W_Storage(w, base);
  if (const uint32_t node = Load32(base, c.r3.u32 + 0x50)) w.push_back({node + 0x49C, 4});
}
