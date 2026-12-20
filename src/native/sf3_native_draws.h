// sf3 - the native renderer's view of the game's draws (step 5 of ROADMAP.md, "Native renderer").
//
// The four draw functions (BeginVertices 82225438, BeginIndexedVertices 82225928, DrawVertices
// 82225EE8, DrawIndexedVertices 822262D8) are reached only through their leaf stubs
// (sf3_leaf.cpp, SF3_LEAF_STUB), which call SF3_NATIVE_DRAW_HIT before and SF3_NATIVE_DRAW_DONE
// after them. Each draw becomes a Draw: its primitive, its vertex declaration and the vertex and
// index data it reads, in host byte order. A frame's draws go to the present thread at the frame's
// end (EndFrame, from the present hook).
#pragma once

#include <array>
#include <cstdint>
#include <memory>
#include <vector>

struct PPCContext;

namespace sf3::native::draws {

/** True with the native renderer on: set when it attaches (sf3::native::Attach), before the game runs. */
extern bool g_on;

/** The functions whose stubs report to the native renderer: the four draws, and the render
 *  target, depth surface, resolve and tiling calls (SetRenderTarget_Impl 82189C08,
 *  SetDepthStencilSurface 82189F68, Resolve 821A0BE8, BeginTiling 8218A3B8). */
constexpr bool IsDraw(uint32_t address) {
  return address == 0x82225438u || address == 0x82225928u || address == 0x82225EE8u ||
         address == 0x822262D8u || address == 0x82189C08u || address == 0x82189F68u ||
         address == 0x821A0BE8u || address == 0x8218A3B8u || address == 0x8218ECF0u ||
         address == 0x8218EBE0u || address == 0x82198080u;
}

/** One element of a D3D vertex declaration (D3DVERTEXELEMENT9). */
struct Element {
  uint16_t stream, offset;
  uint32_t type;  // D3DDECLTYPE: the low 6 bits are the Xenos vertex format
  uint8_t usage, usage_index;
};

/** One vertex stream of a draw. */
struct Stream {
  uint32_t index = 0;   // D3D stream number
  uint32_t stride = 0;
  uint32_t vertices = 0;
  // Before Resolve: where to read (guest address of the first vertex used) and the swap mode.
  uint32_t guest = 0;
  uint32_t endian = 0;
  std::vector<uint8_t> bytes;  // host byte order: 32-bit words swapped per the fetch constant
};

/** Shader constants as a draw sees them, in host byte order (shared by consecutive draws that
 *  see the same values). */
struct Constants {
  std::array<float, 256 * 4> vs{};  // c0-c255
  std::array<float, 256 * 4> ps{};
  std::array<uint32_t, 8> booleans{};  // the device's boolean constant words
  bool operator==(const Constants&) const = default;
};

/** The render state a draw uses: the device's register copies. */
struct RenderState {
  std::array<uint32_t, 12> regs{};  // 0x2200-0x220B: RB_DEPTHCONTROL, RB_BLENDCONTROL0,
                                    // RB_COLORCONTROL, RB_HIZCONTROL, PA_CL_CLIP_CNTL,
                                    // PA_SU_SC_MODE_CNTL, PA_CL_VTE_CNTL, ..., RB_BLENDCONTROL1-3
  uint32_t colour_mask = 0xF;       // RB_COLOR_MASK, low 4 bits RGBA
  std::array<uint32_t, 6> viewport{};  // x, y, width, height, min z, max z: floats
  std::array<uint32_t, 4> scissor{};   // left, top, right, bottom
};

struct Draw {
  uint32_t function = 0;   // which draw function
  uint32_t primitive = 0;  // D3DPRIMITIVETYPE: 1 points .. 4 triangle list, 5 fan, 6 strip, 8 rect, 13 quad
  uint32_t vertex_count = 0;  // vertices drawn (non-indexed) or referenced (indexed)
  uint32_t index_count = 0;   // 0 for non-indexed draws
  bool index32 = false;
  bool screen_space = false;  // viewport transform off: positions are in render-target pixels
  uint32_t decl = 0;          // guest address of the declaration
  std::vector<Element> elements;
  std::vector<Stream> streams;
  std::vector<uint8_t> indices;  // host order, rebased to the first vertex copied
  // Shaders: the FNV-1a 64 hash of the container each was created from (0: not seen created).
  uint64_t vs_hash = 0, ps_hash = 0;
  std::shared_ptr<const Constants> constants;
  std::array<std::array<uint32_t, 6>, 16> fetch{};  // texture fetch constants 0-15
  RenderState state;
};

/** An EDRAM surface (SetRenderTarget, SetDepthStencilSurface), from its RB_SURFACE_INFO and
 *  RB_COLOR_INFO / RB_DEPTH_INFO words. */
struct Surface {
  bool bound = false;
  bool depth = false;
  uint32_t edram = 0;   // base, in 5120-byte tiles
  uint32_t pitch = 0;   // pixels
  uint32_t format = 0;  // ColorRenderTargetFormat, or DepthRenderTargetFormat (0 D24S8, 1 D24FS8)
  uint32_t msaa = 0;    // 0 none, 1 2x, 2 4x
  bool operator==(const Surface&) const = default;
};

struct Rect {
  int32_t x1 = 0, y1 = 0, x2 = 0, y2 = 0;
};

/** One step of a frame, in the game's order. */
struct Event {
  enum class Kind : uint8_t { kDraw, kRenderTarget, kDepthStencil, kClear, kResolve };
  Kind kind = Kind::kDraw;
  uint32_t draw = 0;     // kDraw: index into Frame::draws
  uint32_t target = 0;   // kRenderTarget: which of the four
  Surface surface;       // kRenderTarget, kDepthStencil
  uint32_t flags = 0;    // kClear: D3DCLEAR (0xF targets, 0x10 depth, 0x20 stencil);
                         // kResolve: D3DRESOLVE (low 3 bits the source, 4 depth; 0x100 clear
                         // the colour after, 0x200 the depth and stencil)
  bool has_rect = false;
  Rect rect;             // kClear: the cleared area; kResolve: the source area
  float colour[4] = {};  // the clear colour (kClear, kResolve with 0x100)
  float depth = 1.0f;
  uint32_t stencil = 0;
  // kResolve: the destination texture.
  uint32_t dest_address = 0;  // physical, the base level
  uint32_t dest_format = 0;   // the fetch constant's TextureFormat
  uint32_t dest_width = 0, dest_height = 0;
  uint32_t dest_x = 0, dest_y = 0, dest_level = 0;
};

struct Frame {
  uint64_t number = 0;
  std::vector<Draw> draws;
  std::vector<Event> events;
  uint32_t skipped = 0;  // draws not captured (no declaration, too large...)
};

/** One draw call, before the game's draw function runs. */
void OnDraw(uint32_t function, const PPCContext& ctx, const uint8_t* base);

/** The same draw call, after the game's draw function returned (Begin...: its data pointers). */
void OnDrawDone(uint32_t function, const PPCContext& ctx, const uint8_t* base);

/** The render-target calls (the first three from leaf stubs, ClearF from its own hook). */
void OnSetRenderTarget(const PPCContext& ctx, const uint8_t* base);
void OnSetDepthStencil(const PPCContext& ctx, const uint8_t* base);
void OnClear(const PPCContext& ctx, const uint8_t* base);
void OnResolve(const PPCContext& ctx, const uint8_t* base);

/** The display gamma ramp the game last wrote (D3D at 82198080): 256 red, then 256 green, then
 *  256 blue entries, 10-bit values in the high bits of 16. False until the game writes one;
 *  generation counts the writes. */
bool GammaRamp(std::array<uint16_t, 768>* ramp, uint32_t* generation);

/** The game finished a frame (the present hook): its draws go to the present thread. */
void EndFrame();

/** The newest finished frame not taken yet, or null. Any thread. */
std::shared_ptr<Frame> TakeFrame();

/** Reads the vertex-buffer data a frame's draws reference (present thread, before uploading). */
void Resolve(Frame& frame);

/** The FNV-1a 64 hash the shader build writes to shaders/index.tsv for each container. */
uint64_t ShaderHash(const uint8_t* container, uint32_t size);

/** A readable name for a D3DDECLTYPE and its size in bytes (0 when unknown). */
const char* TypeName(uint32_t type, uint32_t* size);

}  // namespace sf3::native::draws

#define SF3_NATIVE_DRAW_DONE(address, ctx, base)                                 \
  do {                                                                           \
    if constexpr (::sf3::native::draws::IsDraw(address)) {                       \
      if (::sf3::native::draws::g_on) ::sf3::native::draws::OnDrawDone((address), (ctx), (base)); \
    }                                                                            \
  } while (0)

#define SF3_NATIVE_DRAW_HIT(address, ctx, base)                                  \
  do {                                                                           \
    if constexpr (::sf3::native::draws::IsDraw(address)) {                       \
      if (::sf3::native::draws::g_on) ::sf3::native::draws::OnDraw((address), (ctx), (base)); \
    }                                                                            \
  } while (0)
