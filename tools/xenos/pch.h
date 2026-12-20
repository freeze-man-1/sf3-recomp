// Replaces XenosRecomp's pch.h: the same standard headers, without Windows, DXC, smol-v,
// xxHash and zstd (only the HLSL translation is built).
#pragma once
#include <algorithm>
#include <bit>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <map>
#include <fmt/core.h>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>
#include <type_traits>

// Big-endian field wrapper that XenosRecomp's headers expect (its pch.h defines the same).
template <typename T>
static T byteSwap(T value) {
  if constexpr (sizeof(T) == 1) return value;
  else if constexpr (sizeof(T) == 2) return static_cast<T>(__builtin_bswap16(static_cast<uint16_t>(value)));
  else if constexpr (sizeof(T) == 4) return static_cast<T>(__builtin_bswap32(static_cast<uint32_t>(value)));
  else return static_cast<T>(__builtin_bswap64(static_cast<uint64_t>(value)));
}

template <typename T>
struct be {
  T value;
  T get() const {
    if constexpr (std::is_enum_v<T>) return T(byteSwap(std::underlying_type_t<T>(value)));
    else return byteSwap(value);
  }
  operator T() const { return get(); }
};
