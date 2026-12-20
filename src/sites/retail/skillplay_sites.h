// sf3 - skill playback (82122608..82128738) and the XML reader it uses, as native C++ in the retail
// build. Bodies are in src/hooks/sf3_skillplay.cpp, which includes this with its own definition of
//   SF3_SKILL(name, symbol, result, output)
//     result: what the function returns (Int in r3, Float in f1, or Void)
//     output: the memory it writes, for the check (see Output in sf3_skillplay.cpp)
// The rest of the area (loading the skill scripts, cameras, movies, sounds and effects) stays
// recompiled: it drives engine objects.

// The engine's XML reader (in the engine UI area): nodes {+0 name, +4 next, +8 children, +C
// attributes, +1C text}, child lists {+4 first, +C cursor, +10 search cursor, +14 attribute array,
// +20 its size}, attributes {+0 name, +4 value, +8 next}.
SF3_SKILL(Xml_Name, sub_82202868, Int, None)
SF3_SKILL(Xml_FirstChild, sub_82202950, Int, ListR3)
SF3_SKILL(Xml_NextChild, sub_82202870, Int, ListR3)
SF3_SKILL(Xml_FindChild, sub_82202890, Int, ListR3)
SF3_SKILL(Xml_FindNextChild, sub_822028E8, Int, ListR3)
SF3_SKILL(Xml_Text, sub_82202AA8, Int, None)
SF3_SKILL(Xml_Children, sub_82202AB0, Int, None)
SF3_SKILL(Xml_Attribute, sub_82202AB8, Int, None)
SF3_SKILL(Xml_AttributeAt, sub_82202B20, Int, None)

// The same, called from the game, and typed attribute values: "TYPE(value)".
SF3_SKILL(SkillXml_Name, sub_82123970, Int, None)
SF3_SKILL(SkillXml_FirstChild, sub_82123978, Int, ListR3)
SF3_SKILL(SkillXml_NextChild, sub_82123980, Int, ListR3)
SF3_SKILL(SkillXml_FindChild, sub_82123988, Int, ListR3)
SF3_SKILL(SkillXml_FindNextChild, sub_82123990, Int, ListR3)
SF3_SKILL(SkillXml_Text, sub_82123998, Int, None)
SF3_SKILL(SkillXml_Children, sub_821239A0, Int, None)
SF3_SKILL(SkillXml_Attribute, sub_821239A8, Int, None)
SF3_SKILL(SkillXml_AttributeAt, sub_821239B0, Int, None)
SF3_SKILL(SkillXml_FirstChildName, sub_821239B8, Int, ChildrenOfR3)
SF3_SKILL(SkillXml_CountChildren, sub_82123BA8, Int, ChildrenOfR3)
SF3_SKILL(SkillXml_CountDescendants, sub_82123C10, Int, Tree)
SF3_SKILL(SkillXml_IsTypedDocument, sub_821247C0, Int, None)
SF3_SKILL(TypedValue_Type, sub_821234A8, Int, None)
SF3_SKILL(TypedValue_Text, sub_82123530, Int, None)
SF3_SKILL(TypedValue_Float, sub_821235A0, Float, None)
SF3_SKILL(TypedValue_Int, sub_821235C8, Int, None)
SF3_SKILL(TypedValue_EnumInt, sub_821237A0, Int, None)
SF3_SKILL(TypedValue_String, sub_82123898, Int, WordR4)
SF3_SKILL(TypedValue_CopyString, sub_82124758, Void, CopyR4)
SF3_SKILL(SkillXml_ReadFloat, sub_82123A40, Int, WordR5)
SF3_SKILL(SkillXml_ReadInt, sub_82123A88, Int, WordR5)
SF3_SKILL(SkillXml_ReadEnum, sub_82123B10, Int, WordR5)
SF3_SKILL(SkillXml_ReadByte, sub_82123C90, Int, WordR5)
SF3_SKILL(SkillXml_ReadShort, sub_82123CD8, Int, WordR5)
SF3_SKILL(SkillXml_ReadString, sub_821248D0, Int, CopyR5)

// Skill playback.
SF3_SKILL(SkillTable_FindEntry, sub_82122608, Int, None)
SF3_SKILL(SkillSlot_StartFade, sub_82123138, Void, Slot)
SF3_SKILL(SkillSlots_Add, sub_82123350, Int, Slots)
SF3_SKILL(SkillPlay_StateOfName, sub_82124230, Int, None)
SF3_SKILL(SkillPlay_Unlink, sub_82124488, Int, Unlink)
SF3_SKILL(Color_Lerp, sub_821244D8, Int, None)
SF3_SKILL(Vec3_IsFlat, sub_82128020, Int, None)
SF3_SKILL(SkillPlay_PushEvent, sub_821280C8, Int, Events)
