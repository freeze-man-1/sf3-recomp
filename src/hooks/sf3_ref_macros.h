// sf3 - the memory and call macros of a traced copy of recompiled code (tools/refgen.py, see
// sf3_battleui_check.h). Include after the recompiler's header (sf3_retail_pch.h), right before
// the generated file: it replaces the recompiler's memory macros for the rest of the file.
#pragma once

#include "sf3_battleui_check.h"

#define SF3_REF_CALL(address, fn, c, b) ::sf3::check::RefCall((address), (c))
#define SF3_REF_INDIRECT(target, c, b) ::sf3::check::RefCall(uint32_t(target), (c))
#define SF3_REF_LOAD(x, n) ::sf3::check::RefLoad(base, uint32_t(x), (n))
#define SF3_REF_STORE(x, y, n) ::sf3::check::RefStore(uint32_t(x), uint64_t(y), (n))
#define SF3_REF_STOREV(x, v) ::sf3::check::RefStoreVector(uint32_t(x), (v))
#undef REX_RAW_ADDR
#define REX_RAW_ADDR(x) ::sf3::check::RefVector(base, uint32_t(x))
#undef REX_LOAD_U8
#undef REX_LOAD_U16
#undef REX_LOAD_U32
#undef REX_LOAD_U64
#undef REX_STORE_U8
#undef REX_STORE_U16
#undef REX_STORE_U32
#undef REX_STORE_U64
#undef REX_STACK_LOAD_U8
#undef REX_STACK_LOAD_U16
#undef REX_STACK_LOAD_U32
#undef REX_STACK_LOAD_U64
#undef REX_STACK_STORE_U8
#undef REX_STACK_STORE_U16
#undef REX_STACK_STORE_U32
#undef REX_STACK_STORE_U64
#undef REX_MM_LOAD_U8
#undef REX_MM_LOAD_U16
#undef REX_MM_LOAD_U32
#undef REX_MM_LOAD_U64
#undef REX_MM_STORE_U8
#undef REX_MM_STORE_U16
#undef REX_MM_STORE_U32
#undef REX_MM_STORE_U64
#define REX_LOAD_U8(x) u8(SF3_REF_LOAD(x, 1))
#define REX_LOAD_U16(x) u16(SF3_REF_LOAD(x, 2))
#define REX_LOAD_U32(x) u32(SF3_REF_LOAD(x, 4))
#define REX_LOAD_U64(x) u64(SF3_REF_LOAD(x, 8))
#define REX_STORE_U8(x, y) SF3_REF_STORE(x, u8(y), 1)
#define REX_STORE_U16(x, y) SF3_REF_STORE(x, u16(y), 2)
#define REX_STORE_U32(x, y) SF3_REF_STORE(x, u32(y), 4)
#define REX_STORE_U64(x, y) SF3_REF_STORE(x, u64(y), 8)
#define REX_STACK_LOAD_U8(x) REX_LOAD_U8(x)
#define REX_STACK_LOAD_U16(x) REX_LOAD_U16(x)
#define REX_STACK_LOAD_U32(x) REX_LOAD_U32(x)
#define REX_STACK_LOAD_U64(x) REX_LOAD_U64(x)
#define REX_STACK_STORE_U8(x, y) REX_STORE_U8(x, y)
#define REX_STACK_STORE_U16(x, y) REX_STORE_U16(x, y)
#define REX_STACK_STORE_U32(x, y) REX_STORE_U32(x, y)
#define REX_STACK_STORE_U64(x, y) REX_STORE_U64(x, y)
#define REX_MM_LOAD_U8(x) REX_LOAD_U8(x)
#define REX_MM_LOAD_U16(x) REX_LOAD_U16(x)
#define REX_MM_LOAD_U32(x) REX_LOAD_U32(x)
#define REX_MM_LOAD_U64(x) REX_LOAD_U64(x)
#define REX_MM_STORE_U8(x, y) REX_STORE_U8(x, y)
#define REX_MM_STORE_U16(x, y) REX_STORE_U16(x, y)
#define REX_MM_STORE_U32(x, y) REX_STORE_U32(x, y)
#define REX_MM_STORE_U64(x, y) REX_STORE_U64(x, y)
