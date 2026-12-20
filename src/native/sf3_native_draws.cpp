// sf3 - the native renderer's view of the game's draws (see sf3_native_draws.h).
//
// Device state a draw reads (device 40001A00, NOTES.md "Native renderer step 2" and "step 5"):
//   +11820  the vertex declaration: a D3D resource (24-byte header), the element count at +0x18
//           and 12-byte elements from +0x34: stream:16 offset:16, type:32, method:8 usage:8
//           usage index:8, one internal byte
//   +12436  the index buffer: resource header, then the data's address (+0x18) and size (+0x1C);
//           the swap mode in the top bits of the first word
//   fetch constant 95 - n  stream n's vertex fetch constant (address, size, swap mode)
//   +10548 + 4*6  PA_CL_VTE_CNTL: 0 in the low 6 bits when the viewport transform is off
// Strides come from SetStreamSource (821892D8), hooked here. The inline draws (BeginVertices,
// BeginIndexedVertices) return pointers into the command ring, which the game fills before its
// next draw call: their data is copied then (or at the frame's end).

#include "sf3_native_draws.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <format>
#include <mutex>
#include <set>
#include <unordered_map>
#include <unordered_set>
#include <string>

#include <rex/logging/log_category.h>
#include <rex/ppc/context.h>
#include <rex/ppc/hook.h>

