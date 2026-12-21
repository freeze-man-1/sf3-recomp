#!/bin/bash
# Builds the Windows release, SF3Recomp-<version>-Windows-x64.zip, in $WORK/dist: cross-compiled on
# Linux with llvm-mingw, as our own Windows builds are. Run by .github/workflows/release.yml on
# Ubuntu 22.04 after tools/release/linux_packages.sh.
#
#   VERSION=0.1.1 tools/release/build_windows.sh
#
# As the Linux release (tools/release/build_linux.sh), it holds nothing of the game but what builds
# it on the player's PC (spectralforce3.exe --prepare), in tools/build: source/, sdk/ (ReXGlue built
# for MinGW with tools/windows/rexglue-sdk-0.14.0-mingw.patch, and its code generator), ffmpeg/,
# vulkan/include, llvm/ (llvm-mingw for Windows: clang, lld, mingw-w64, libc++), cmake/, ninja/
# and toolchain.cmake (tools/release/toolchain-windows.cmake). Windows itself has the rest: the
# UCRT, and vulkan-1.dll with every Vulkan driver.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../.." && pwd)
. "$here/versions.sh"
version=${VERSION:-dev}
work=${WORK:-$root/out/ci-windows}
name=SF3Recomp-$version-Windows-x64
mkdir -p "$work"
cd "$work"
# unzip exits 1 on warnings (DXC's zip has backslashes in its paths); 2 and up are errors.
unz() { unzip -q -o "$@" || [ $? -eq 1 ]; }
launcher=()
if command -v ccache >/dev/null; then
  launcher=(-DCMAKE_C_COMPILER_LAUNCHER=ccache -DCMAKE_CXX_COMPILER_LAUNCHER=ccache)
fi

echo "::group::llvm-mingw"
fetch "$LLVM_MINGW_LINUX_URL" llvm-mingw-linux.tar.xz "$LLVM_MINGW_LINUX_SHA256"
if [ ! -x llvm-mingw/bin/x86_64-w64-mingw32-clang++ ]; then
  rm -rf llvm-mingw
  mkdir llvm-mingw
  tar -xJf llvm-mingw-linux.tar.xz -C llvm-mingw --strip-components=1
fi
export LLVM_MINGW=$work/llvm-mingw
toolchain=(-DCMAKE_TOOLCHAIN_FILE="$root/cmake/toolchains/llvm-mingw-x86_64.cmake" -DLLVM_MINGW="$LLVM_MINGW")
echo "::endgroup::"

echo "::group::ReXGlue SDK $REXGLUE_TAG for MinGW"
checkout "$REXGLUE_REPO" "$REXGLUE_TAG" rexglue-sdk-win
[ "$(git -C rexglue-sdk-win rev-parse HEAD)" = "$REXGLUE_COMMIT" ] || { echo "rexglue-sdk $REXGLUE_TAG moved" >&2; exit 1; }
git -C rexglue-sdk-win apply "$root/tools/windows/rexglue-sdk-0.14.0-mingw.patch"
cmake -G Ninja -S rexglue-sdk-win -B sdk-win-build "${toolchain[@]}" "${launcher[@]}" \
  -DCMAKE_BUILD_TYPE=RelWithDebInfo -DREXGLUE_BUILD_TESTS=OFF -DCMAKE_INSTALL_PREFIX="$work/sdk-win"
cmake --build sdk-win-build
rm -rf sdk-win
cmake --install sdk-win-build >/dev/null
tool=$(find rexglue-sdk-win sdk-win-build -name rexgluerd.exe -type f | head -n 1)
[ -n "$tool" ] || { echo "The SDK build made no rexgluerd.exe" >&2; exit 1; }
cp "$tool" sdk-win/bin/
cp rexglue-sdk-win/docs/licenses/disasm/COPYING sdk-win/bin/rexglue-COPYING.txt
cp rexglue-sdk-win/src/rexglue/NOTICE sdk-win/bin/rexglue-NOTICE.txt
echo "::endgroup::"

