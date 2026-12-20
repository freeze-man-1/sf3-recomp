#!/bin/sh
# Builds the ReXGlue SDK v0.14.0 for Windows x64 with llvm-mingw, on Linux, and installs it where
# the win-amd64-mingw preset finds it (~/xbox-recomp/rexglue-bin/win-amd64-mingw).
#
#   tools/windows/build_sdk_mingw.sh
#
# ReXGlue publishes no Windows build and builds Windows only with MSVC's libraries, which can't be
# passed on; llvm-mingw (github.com/mstorsjo/llvm-mingw, the UCRT build for Linux) has free ones.
# rexglue-sdk-0.14.0-mingw.patch (BSD-3-Clause, as the SDK) makes the SDK build with it:
#   - DLLs named rexbase.dll and not librexbase.dll, as the module loader looks for them
#   - no D3D12 backend (it needs Microsoft's WRL headers); Vulkan serves Windows
#   - PDBs installed from beside each DLL (MinGW's lld writes them there, -Wl,--pdb=)
#   - REXGLUE_CODEGEN_TOOL: a cross build runs the Linux SDK's rexglue for code generation
#   - Windows headers by their lowercase names (MinGW's file names), MSVC-only names replaced
#   - a 16-byte-aligned jmp_buf wrapper (MinGW's alignment is lost in a std::pair, and setjmp
#     stores the XMM registers with aligned moves)
#   - FFmpeg's Windows configuration with MinGW's C library, excrypt's byteswap macros
# It also installs the Windows code generator, rexgluerd.exe, which the SDK installs only for Release.
#
# The checkout at ~/xbox-recomp/rexglue-sdk is not changed: the patch goes on a git worktree of it
# (REXSDK_MINGW, default ~/xbox-recomp/rexglue-sdk-mingw), whose submodules link to the
# checkout's. LLVM_MINGW names llvm-mingw's folder (default ~/xbox-recomp/llvm-mingw).
set -eu
here=$(cd "$(dirname "$0")" && pwd)
root=$HOME/xbox-recomp
sdk=$root/rexglue-sdk
work=${REXSDK_MINGW:-$root/rexglue-sdk-mingw}
build=$root/build-mingw/sdk
prefix=$root/rexglue-bin/win-amd64-mingw
export LLVM_MINGW=${LLVM_MINGW:-$root/llvm-mingw}
[ -x "$LLVM_MINGW/bin/x86_64-w64-mingw32-clang++" ] || {
  echo "No llvm-mingw at $LLVM_MINGW: unpack llvm-mingw-<version>-ucrt-ubuntu-22.04-x86_64.tar.xz there." >&2
  exit 1
}

if [ ! -d "$work" ]; then
  git -C "$sdk" worktree add -q --detach "$work" v0.14.0 2>/dev/null ||
    git -C "$sdk" worktree add -q --detach "$work" HEAD
  (cd "$work" && for p in $(git submodule status | awk '{print $2}'); do
    rmdir "$p" && ln -s "$sdk/$p" "$p"
  done)
  git -C "$work" apply "$here/rexglue-sdk-0.14.0-mingw.patch"
fi

cmake -G Ninja -S "$work" -B "$build" \
  -DCMAKE_TOOLCHAIN_FILE="$here/../../cmake/toolchains/llvm-mingw-x86_64.cmake" \
  -DCMAKE_BUILD_TYPE=RelWithDebInfo -DREXGLUE_BUILD_TESTS=OFF \
  -DCMAKE_INSTALL_PREFIX="$prefix"
ninja -C "$build"
rm -rf "$prefix"
cmake --install "$build"
# The code generator for Windows, for a Windows release's build kit (tools/make_build_kit_windows.py):
# the SDK installs it only from a Release build. With it, its licence (it holds GPL code).
cp "$work/out/win-amd64/rexgluerd.exe" "$prefix/bin/"
cp "$work/docs/licenses/disasm/COPYING" "$prefix/bin/rexglue-COPYING.txt"
cp "$work/src/rexglue/NOTICE" "$prefix/bin/rexglue-NOTICE.txt"
# The install registers the package in ~/.cmake/packages, where a Linux configure could find it.
grep -l "win-amd64-mingw" "$HOME"/.cmake/packages/rexglue/* 2>/dev/null | xargs -r rm -f
echo "$prefix"
