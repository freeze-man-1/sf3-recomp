// sf3 - the native renderer's textures (step 5 of ROADMAP.md, "Native renderer").
//
// The game's thread records each distinct texture it draws with (D3DDevice_FlushFetchConstants);
// the present thread takes them (TakeNew), converts them from guest memory to the host's linear
// layout (Convert) and uploads them (sf3_native_gpu.cpp). Only the formats SF3 uses so far.
#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace sf3::native::textures {

/** Host formats the conversion produces; sf3_native_gpu.cpp maps them to Vulkan formats. */
enum class HostFormat {
  kRGBA8,     // VK_FORMAT_R8G8B8A8_UNORM
  kR8,        // VK_FORMAT_R8_UNORM
  kR5G6B5,    // VK_FORMAT_R5G6B5_UNORM_PACK16
  kRGBA4,     // VK_FORMAT_R4G4B4A4_UNORM_PACK16
  kA1RGB5,    // VK_FORMAT_A1R5G5B5_UNORM_PACK16
  kBC1,       // VK_FORMAT_BC1_RGBA_UNORM_BLOCK (DXT1)
  kBC2,       // VK_FORMAT_BC2_UNORM_BLOCK (DXT2/3)
  kBC3,       // VK_FORMAT_BC3_UNORM_BLOCK (DXT4/5)
  kBC5,       // VK_FORMAT_BC5_UNORM_BLOCK (DXN)
};

/** Where an output channel comes from: an image channel (0-3: R, G, B, A), zero (4) or one (5). */
using Swizzle = std::array<uint8_t, 4>;

/** One texture in the host's linear layout, ready to upload. */
struct HostTexture {
  uint64_t key = 0;       // texture identity (layout, format, addresses) and swizzle
  uint32_t address = 0;   // guest physical address of the base level
  HostFormat format = HostFormat::kRGBA8;
  Swizzle swizzle{0, 1, 2, 3};  // for the image view, from the fetch constant's swizzle
  uint32_t width = 0, height = 0;
  struct Level {
    uint32_t width, height;     // texels
    uint32_t row_bytes, rows;   // block rows, packed
    std::vector<uint8_t> data;
  };
  std::vector<Level> levels;
  std::string description;  // for logs and the texture viewer
};

/** A texture fetch constant as 6 host-order dwords. */
using Fetch = std::array<uint32_t, 6>;

/** True when the game's textures are captured: with the native renderer on (SF3_NATIVE_GPU=1). */
bool Enabled();

/**
 * The textures drawn with since the last call that are new or whose contents changed, each once.
 * Hashes their memory to tell: called by the present thread, not the game's.
 */
std::vector<Fetch> TakeNew();

/**
 * Converts one texture from guest memory. False (with the reason) for what is not handled yet:
 * other formats, 3D and cube textures.
 */
/** The key Convert gives a fetch constant's texture (HostTexture::key), or 0. */
uint64_t KeyOf(const Fetch& fetch);

/**
 * Notes the textures in the device's fetch constants (device at device_address in guest memory)
 * for this frame. The game's thread, at each draw.
 */
void RecordDevice(const uint8_t* base, uint32_t device_address);

/** A game frame ended: textures in use are checked for changes again. */
void NextFrame();

bool Convert(const Fetch& fetch, HostTexture* out, std::string* why);

}  // namespace sf3::native::textures