echo "::group::spectralforce3.exe and FFmpeg"
cmake -G Ninja -S "$root" -B app-win "${toolchain[@]}" "${launcher[@]}" -DCMAKE_BUILD_TYPE=RelWithDebInfo \
  -DCMAKE_PREFIX_PATH="$work/sdk-win" -DSF3_LAUNCHER_ONLY=ON -DSF3_VERSION="$version" \
  -DSF3_VULKAN_INCLUDE="$work/rexglue-sdk-win/thirdparty/Vulkan-Headers/include"
cmake --build app-win --target spectralforce3 sf3_ffmpeg_build
echo "::endgroup::"

echo "::group::XenosRecomp's shader translator"
checkout "$XENOS_REPO" "$XENOS_COMMIT" XenosRecomp thirdparty/fmt
cmake -G Ninja -S "$root/tools/xenos" -B xenos-win "${toolchain[@]}" -DCMAKE_BUILD_TYPE=Release \
  -DXENOS_ROOT="$work/XenosRecomp"
cmake --build xenos-win
echo "::endgroup::"

echo "::group::Downloads for the release"
fetch "$LLVM_MINGW_WINDOWS_URL" llvm-mingw-windows.zip "$LLVM_MINGW_WINDOWS_SHA256"
fetch "$DXC_WINDOWS_URL" dxc-windows.zip "$DXC_WINDOWS_SHA256"
fetch "$CMAKE_BASE_URL/cmake-$CMAKE_VERSION-SHA-256.txt" cmake-sha256.txt
fetch "$CMAKE_BASE_URL/cmake-$CMAKE_VERSION-windows-x86_64.zip" cmake-windows.zip \
  "$(awk -v f="cmake-$CMAKE_VERSION-windows-x86_64.zip" '$2 == f {print $1}' cmake-sha256.txt)"
fetch "$NINJA_BASE_URL/ninja-win.zip" ninja-win.zip
echo "::endgroup::"

echo "::group::The release folder"
stage=$work/dist/$name
rm -rf "$work/dist" unpack
mkdir -p "$stage/licenses" "$stage/tools/dxc" "$stage/tools/native_shaders" "$stage/tools/licenses" \
         "$stage/tools/build" unpack
