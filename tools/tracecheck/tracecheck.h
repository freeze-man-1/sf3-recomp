// The offline side of src/hooks/sf3_trace.cpp (see tracecheck.cpp).
#pragma once

#include <cstdint>

#include "../../src/hooks/sf3_trace.h"

namespace sf3::trace::offline {

struct Discard {};  // this case is of no use (a trap, a loop without end)
extern bool g_vectors;  // whether the original used the vector unit in this case
extern uint32_t g_step_limit;  // loads and stores of the original before a case is given up

struct Info {
  const uint32_t* constants = nullptr;
  int constant_count = 0;
  const uint32_t* points = nullptr;  // where its branches lead
  int point_count = 0;
};
Info InfoOf(uint32_t address);

uint8_t Memory(uint32_t a);
void SetMemory(uint32_t a, uint8_t v);
void Point(uint32_t a);
// Makes up what a call returns, in the registers it may change (see Callee). known: the bytes the caller has touched since its last call.
// ints: the argument registers it reads; a local whose address is only left over in another stays as it is.
void Answer(PPCContext& ctx, void (*fn)(PPCContext&, u8*), uint32_t ints, uint32_t changes, uint32_t frame_top,
            const ByteMap& known);

uint64_t Draw();  // the case's next random number
float MadeFloat(uint64_t random);

// The AI's decision (AiPlan_Actions) goes through the whole battle: on random memory alone it hardly
// gets past its first loops. planning.cpp makes up a small battle and sensible answers for it.
constexpr uint32_t kPlanningFunction = 0x8210C5D0;
void MakeBattle(PPCContext& ctx);
// false: a call it has no answer for. result: what the call returns.
bool AnswerPlanning(PPCContext& ctx, void (*fn)(PPCContext&, u8*), uint32_t& result);

}  // namespace sf3::trace::offline
