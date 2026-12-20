// sf3 - the native renderer's textures (see sf3_native_textures.h).
//
// The game's draws all go through D3DDevice_FlushFetchConstants (821A4B50, once per draw, called
// only by the four draw functions), and at that point the device (40001A00) holds the current 32
// texture/vertex fetch constants at +(48+n)*24, 6 big-endian dwords each (NOTES.md, "Native
// renderer step 2"). The hook records each texture fetch constant it has not seen before.
//
// The conversion uses the SDK's Xenos texture code (rex::xenos, from Xenia): the fetch constant's
// layout (TextureInfo), each level's location (packed mips included), Untile for tiled textures
// and CopySwapBlock for the endian swap. Texture data is read from physical memory, which the
// guest address space maps at 0xA0000000.

#include "sf3_native_textures.h"
#include "sf3_native_gpu.h"
#include "../hooks/sf3_d3dcount.h"

#include <algorithm>
#include <atomic>
#include <cstring>
#include <format>
#include <mutex>
#include <unordered_map>
#include <unordered_set>

#include <rex/hash.h>
#include <rex/logging/log_category.h>
#include <rex/ppc/hook.h>
#include <rex/xenos/fetch.h>
#include <rex/xenos/texture.h>

namespace sf3::native::textures {
namespace {

namespace xe = rex::xenos;

constexpr uint32_t kFetchConstants = 48 * 24;      // device offset of fetch constant 0
constexpr uint32_t kPhysicalView = 0xA0000000u;    // guest view of physical memory

std::atomic<const uint8_t*> g_base{nullptr};  // guest memory, from the hook

uint32_t LoadBE32(const uint8_t* p) {
  uint32_t v;
  std::memcpy(&v, p, 4);
  return __builtin_bswap32(v);
}

xe::TextureFetch ToFetch(const Fetch& f) {
  xe::TextureFetch fetch;
  fetch.dword_0 = f[0];
  fetch.dword_1 = f[1];
  fetch.dword_2 = f[2];
  fetch.dword_3 = f[3];
  fetch.dword_4 = f[4];
  fetch.dword_5 = f[5];
  return fetch;
}

// A texture's identity: its layout and memory (TextureInfo) and the swizzle, not the sampler
// state (filters, clamps), which the game changes per draw for the same texture.
uint64_t Key(const xe::TextureFetch& fetch, const xe::TextureInfo& info) {
  return info.Hash() ^ (uint64_t(fetch.swizzle) * 0x9E3779B97F4A7C15ull);
}

// A texture seen before: its memory's hash, checked once a frame while the game draws with it,
// since some textures change in place (the font glyph caches the game draws characters into,
// movie planes). The game's thread only notes which textures a frame uses (Record); the hashing,
// a read of every texture in use each frame, is done by the present thread (TakeNew), where it
// does not hold the game up (it was a quarter to a third of the game thread's time).
struct Seen {
  uint64_t hash = 0;
  uint64_t used = 0;     // the game frame that last drew with it
  bool hashed = false;   // hash holds its contents (false until first checked)
};

struct State {
  std::mutex mutex;
  std::unordered_map<uint64_t, Seen> seen;
  std::vector<std::pair<uint64_t, Fetch>> used;  // key, fetch: to check, each once a frame
  uint64_t frame = 1;
  uint64_t changes = 0;
};
State& S() {
  static State* s = new State;  // the game thread may still draw during static teardown
  return *s;
}

uint64_t ContentHash(const xe::TextureInfo& info) {
  const uint8_t* base = g_base.load();
  if (!base) return 0;
  const auto& m = info.memory;
  uint64_t h = 0;
  if (m.base_address && m.base_size)
    h = rex::HashXXH3({base + kPhysicalView + (m.base_address & 0x1FFFFFFFu), m.base_size});
  if (m.mip_address && m.mip_size)
    h = h * 31 + rex::HashXXH3({base + kPhysicalView + (m.mip_address & 0x1FFFFFFFu), m.mip_size});
  return h;
}

// On the game's thread, once per draw and texture: notes the texture for this frame's check.
void Record(const Fetch& f) {
  const xe::TextureFetch fetch = ToFetch(f);
  xe::TextureInfo info{};
  if (!xe::TextureInfo::FromFetchConstant(fetch, &info)) return;
  const uint64_t key = Key(fetch, info);
  State& s = S();
  std::lock_guard lock(s.mutex);
  Seen& seen = s.seen[key];
  if (seen.used == s.frame) return;
  seen.used = s.frame;
  s.used.emplace_back(key, f);
}

// How the format's components X, Y, Z, W land in the host image's channels (R, G, B, A = 0-3,
// 4 = none: reads as zero).
struct FormatMap {
  HostFormat host;
  std::array<uint8_t, 4> channel;
};
bool MapFormat(xe::TextureFormat format, FormatMap* out) {
  using F = xe::TextureFormat;
  switch (format) {
    case F::k_8_8_8_8:
      *out = {HostFormat::kRGBA8, {0, 1, 2, 3}};
      return true;
    case F::k_8:
    case F::k_8_A:
    case F::k_8_B:
      *out = {HostFormat::kR8, {0, 4, 4, 4}};
      return true;
    case F::k_5_6_5:  // X in the low bits: B of R5G6B5
      *out = {HostFormat::kR5G6B5, {2, 1, 0, 4}};
      return true;
    case F::k_4_4_4_4:  // X in the low bits: A of R4G4B4A4
      *out = {HostFormat::kRGBA4, {3, 2, 1, 0}};
      return true;
    case F::k_1_5_5_5:  // X in the low bits: B of A1R5G5B5, W in the top bit
      *out = {HostFormat::kA1RGB5, {2, 1, 0, 3}};
      return true;
    case F::k_DXT1:
      *out = {HostFormat::kBC1, {0, 1, 2, 3}};
      return true;
    case F::k_DXT2_3:
      *out = {HostFormat::kBC2, {0, 1, 2, 3}};
      return true;
    case F::k_DXT4_5:
      *out = {HostFormat::kBC3, {0, 1, 2, 3}};
      return true;
    case F::k_DXN:
      *out = {HostFormat::kBC5, {0, 1, 4, 4}};
      return true;
    default:
      return false;
  }
}

}  // namespace

bool Enabled() { return sf3::native::Enabled(); }

// On the present thread: hashes the textures the game has drawn with since the last call (each
// once, outside the lock) and returns those that are new or whose contents changed.
std::vector<Fetch> TakeNew() {
  State& s = S();
  std::vector<std::pair<uint64_t, Fetch>> used;
  {
    std::lock_guard lock(s.mutex);
    used = std::exchange(s.used, {});
  }
  std::vector<std::pair<uint64_t, uint64_t>> hashes;  // key, contents
  hashes.reserve(used.size());
  std::vector<Fetch> changed;
  std::unordered_set<uint64_t> done;
  for (const auto& [key, f] : used) {
    if (!done.insert(key).second) continue;  // used in several frames since the last call
    const xe::TextureFetch fetch = ToFetch(f);
    xe::TextureInfo info{};
    if (!xe::TextureInfo::FromFetchConstant(fetch, &info)) continue;
    hashes.emplace_back(key, ContentHash(info));
  }
  std::lock_guard lock(s.mutex);
  for (size_t i = 0, j = 0; i < used.size() && j < hashes.size(); ++i) {
    if (used[i].first != hashes[j].first) continue;
    Seen& seen = s.seen[hashes[j].first];
    if (!seen.hashed || seen.hash != hashes[j].second) {
      if (seen.hashed) ++s.changes;
      seen.hash = hashes[j].second;
      seen.hashed = true;
      changed.push_back(used[i].second);
    }
    ++j;
  }
  return changed;
}

uint64_t KeyOf(const Fetch& f) {
  const xe::TextureFetch fetch = ToFetch(f);
  xe::TextureInfo info{};
  if (!xe::TextureInfo::FromFetchConstant(fetch, &info)) return 0;
  return Key(fetch, info);
}

void NextFrame() {
  State& s = S();
  std::lock_guard lock(s.mutex);
  ++s.frame;
  if (s.frame % 600 == 0 && s.changes) {
    REXLOG_INFO("[sf3 native] textures changed in place: {} in the last 600 frames", s.changes);
    s.changes = 0;
  }
}

bool Convert(const Fetch& f, HostTexture* out, std::string* why) {
  const uint8_t* base = g_base.load();
  const xe::TextureFetch fetch = ToFetch(f);
  xe::TextureInfo info{};
  if (!base || !xe::TextureInfo::FromFetchConstant(fetch, &info)) {
    *why = "the fetch constant does not decode";
    return false;
  }
  out->address = info.memory.base_address;
  out->width = info.width_minus_1 + 1;
  out->height = info.height_minus_1 + 1;
  out->description = std::format(
      "{:08X} format {} {}x{} {} levels {}{}", out->address, static_cast<int>(info.format),
      out->width, out->height, info.is_tiled ? "tiled" : "linear", info.GetMipLevels(),
      info.has_packed_mips ? " packed" : "");
  if (info.dimension != xe::DataDimension::k2DOrStacked || info.is_stacked) {
    *why = "not a plain 2D texture";
    return false;
  }
  FormatMap map;
  if (!MapFormat(info.format, &map)) {
    *why = "format not handled yet";
    return false;
  }
  out->key = Key(fetch, info);
  out->format = map.host;
  // The fetch constant's swizzle: per output channel, a Xenos component (0-3), zero (4) or one (5).
  for (int c = 0; c < 4; ++c) {
    const uint32_t s = (fetch.swizzle >> (3 * c)) & 7;
    out->swizzle[c] = s < 4 ? (map.channel[s] < 4 ? map.channel[s] : 4) : (s == 5 ? 5 : 4);
  }

  const xe::FormatInfo* fi = info.GetFormatInfo();
  const uint32_t bpb = fi->GetBytesPerBlock();
  const xe::Endian endian = info.endianness;
  for (uint32_t level = info.mip_min_level; level <= info.mip_max_level; ++level) {
    uint32_t ox = 0, oy = 0;
    const uint32_t address = info.GetMipLocation(level, &ox, &oy, true);
    if (!address) break;
    HostTexture::Level l;
    l.width = std::max(1u, out->width >> level);
    l.height = std::max(1u, out->height >> level);
    const uint32_t bw = (l.width + fi->block_width - 1) / fi->block_width;
    const uint32_t bh = (l.height + fi->block_height - 1) / fi->block_height;
    l.row_bytes = bw * bpb;
    l.rows = bh;
    l.data.resize(size_t(l.row_bytes) * bh);
    const xe::TextureExtent extent = info.GetMipExtent(level, true);
    const uint8_t* src = base + kPhysicalView + address;
    if (info.is_tiled) {
      xe::UntileRegion region{};
      region.offset_x = ox;
      region.offset_y = oy;
      region.width = bw;
      region.height = bh;
      region.input_pitch = extent.block_pitch_h;
      region.output_pitch = bw;
      region.input_format_info = fi;
      region.output_format_info = fi;
      region.copy_callback = [endian](void* o, const void* i, size_t n) {
        xe::CopySwapBlock(endian, o, i, n);
      };
      xe::Untile(l.data.data(), src, &region);
    } else {
      const size_t pitch = size_t(extent.block_pitch_h) * bpb;
      for (uint32_t row = 0; row < bh; ++row)
        xe::CopySwapBlock(endian, l.data.data() + size_t(row) * l.row_bytes,
                          src + (oy + row) * pitch + size_t(ox) * bpb, l.row_bytes);
    }
    out->levels.push_back(std::move(l));
  }
  if (out->levels.empty()) {
    *why = "no level data";
    return false;
  }
  return true;
}

void RecordDevice(const uint8_t* base, uint32_t device_address) {
  g_base.store(base, std::memory_order_relaxed);
  const uint8_t* device = base + device_address + kFetchConstants;
  for (uint32_t n = 0; n < xe::kTextureFetchConstantCount; ++n) {
    const uint8_t* p = device + n * 24;
    Fetch f;
    f[0] = LoadBE32(p);
    if ((f[0] & 3) != uint32_t(xe::FetchConstantType::kTexture)) continue;
    for (int i = 1; i < 6; ++i) f[i] = LoadBE32(p + 4 * i);
    if ((f[1] >> 12) == 0) continue;  // no base address
    Record(f);
  }
}

}  // namespace sf3::native::textures

#ifdef SF3_RETAIL  // the hook's address is the retail build's (the native renderer is retail-only)

extern "C" void __imp__sub_821A4B50(PPCContext& __restrict, u8*);

// D3DDevice_FlushFetchConstants(device): note the device's texture fetch constants before they go
// out. Costs one dword read per slot when a slot holds no texture.
REX_HOOK_RAW(sub_821A4B50) {
  SF3_D3D_COUNT_HIT(0x821A4B50u, ctx);
  if (sf3::native::textures::Enabled()) sf3::native::textures::RecordDevice(base, ctx.r3.u32);
  __imp__sub_821A4B50(ctx, base);
}

#endif  // SF3_RETAIL