namespace sf3::native::draws {

bool g_on = false;  // set by sf3::native::Attach, before the game runs

namespace {

constexpr uint32_t kDevice = 0x40001A00u;
constexpr uint32_t kDecl = kDevice + 11820;
constexpr uint32_t kIndexBuffer = kDevice + 12436;
constexpr uint32_t kVteCntl = kDevice + 10548 + 4 * 6;
constexpr uint32_t kFetch = kDevice + 48 * 24;
constexpr uint32_t kPhysicalView = 0xA0000000u;
constexpr uint32_t kMaxBytes = 16u << 20;  // per stream or index list: larger is not captured

constexpr uint32_t kBeginVertices = 0x82225438u, kBeginIndexed = 0x82225928u,
                   kDrawVertices = 0x82225EE8u, kDrawIndexed = 0x822262D8u;

std::atomic<const uint8_t*> g_base{nullptr};

uint32_t BE32(const uint8_t* base, uint32_t a) {
  uint32_t v;
  std::memcpy(&v, base + a, 4);
  return __builtin_bswap32(v);
}

// Copies with the Xenos swap mode: 0 none, 1 8in16, 2 8in32, 3 16in32.
void CopySwap(uint8_t* out, const uint8_t* in, size_t bytes, uint32_t endian) {
  std::memcpy(out, in, bytes);
  if (endian == 1) {
    for (size_t i = 0; i + 2 <= bytes; i += 2) std::swap(out[i], out[i + 1]);
  } else if (endian == 2) {
    for (size_t i = 0; i + 4 <= bytes; i += 4) {
      uint32_t v;
      std::memcpy(&v, out + i, 4);
      v = __builtin_bswap32(v);
      std::memcpy(out + i, &v, 4);
    }
  } else if (endian == 3) {
    for (size_t i = 0; i + 4 <= bytes; i += 4) {
      uint32_t v;
      std::memcpy(&v, out + i, 4);
      v = (v >> 16) | (v << 16);
      std::memcpy(out + i, &v, 4);
    }
  }
}

struct StreamSource {
  uint32_t buffer = 0, offset = 0, stride = 0;
};

// An inline draw waiting for its data (Begin... returned, the game is filling the space).
struct Pending {
  Draw draw;
  uint32_t pp_vertices = 0, pp_indices = 0;  // where BeginIndexedVertices writes its pointers
  uint32_t vertices = 0, indices = 0;        // the data pointers, once known
  uint32_t vertex_bytes = 0, index_bytes = 0;
};

// The command ring and the game's buffers are above 0x40000000; anything lower is not a pointer.
bool Plausible(uint32_t address) { return address >= 0x40000000u; }

struct State {
  std::mutex mutex;                    // ready, stats
  std::shared_ptr<Frame> ready;        // the newest finished frame
  // Game thread only:
  StreamSource streams[16];
  std::unique_ptr<Frame> frame = std::make_unique<Frame>();
  uint64_t frame_number = 0;
  bool has_pending = false;
  Pending pending;
  std::set<std::string> layouts;  // the census: each layout logged once
  std::unordered_set<uint64_t> layout_keys;  // the layouts looked at
  std::unordered_map<uint32_t, uint64_t> shaders;  // shader object -> container hash
  uint32_t creating = 0;                           // the container a Create call was given
  std::shared_ptr<const Constants> constants;      // the last draw's
  // Stats, logged every 600 frames.
  uint64_t draws[4] = {}, bytes = 0, skipped = 0, frames = 0;
};
State& S() {
  static State* s = new State;  // the game thread may still draw during static teardown
  return *s;
}

int Kind(uint32_t function) {
  switch (function) {
    case kBeginVertices: return 0;
    case kBeginIndexed: return 1;
    case kDrawVertices: return 2;
    default: return 3;
  }
}
const char* kKindName[4] = {"BeginVertices", "BeginIndexedVertices", "DrawVertices",
                            "DrawIndexedVertices"};

bool ReadDecl(const uint8_t* base, Draw& d) {
  d.decl = BE32(base, kDecl);
  if (!d.decl) return false;
  const uint32_t count = BE32(base, d.decl + 0x18);
  if (count == 0 || count > 16) return false;
  for (uint32_t i = 0; i < count; ++i) {
    const uint32_t a = d.decl + 0x34 + 12 * i;
    const uint32_t w0 = BE32(base, a), w2 = BE32(base, a + 8);
    Element e;
    e.stream = uint16_t(w0 >> 16);
    e.offset = uint16_t(w0);
    e.type = BE32(base, a + 4);
    e.usage = uint8_t(w2 >> 16);
    e.usage_index = uint8_t(w2 >> 8);
    d.elements.push_back(e);
  }
  d.screen_space = (BE32(base, kVteCntl) & 0x3F) == 0;
  return true;
}

void Census(const Draw& d, uint32_t stride0) {
  State& s = S();
  static const char* kUsage[] = {"POSITION", "BLENDWEIGHT", "BLENDINDICES", "NORMAL", "PSIZE",
                                 "TEXCOORD", "TANGENT", "BINORMAL", "TESSFACTOR", "POSITIONT",
                                 "COLOR", "FOG", "DEPTH", "SAMPLE"};
  // Formatting the line for every draw cost more than the draw's capture: only a layout not seen
  // before (declaration object, stride, kind, screen space) is formatted.
  const uint64_t key = (uint64_t(d.decl) << 32) ^ (uint64_t(stride0) << 8) ^
                       (uint64_t(Kind(d.function)) << 1) ^ uint64_t(d.screen_space);
  if (s.layouts.size() >= 80 || !s.layout_keys.insert(key).second) return;
  std::string line = std::format("{} stride {}{}:", kKindName[Kind(d.function)], stride0,
                                 d.screen_space ? " screen" : "");
  for (const Element& e : d.elements) {
    uint32_t size;
    line += std::format(" {}{}@{}.{} {}", e.usage < 14 ? kUsage[e.usage] : "?", e.usage_index,
                        e.stream, e.offset, TypeName(e.type, &size));
  }
  if (s.layouts.size() < 80 && s.layouts.insert(line).second)
    REXLOG_INFO("[sf3 draws] layout: {}", line);
}

// The streams a draw reads, from the device: vertices [first, first + count).
bool ReadStreams(const uint8_t* base, Draw& d, uint32_t first, uint32_t count) {
  State& s = S();
  uint32_t used = 0;
  for (const Element& e : d.elements) used |= 1u << (e.stream & 15);
  for (uint32_t n = 0; n < 16; ++n) {
    if (!(used & (1u << n))) continue;
    const uint32_t a = kFetch + (95 - n) * 8;
    const uint32_t d0 = BE32(base, a), d1 = BE32(base, a + 4);
    if ((d0 & 3) != 3 || !s.streams[n].stride) return false;
    Stream st;
    st.index = n;
    st.stride = s.streams[n].stride;
    st.vertices = count;
    st.endian = d1 & 3;
    const uint32_t size = ((d1 >> 2) & 0xFFFFFF) * 4;
    if (uint64_t(first + count) * st.stride > size + st.stride) return false;  // past the buffer
    if (uint64_t(count) * st.stride > kMaxBytes) return false;
    st.guest = kPhysicalView + (d0 & 0x1FFFFFFCu) + first * st.stride;
    d.streams.push_back(std::move(st));
  }
  return !d.streams.empty();
}

// The shaders, constants, textures and render state a draw uses, from the device.
void ReadDrawState(const uint8_t* base, Draw& d) {
  State& s = S();
  const uint32_t ps = BE32(base, kDevice + 12692), vs = BE32(base, kDevice + 12696);
  if (auto it = s.shaders.find(vs); it != s.shaders.end()) d.vs_hash = it->second;
  if (auto it = s.shaders.find(ps); it != s.shaders.end()) d.ps_hash = it->second;
  auto c = std::make_shared<Constants>();
  auto floats = [&](uint32_t address, float* out, size_t n) {
    for (size_t i = 0; i < n; ++i) {
      const uint32_t v = BE32(base, address + uint32_t(4 * i));
      std::memcpy(out + i, &v, 4);
    }
  };
  floats(kDevice + 1920, c->vs.data(), c->vs.size());
  floats(kDevice + 6016, c->ps.data(), c->ps.size());
  for (size_t i = 0; i < c->booleans.size(); ++i)
    c->booleans[i] = BE32(base, kDevice + 2528 * 4 + uint32_t(4 * i));
  if (s.constants && *s.constants == *c) {
    d.constants = s.constants;
  } else {
    d.constants = c;
    s.constants = std::move(c);
  }
  for (uint32_t slot = 0; slot < 16; ++slot)
    for (uint32_t w = 0; w < 6; ++w) d.fetch[slot][w] = BE32(base, kFetch + slot * 24 + w * 4);
  for (uint32_t i = 0; i < d.state.regs.size(); ++i)
    d.state.regs[i] = BE32(base, kDevice + 10548 + 4 * i);
  d.state.colour_mask = BE32(base, kDevice + 10460) & 0xF;
  for (uint32_t i = 0; i < 6; ++i) d.state.viewport[i] = BE32(base, kDevice + 12648 + 4 * i);
  for (uint32_t i = 0; i < 4; ++i) d.state.scissor[i] = BE32(base, kDevice + 12676 + 4 * i);
}

// Copies big-endian indices to host order, rebased so the lowest is 0, and gives the range
// [lo, hi] they used. Two passes over a fixed-width type (the compiler vectorizes both): the old
// loops went index by index through memcpy calls of a variable width, the larger part of the game
// thread's time in battles (NOTES.md, "Profiling the game thread").
template <typename T>
void CopyIndices(uint8_t* out, const uint8_t* in, uint32_t count, uint32_t* lo, uint32_t* hi) {
  T* o = reinterpret_cast<T*>(out);
  T mn = std::numeric_limits<T>::max(), mx = 0;
  for (uint32_t i = 0; i < count; ++i) {
    T v;
    std::memcpy(&v, in + size_t(i) * sizeof(T), sizeof(T));
    if constexpr (sizeof(T) == 2) v = __builtin_bswap16(v); else v = __builtin_bswap32(v);
    o[i] = v;
    mn = std::min(mn, v);
    mx = std::max(mx, v);
  }
  for (uint32_t i = 0; i < count; ++i) o[i] = T(o[i] - mn);
  *lo = mn;
  *hi = mx;
}

void Finish(Draw&& d) {
  State& s = S();
  ++s.draws[Kind(d.function)];
  Census(d, d.streams.empty() ? 0 : d.streams[0].stride);
  Event e;
  e.kind = Event::Kind::kDraw;
  e.draw = static_cast<uint32_t>(s.frame->draws.size());
  s.frame->draws.push_back(std::move(d));
  if (s.frame->events.size() < 4096) s.frame->events.push_back(std::move(e));
}

void FinishPending(const uint8_t* base) {
  State& s = S();
  if (!s.has_pending) return;
  s.has_pending = false;
  Pending& p = s.pending;
  const uint32_t vertices = p.vertices, indices = p.indices;
  Stream& st = p.draw.streams[0];
  st.bytes.resize(p.vertex_bytes);
  CopySwap(st.bytes.data(), base + vertices, p.vertex_bytes, 2);  // written as big-endian words
  if (p.pp_indices) {
    p.draw.indices.resize(p.index_bytes);
    CopySwap(p.draw.indices.data(), base + indices, p.index_bytes, p.draw.index32 ? 2 : 1);
  }
  s.bytes += p.vertex_bytes + p.index_bytes;
  Finish(std::move(p.draw));
}

}  // namespace

uint64_t ShaderHash(const uint8_t* p, uint32_t n) {
  uint64_t h = 0xCBF29CE484222325ull;
  for (uint32_t i = 0; i < n; ++i) h = (h ^ p[i]) * 0x100000001B3ull;
  return h;
}

const char* TypeName(uint32_t type, uint32_t* size) {
  struct T { uint32_t code; const char* name; uint32_t size; };
  static constexpr T kTypes[] = {
      {0x2C83A4, "FLOAT1", 4},   {0x2C23A5, "FLOAT2", 8},    {0x2A23B9, "FLOAT3", 12},
      {0x1A23A6, "FLOAT4", 16},  {0x182886, "D3DCOLOR", 4},  {0x1A2286, "UBYTE4", 4},
      {0x1A2086, "UBYTE4N", 4},  {0x2C2359, "SHORT2", 4},    {0x1A235A, "SHORT4", 8},
      {0x2C2159, "SHORT2N", 4},  {0x1A215A, "SHORT4N", 8},   {0x2C2059, "USHORT2N", 4},
      {0x1A205A, "USHORT4N", 8}, {0x2A2287, "UDEC3", 4},     {0x2A2187, "DEC3N", 4},
      {0x2C235F, "FLOAT16_2", 4}, {0x1A2360, "FLOAT16_4", 8},
  };
  for (const T& t : kTypes) {
    if (t.code == type) {
      *size = t.size;
      return t.name;
    }
  }
  *size = 0;
  static thread_local char unknown[16];
  std::snprintf(unknown, sizeof(unknown), "type%06X", type);
  return unknown;
}

namespace {

// A surface object: a D3D resource (type 4) with RB_SURFACE_INFO in word 6 and RB_COLOR_INFO or
// RB_DEPTH_INFO in word 7.
Surface ReadSurface(const uint8_t* base, uint32_t object, bool depth) {
  Surface out;
  out.depth = depth;
  if (!Plausible(object) || (BE32(base, object) & 0xF) != 4) return out;
  const uint32_t info = BE32(base, object + 24), target = BE32(base, object + 28);
  out.bound = true;
  out.pitch = info & 0x3FFF;
  out.msaa = (info >> 16) & 3;
  out.edram = target & 0xFFF;
  out.format = depth ? (target >> 16) & 1 : (target >> 16) & 0xF;
  return out;
}

bool ReadRect(const uint8_t* base, uint32_t address, Rect* out) {
  if (!Plausible(address)) return false;
  out->x1 = int32_t(BE32(base, address));
  out->y1 = int32_t(BE32(base, address + 4));
  out->x2 = int32_t(BE32(base, address + 8));
  out->y2 = int32_t(BE32(base, address + 12));
  return true;
}

void ReadColour(const uint8_t* base, uint32_t address, float* out) {
  for (int i = 0; i < 4; ++i) {
    const uint32_t bits = Plausible(address) ? BE32(base, address + 4 * i) : 0;
    float v;
    std::memcpy(&v, &bits, 4);
    out[i] = std::isfinite(v) ? v : 0.0f;
  }
}

void AddEvent(Event&& e) {
  State& s = S();
  if (s.frame->events.size() < 4096) s.frame->events.push_back(std::move(e));
}

}  // namespace

void OnSetRenderTarget(const PPCContext& ctx, const uint8_t* base) {
  FinishPending(base);
  Event e;
  e.kind = Event::Kind::kRenderTarget;
  e.target = ctx.r4.u32 & 3;
  e.surface = ReadSurface(base, ctx.r5.u32, false);
  AddEvent(std::move(e));
}

void OnSetDepthStencil(const PPCContext& ctx, const uint8_t* base) {
  FinishPending(base);
  Event e;
  e.kind = Event::Kind::kDepthStencil;
  e.surface = ReadSurface(base, ctx.r4.u32, true);
  AddEvent(std::move(e));
}

// ClearF(device, flags, rect, colour, depth (f1), stencil).
void OnClear(const PPCContext& ctx, const uint8_t* base) {
  FinishPending(base);
  Event e;
  e.kind = Event::Kind::kClear;
  e.flags = ctx.r4.u32;
  e.has_rect = ReadRect(base, ctx.r5.u32, &e.rect);
  ReadColour(base, ctx.r6.u32, e.colour);
  e.depth = static_cast<float>(ctx.f1.f64);
  e.stencil = ctx.r7.u32 & 0xFF;
  AddEvent(std::move(e));
}

// Resolve(device, flags, source rect, texture, dest point, dest level, dest slice, clear colour,
// clear depth (f1), clear stencil (r1+0x54)).
void OnResolve(const PPCContext& ctx, const uint8_t* base) {
  FinishPending(base);
  const uint32_t texture = ctx.r6.u32;
  if (!Plausible(texture) || (BE32(base, texture) & 0xF) != 3) {
    ++S().skipped;
    return;
  }
  Event e;
  e.kind = Event::Kind::kResolve;
  e.flags = ctx.r4.u32;
  e.has_rect = ReadRect(base, ctx.r5.u32, &e.rect);
  const uint32_t w1 = BE32(base, texture + 32), w2 = BE32(base, texture + 36);
  // The texture object holds a virtual address; the 0xE0000000 view of physical memory starts
  // 4 KB in, so its GPU (physical) address is 0x1000 further on, as the fetch constants that
  // later sample it have it.
  e.dest_address = (w1 & 0xFFFFF000u) & 0x1FFFFFFFu;
  if (w1 >= 0xE0000000u) e.dest_address += 0x1000;
  e.dest_format = w1 & 0x3F;
  e.dest_width = (w2 & 0x1FFF) + 1;
  e.dest_height = ((w2 >> 13) & 0x1FFF) + 1;
  if (Plausible(ctx.r7.u32)) {
    e.dest_x = BE32(base, ctx.r7.u32);
    e.dest_y = BE32(base, ctx.r7.u32 + 4);
  }
  e.dest_level = ctx.r8.u32;
  ReadColour(base, ctx.r10.u32, e.colour);
  e.depth = static_cast<float>(ctx.f1.f64);
  e.stencil = BE32(base, ctx.r1.u32 + 0x54) & 0xFF;
  AddEvent(std::move(e));
}

namespace {
std::mutex g_ramp_mutex;
std::array<uint16_t, 768> g_ramp{};
uint32_t g_ramp_generation = 0;

// The D3D function that writes the 256-entry display gamma table (device, table): the table is
// three arrays of 256 big-endian 16-bit values, red, green and blue.
void OnGammaRamp(const PPCContext& ctx, const uint8_t* base) {
  const uint32_t table = ctx.r4.u32;
  if (!Plausible(table)) return;
  std::lock_guard lock(g_ramp_mutex);
  for (uint32_t i = 0; i < 768; ++i) {
    const uint8_t* p = base + table + 2 * i;
    g_ramp[i] = static_cast<uint16_t>((p[0] << 8) | p[1]);
  }
  ++g_ramp_generation;
  if (g_ramp_generation <= 4)
    REXLOG_INFO("[sf3 native] display gamma ramp: 0->{} 16->{} 64->{} 128->{} 192->{} 255->{} "
                "(of 1023)",
                g_ramp[0] >> 6, g_ramp[16] >> 6, g_ramp[64] >> 6, g_ramp[128] >> 6,
                g_ramp[192] >> 6, g_ramp[255] >> 6);
}
}  // namespace

bool GammaRamp(std::array<uint16_t, 768>* ramp, uint32_t* generation) {
  std::lock_guard lock(g_ramp_mutex);
  if (!g_ramp_generation) return false;
  *ramp = g_ramp;
  *generation = g_ramp_generation;
  return true;
}

void OnDraw(uint32_t function, const PPCContext& ctx, const uint8_t* base) {
  State& s = S();
  g_base.store(base, std::memory_order_relaxed);
  switch (function) {
    case 0x82189C08u: OnSetRenderTarget(ctx, base); return;
    case 0x82189F68u: OnSetDepthStencil(ctx, base); return;
    case 0x821A0BE8u: OnResolve(ctx, base); return;
    case 0x8218A3B8u: FinishPending(base); return;  // BeginTiling: nothing to do yet
    case 0x82198080u: OnGammaRamp(ctx, base); return;
    case 0x8218ECF0u:  // CreateVertexShader(container, ...)
    case 0x8218EBE0u:  // CreatePixelShader(container, ...)
      s.creating = ctx.r3.u32;
      return;
    default: break;
  }
  FinishPending(base);  // the game has filled the previous inline draw by now
  Draw d;
  d.function = function;
  d.primitive = ctx.r4.u32;
  if (!ReadDecl(base, d)) {
    ++s.skipped;
    return;
  }
  ReadDrawState(base, d);
  switch (function) {
    case kDrawVertices: {  // (device, primitive, start vertex, vertex count)
      d.vertex_count = ctx.r6.u32;
      if (!ReadStreams(base, d, ctx.r5.u32, d.vertex_count)) break;
      Finish(std::move(d));
      return;
    }
    case kDrawIndexed: {  // (device, primitive, base vertex, start index, index count)
      const uint32_t ib = BE32(base, kIndexBuffer);
      if (!ib) break;
      const uint32_t common = BE32(base, ib), address = BE32(base, ib + 0x18),
                     size = BE32(base, ib + 0x1C);
      const uint32_t endian = common >> 30 ? 2 : 1;  // 8in32 for 32-bit indices, else 8in16
      d.index32 = endian == 2;
      const uint32_t isize = d.index32 ? 4 : 2;
      d.index_count = ctx.r7.u32;
      const uint64_t begin = uint64_t(ctx.r6.u32) * isize, bytes = uint64_t(d.index_count) * isize;
      if (!address || begin + bytes > size || bytes > kMaxBytes || !d.index_count) break;
      d.indices.resize(bytes);
      uint32_t lo, hi;
      if (d.index32)
        CopyIndices<uint32_t>(d.indices.data(), base + address + begin, d.index_count, &lo, &hi);
      else
        CopyIndices<uint16_t>(d.indices.data(), base + address + begin, d.index_count, &lo, &hi);
      d.vertex_count = hi - lo + 1;
      if (!ReadStreams(base, d, ctx.r5.u32 + lo, d.vertex_count)) break;
      s.bytes += bytes;
      Finish(std::move(d));
      return;
    }
    case kBeginVertices:  // (device, primitive, vertex count, stride, &vertices)
    case kBeginIndexed: {  // (device, primitive, base vertex, vertices, index count, index
                           //  format, stride, &indices, [r1+0x54] &vertices)
      const bool indexed = function == kBeginIndexed;
      Pending& p = s.pending;
      p = {};
      Stream st;
      st.stride = indexed ? ctx.r9.u32 : ctx.r6.u32;
      st.vertices = indexed ? ctx.r6.u32 : ctx.r5.u32;
      d.vertex_count = st.vertices;
      p.vertex_bytes = st.vertices * st.stride;
      if (indexed) {
        d.index_count = ctx.r7.u32;
        d.index32 = ctx.r8.u32 != 1;  // 1: 16-bit indices
        p.index_bytes = d.index_count * (d.index32 ? 4 : 2);
        p.pp_indices = ctx.r10.u32;                     // &indices
        p.pp_vertices = BE32(base, ctx.r1.u32 + 0x54);  // the 9th argument: &vertices
        if (!Plausible(p.pp_indices) || !Plausible(p.pp_vertices)) break;
      }  // BeginVertices returns the vertex pointer (r3)
      if (!st.stride || p.vertex_bytes > kMaxBytes || p.index_bytes > kMaxBytes) break;
      d.streams.push_back(std::move(st));
      p.draw = std::move(d);
      return;  // armed in OnDrawDone, once the function has written the pointers
    }
  }
  ++s.skipped;
}

void OnDrawDone(uint32_t function, const PPCContext& ctx, const uint8_t* base) {
  State& s = S();
  if (function == 0x8218ECF0u || function == 0x8218EBE0u) {
    // The new shader object (r3) and the hash of its container: virtual and physical sizes in
    // words 1 and 2 of the container's header.
    const uint32_t c = s.creating;
    s.creating = 0;
    if (!Plausible(ctx.r3.u32) || !Plausible(c)) return;
    const uint32_t size = BE32(base, c + 4) + BE32(base, c + 8);
    if (size == 0 || size > (1u << 20)) return;
    const uint64_t hash = ShaderHash(base + c, size);
    s.shaders[ctx.r3.u32] = hash;
    REXLOG_DEBUG("[sf3 draws] {} shader {:08X}: container {:08X}, {} bytes, hash {:016x}",
                 function == 0x8218ECF0u ? "vertex" : "pixel", ctx.r3.u32, c, size, hash);
    return;
  }
  if ((function != kBeginVertices && function != kBeginIndexed) || s.pending.draw.streams.empty())
    return;
  Pending& p = s.pending;
  if (function == kBeginVertices) {
    p.vertices = ctx.r3.u32;
  } else {
    p.vertices = BE32(base, p.pp_vertices);
    p.indices = BE32(base, p.pp_indices);
  }
  if (Plausible(p.vertices) && (function == kBeginVertices || Plausible(p.indices))) {
    s.has_pending = true;
  } else {
    ++s.skipped;
    p = {};
  }
}

void EndFrame() {
  State& s = S();
  const uint8_t* base = g_base.load(std::memory_order_relaxed);
  if (base) FinishPending(base);
  s.frame->number = ++s.frame_number;
  s.frame->skipped = static_cast<uint32_t>(s.skipped);
  std::shared_ptr<Frame> done(std::move(s.frame));
  s.frame = std::make_unique<Frame>();
  if (++s.frames % 600 == 0) {
    const double f = 600.0;
    REXLOG_INFO("[sf3 draws] per frame: {:.1f} BeginVertices, {:.1f} BeginIndexedVertices, {:.1f} "
                "DrawVertices, {:.1f} DrawIndexedVertices, {:.0f} inline/index bytes, {:.1f} skipped",
                s.draws[0] / f, s.draws[1] / f, s.draws[2] / f, s.draws[3] / f, s.bytes / f,
                s.skipped / f);
    std::fill(std::begin(s.draws), std::end(s.draws), 0);
    s.bytes = s.skipped = 0;
  }
  std::lock_guard lock(s.mutex);
  s.ready = std::move(done);
}

std::shared_ptr<Frame> TakeFrame() {
  State& s = S();
  std::lock_guard lock(s.mutex);
  return std::exchange(s.ready, nullptr);
}

void Resolve(Frame& frame) {
  const uint8_t* base = g_base.load(std::memory_order_relaxed);
  if (!base) return;
  for (Draw& d : frame.draws) {
    for (Stream& st : d.streams) {
      if (!st.guest || !st.bytes.empty()) continue;
      st.bytes.resize(size_t(st.vertices) * st.stride);
      CopySwap(st.bytes.data(), base + st.guest, st.bytes.size(), st.endian);
    }
  }
}

}  // namespace sf3::native::draws

#ifdef SF3_RETAIL
#include "../hooks/sf3_d3dcount.h"

// D3DDevice_SetStreamSource(device, stream, buffer, offset, stride): note the stride.
extern "C" void __imp__sub_821892D8(PPCContext& __restrict, u8*);
REX_HOOK_RAW(sub_821892D8) {
  SF3_D3D_COUNT_HIT(0x821892D8u, ctx);
  if (sf3::native::draws::g_on && ctx.r4.u32 < 16) {
    auto& s = sf3::native::draws::S().streams[ctx.r4.u32];
    s = {ctx.r5.u32, ctx.r6.u32, ctx.r7.u32};
  }
  __imp__sub_821892D8(ctx, base);
}

// D3DDevice_ClearF(device, flags, rects, colour, depth, stencil).
extern "C" void __imp__sub_8219FC08(PPCContext& __restrict, u8*);
REX_HOOK_RAW(sub_8219FC08) {
  SF3_D3D_COUNT_HIT(0x8219FC08u, ctx);
  if (sf3::native::draws::g_on) sf3::native::draws::OnClear(ctx, base);
  __imp__sub_8219FC08(ctx, base);
}
#endif
