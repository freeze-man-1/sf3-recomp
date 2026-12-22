// sf3 - the game's data tables (820CB220..820CFCF0 and the table code in its neighbours) as
// native C++ in the retail build. Bodies are in src/hooks/sf3_tables.cpp, which includes this
// with its own definitions:
//   SF3_TABLE(name, symbol)        an ordinary function
//   SF3_TABLE_ENUM(name, symbol)   int f(const char* word): an enum word to its number
//   SF3_TABLE_ROW(name, symbol)    char* f(record, text, count): reads one row, returns its end
//   SF3_TABLE_LOAD(name, symbol)   bool f(table, path): loads one file
//   SF3_TABLE_TEXTS(name, symbol)  bool f(table, path, texts): loads one .DSP file
//   SF3_TABLE_SET(name, symbol)    bool f(set, path, number): loads a file into a numbered set
//   SF3_TABLE_CALL(name, symbol, output)  a function on the game's own objects, checked on every
//                                  call (output: what it may write, see Output in sf3_tables.cpp)
// File names and column captions are from the disc (the captions are Big5 Chinese and English).

// Records: {size, count, data}, with the table's smallest and largest id behind it.
SF3_TABLE(TableRecords_At, sub_820CB220)
SF3_TABLE(TableRecords_Free, sub_820CB6A0)
SF3_TABLE(TableRecords_ResetIdRange, sub_820CB750)
SF3_TABLE(IdValueList_Find, sub_820CB378)

// Looking a record up by id.
SF3_TABLE(TableDirect_IdRange, sub_820C0000)
SF3_TABLE(TableDirect_SlotOfId, sub_820C0020)
SF3_TABLE(TableSorted_IndexOfId, sub_820C0068)
SF3_TABLE(Table_FindByIndexOfId, sub_820C0088)
SF3_TABLE(TableDense_FindById, sub_820C00D8)
SF3_TABLE(TableBy100_FindById, sub_820C00F0)
SF3_TABLE(TableSorted_BinarySearch, sub_820CB768)
SF3_TABLE(TableDirect_FindById, sub_820CB930)
SF3_TABLE(TableDirect_FreeSlots, sub_820CB9A8)
SF3_TABLE(TableDirect_BuildSlots, sub_820CB9E8)
SF3_TABLE(TableByCategory_IndexOfId, sub_820CBAE0)
SF3_TABLE(TableByCategory_BuildRanges, sub_820CBB90)
SF3_TABLE(TableLinear_FindById, sub_820CBD58)

// Id indexes over a record list (map events, map layout, the roster, motion sets): +4 the
// records, +10/+14 the smallest and largest id.
SF3_TABLE_CALL(IdSlotIndex_ComputeRange, sub_820CB488, IdRange)
SF3_TABLE_CALL(IdIndex_ComputeRange, sub_820CB620, IdRange)

// The effects manager (.\Module\FXManager.cpp, at 825E1804): 650 slots of 0x17C bytes. Loading,
// updating, drawing and freeing the effects stay recompiled.
SF3_TABLE_CALL(FxManager_SortPending, sub_820CCCB0, FxSlots)
SF3_TABLE_CALL(FxManager_Play, sub_820CCFA8, FxPlay)

// Reading the text files.
SF3_TABLE(Text_NextToken, sub_820CBDF0)
SF3_TABLE(Text_NextTokenW, sub_820CC248)
SF3_TABLE(CAetEntitySetBase_ReadHeader, sub_820CBE78)
SF3_TABLE(CUetEntitySetBase_ReadHeader, sub_820CC2F8)
SF3_TABLE(CAetEntitySetBase_iLoadFromFile, sub_820CBFE0)
SF3_TABLE(CUetEntitySetBase_iLoadFromFile, sub_820CC460)
SF3_TABLE(TableDirect_LoadAndIndex, sub_820CC168)
SF3_TABLE(TableByCategory_LoadAndIndex, sub_820CC1D8)
SF3_TABLE_TEXTS(CDescriptionManager_LoadFromFile, sub_820CC6D8)

// Enum words in the tables.
SF3_TABLE_ENUM(AbilityCondition_FromWord, sub_820CD840)
SF3_TABLE_ENUM(AbilityTiming_FromWord, sub_820CD988)
SF3_TABLE_ENUM(AbilityEffect_FromWord, sub_820CDA50)
SF3_TABLE_ENUM(AttackRangeType_FromWord, sub_820CE000)
SF3_TABLE_ENUM(AttackHeight_FromWord, sub_820CE0C8)
SF3_TABLE_ENUM(SkillRangeType_FromWord, sub_820CF640)
SF3_TABLE_ENUM(SkillEffect_FromWord, sub_820CF728)
SF3_TABLE(AttackType_FromLetter, sub_820CE148)
SF3_TABLE(Element_FromNumber, sub_820CF5C8)