exe=$(find app-win -maxdepth 2 -name spectralforce3.exe -type f | head -n 1)
cp "$exe" "$stage/"
[ ! -f "${exe%.exe}.pdb" ] || cp "${exe%.exe}.pdb" "$stage/"
cp sdk-win/bin/*.dll sdk-win/bin/*.pdb "$stage/"  # ReXGlue's runtime, SDL3, Tracy
cp "$root/recomplauncher.json" "$stage/"
cp "$root/branding/icon.svg" "$stage/icon.svg"
cp "$root/branding/icon-512.png" "$stage/icon.png"
cp "$root/tools/windows/README-Windows.txt" "$stage/README.txt"
cp "$root/LICENSE" "$stage/licenses/SF3Recomp-LICENSE.txt"
cp "$root/THIRD_PARTY.md" "$stage/licenses/"
cp -R sdk-win/licenses "$stage/licenses/rexglue" 2>/dev/null || true
cp sdk-win/bin/rexglue-COPYING.txt sdk-win/bin/rexglue-NOTICE.txt "$stage/licenses/"
cp llvm-mingw/LICENSE.TXT "$stage/licenses/LLVM-libc++-libunwind.txt"
cp llvm-mingw/x86_64-w64-mingw32/share/mingw32/COPYING.MinGW-w64-runtime.txt "$stage/licenses/"

# The shader tools.
cp xenos-win/xenos_hlsl.exe XenosRecomp/XenosRecomp/shader_common.h "$stage/tools/"
cp XenosRecomp/LICENSE.md "$stage/tools/licenses/XenosRecomp.md"
unz dxc-windows.zip -d unpack/dxc
cp unpack/dxc/bin/x64/dxc.exe unpack/dxc/bin/x64/dxcompiler.dll "$stage/tools/dxc/"
cp unpack/dxc/LICENSE-LLVM.txt "$stage/tools/licenses/DXC.txt"
cp "$root"/src/native/shaders/* "$stage/tools/native_shaders/"

kit=$stage/tools/build
mkdir -p "$kit/source"
(cd "$root" && git ls-files -co --exclude-standard -z | xargs -0 cp -P --parents -t "$kit/source")
# The SDK as installed (its CMake files name the DLLs in bin/), without the debug information.
cp -a sdk-win "$kit/sdk"
rm -f "$kit"/sdk/bin/*.pdb
mkdir -p "$kit/ffmpeg"
cp -R app-win/ffmpeg/include app-win/ffmpeg/lib "$kit/ffmpeg/"
rm -rf "$kit/ffmpeg/lib/pkgconfig"
mkdir -p "$kit/vulkan"
cp -R rexglue-sdk-win/thirdparty/Vulkan-Headers/include "$kit/vulkan/"
cp rexglue-sdk-win/thirdparty/Vulkan-Headers/LICENSE.md "$kit/vulkan/" 2>/dev/null || true
cp "$here/toolchain-windows.cmake" "$kit/toolchain.cmake"

# llvm-mingw for Windows, x86-64 only.
unz llvm-mingw-windows.zip -d unpack/llvm
mv unpack/llvm/llvm-mingw-*-ucrt-x86_64 "$kit/llvm"
(cd "$kit/llvm" && rm -rf aarch64-w64-mingw32 armv7-w64-mingw32 i686-w64-mingw32 python share/man \
   include/lldb lib/python* bin/aarch64-* bin/armv7-* bin/i686-* bin/arm64ec-* bin/lldb* bin/clangd* \
   bin/clang-tidy* bin/clang-format* bin/clang-scan-deps* bin/liblldb* bin/python* bin/*-lldb*)
# CMake and Ninja.
unz cmake-windows.zip -d unpack/cmake
mv unpack/cmake/cmake-"$CMAKE_VERSION"-windows-x86_64 "$kit/cmake"
(cd "$kit/cmake" && rm -rf man share/aclocal share/bash-completion share/emacs share/vim bin/cmake-gui.exe \
   bin/cpack.exe bin/ctest.exe bin/cmcldeps.exe)
find "$kit/cmake/doc" -mindepth 2 ! -name 'Copyright.txt' -delete 2>/dev/null || true
mkdir -p "$kit/ninja"
unz ninja-win.zip -d "$kit/ninja"
echo "Ninja $(basename "$NINJA_BASE_URL"): Apache License 2.0, https://github.com/ninja-build/ninja" \
  > "$kit/ninja/LICENSE.txt"
rm -rf unpack
echo "::endgroup::"

echo "::group::Imports"
# Every DLL the release's programs import is in the folder or part of Windows.
system='^(api-ms-win-.*|kernel32|user32|gdi32|ole32|oleaut32|shell32|advapi32|ws2_32|bcrypt|winmm|dxgi|dbghelp|version|setupapi|imm32|shlwapi|comdlg32|cfgmgr32|hid|ntdll|uxtheme|dwmapi|winhttp|crypt32|psapi|powrprof|xinput1_4|combase|userenv|msvcrt|rpcrt4)\.dll$'
bad=""
for f in "$stage"/*.exe "$stage"/*.dll "$stage"/tools/*.exe; do
  for dll in $("$LLVM_MINGW/bin/llvm-readobj" --coff-imports "$f" | sed -n 's/^ *Name: //p' | sort -u); do
    lower=$(echo "$dll" | tr A-Z a-z)
    if ! echo "$lower" | grep -Eq "$system" && [ ! -f "$stage/$dll" ] && [ ! -f "$(dirname "$f")/$dll" ]; then
      bad="$bad $(basename "$f"):$dll"
    fi
  done
done
[ -z "$bad" ] || { echo "Imports that are neither in the folder nor part of Windows:$bad" >&2; exit 1; }
echo "::endgroup::"

echo "::group::Nothing of the game"
sh "$here/check_no_game_data.sh" "$stage"
echo "::endgroup::"

(cd "$work/dist" && zip -q -r -9 "$name.zip" "$name")
ls -la "$work/dist"
