# What a release is built from, for tools/release/build_*.sh. Sourced.

# The ReXGlue SDK (BSD-3-Clause, its code generator GPL-2.0-or-later), built from source.
REXGLUE_REPO=https://github.com/rexglue/rexglue-sdk.git
REXGLUE_TAG=v0.14.0
REXGLUE_COMMIT=54dc932a01b044847f022810a6abbb9d4f8ca4d4

# XenosRecomp (MIT): its shader translator, with tools/xenos/sf3.patch.
XENOS_REPO=https://github.com/hedge-dev/XenosRecomp.git
XENOS_COMMIT=70a084c2392378818a4da4086e8e3420b4c3ea8d

# Microsoft's DXC (LLVM licence): Linux is built from source (Microsoft's build needs glibc 2.38),
# Windows is Microsoft's.
DXC_REPO=https://github.com/microsoft/DirectXShaderCompiler.git
DXC_TAG=v1.10.2611
DXC_WINDOWS_URL=https://github.com/microsoft/DirectXShaderCompiler/releases/download/v1.10.2611/dxc_2026_11_26.zip
DXC_WINDOWS_SHA256=c3a3a2ae487b80907671eb2b141749a875fe316f50de228d1bf20eb96374f113

# llvm-mingw (github.com/mstorsjo/llvm-mingw): the Windows build's compiler, on Linux, and the one a
# Windows release carries.
LLVM_MINGW_LINUX_URL=https://github.com/mstorsjo/llvm-mingw/releases/download/20261215/llvm-mingw-20261215-ucrt-ubuntu-22.04-x86_64.tar.xz
LLVM_MINGW_LINUX_SHA256=7f4e94c4c3a22644d55d161c15c3c0cb4aae2373a83af87e460bb8c0af7058be
LLVM_MINGW_WINDOWS_URL=https://github.com/mstorsjo/llvm-mingw/releases/download/20261215/llvm-mingw-20261215-ucrt-x86_64.zip
LLVM_MINGW_WINDOWS_SHA256=3a8a99a53ba23f48e8f9c41214e3170a97aeb1b0b7d9dd2eb4e2c514669a2797

# CMake and Ninja, which a release carries to build the game (checked against CMake's published
# SHA-256 list; Ninja publishes none).
CMAKE_VERSION=4.5.2
CMAKE_BASE_URL=https://github.com/Kitware/CMake/releases/download/v4.5.2
NINJA_BASE_URL=https://github.com/ninja-build/ninja/releases/download/v1.13.2

# appimagetool, for the Linux AppImage.
APPIMAGETOOL_URL=https://github.com/AppImage/appimagetool/releases/download/1.9.1/appimagetool-x86_64.AppImage

# Downloads url to file once; checks it when a SHA-256 is given.
fetch() {
  if [ ! -f "$2" ]; then
    curl -fsSL --retry 3 -o "$2.part" "$1"
    mv "$2.part" "$2"
  fi
  if [ -n "${3:-}" ]; then echo "$3  $2" | sha256sum -c - >/dev/null || { echo "$2: wrong SHA-256" >&2; return 1; }; fi
}

# A shallow checkout of repo at commit (or tag) in dir, with the named submodules (all when none).
checkout() {
  repo=$1 ref=$2 dir=$3; shift 3
  if [ ! -d "$dir/.git" ]; then
    git init -q "$dir"
    git -C "$dir" remote add origin "$repo"
  fi
  git -C "$dir" fetch -q --depth 1 origin "$ref"
  git -C "$dir" checkout -q --force FETCH_HEAD
  if [ $# -eq 0 ]; then
    git -C "$dir" submodule update -q --init --recursive --depth 1
  else
    git -C "$dir" submodule update -q --init --depth 1 -- "$@"
  fi
}