// One row of each file.
SF3_TABLE_ROW(CharTable_ReadModelRow, sub_820CE190)
SF3_TABLE_ROW(CharTable_ReadSpecialAttackRow, sub_820CE498)
SF3_TABLE_ROW(CharTable_ReadStatsRow, sub_820CE720)
SF3_TABLE_ROW(CharTable_ReadEffectRow, sub_820CEB18)
SF3_TABLE_ROW(CharTable_ReadSoundRow, sub_820CECE0)
SF3_TABLE_ROW(CharTable_ReadCountryRow, sub_820CED48)
SF3_TABLE_ROW(CharTable_ReadTrailColorRow, sub_820CEDF0)
SF3_TABLE_ROW(AbilityTable_ReadRow, sub_820CDB38)
SF3_TABLE_ROW(SkillTable_ReadRow, sub_820CF930)
SF3_TABLE_ROW(ThingTable_ReadRow, sub_820CFC08)
SF3_TABLE_ROW(ItemTable_ReadRow, sub_820CF3B8)
SF3_TABLE_ROW(EquipTable_ReadStatsRow, sub_820CF0A0)
SF3_TABLE_ROW(EquipTable_ReadTraitRow, sub_820CF338)
SF3_TABLE_ROW(LegionTable_ReadRow, sub_820CF4B8)
SF3_TABLE_ROW(DomainTable_ReadRow, sub_820CF020)
SF3_TABLE_ROW(LevelUpTable_ReadRow, sub_820D9870)
SF3_TABLE_ROW(MissionTextTable_ReadRow, sub_820D9E78)
SF3_TABLE_ROW(RandomItemTable_ReadRow, sub_8212C850)
SF3_TABLE_ROW(BattleDialogueTable_ReadRow, sub_8212CC10)
SF3_TABLE_ROW(StateTraitTable_ReadRow, sub_8212E818)

// One file each.
SF3_TABLE_LOAD(CharTable_LoadModels, sub_820CE488)           // CHAR\CHAR.CP1
SF3_TABLE_LOAD(CharTable_LoadSpecialAttacks, sub_820CE710)   // CHAR\CHAR.CP2
SF3_TABLE_LOAD(CharTable_LoadStats, sub_820CEB00)            // CHAR\CHAR.CP3
SF3_TABLE_LOAD(CharTable_LoadEffects, sub_820CECC8)          // CHAR\CHAR.CP4
SF3_TABLE_LOAD(CharTable_LoadSounds, sub_820CED30)           // CHAR\CHAR.CP5
SF3_TABLE_LOAD(CharTable_LoadCountries, sub_820CEDD8)        // CHAR\CHAR.CP6
SF3_TABLE_LOAD(CharTable_LoadTrailColors, sub_820CF008)      // CHAR\CHAR.CP7
SF3_TABLE_LOAD(AbilityTable_Load, sub_820CDFF0)              // CHAR\ABILITY.APF
SF3_TABLE_LOAD(SkillTable_Load, sub_820CFBF8)                // SKILL\SKILL.SPF
SF3_TABLE_LOAD(ThingTable_Load, sub_820CFCE0)                // THING\THING.TPF
SF3_TABLE_LOAD(ItemTable_Load, sub_820CF4A8)                 // ITEM\ITEM.IPF
SF3_TABLE_LOAD(EquipTable_LoadStats, sub_820CF328)           // ITEM\EQUIP.EP1
SF3_TABLE_LOAD(EquipTable_LoadTraits, sub_820CF3A8)          // ITEM\EQUIP.EP2
SF3_TABLE_LOAD(LegionTable_Load, sub_820CF5B8)               // LEGION\LEGION.LPF
SF3_TABLE_LOAD(DomainTable_Load, sub_820CF090)               // LEGION\DOMAIN.DPF
SF3_TABLE_LOAD(LevelUpTable_Load, sub_820D99B8)              // MISC\2100001.UTF ...
SF3_TABLE_LOAD(MissionTextTable_Load, sub_820D9FD0)          // MISSION\MissionD.txt
SF3_TABLE_LOAD(RandomItemTable_Load, sub_8212C8A0)           // RANDITEM\2200001.RIT ...
SF3_TABLE_LOAD(BattleDialogueTable_Load, sub_8212CC90)       // MISC\BTLDLG.BDE
SF3_TABLE_LOAD(StateTraitTable_Load, sub_8212E8D0)          // ACTOR\STATE\*.AST

// Sets of loaded files, each kept under a number.
SF3_TABLE_SET(LevelUpTableSet_Add, sub_820D99C8)
SF3_TABLE_SET(RandomItemTableSet_Add, sub_8212C918)
SF3_TABLE_SET(StateTraitTableSet_Add, sub_8212E8E0)
