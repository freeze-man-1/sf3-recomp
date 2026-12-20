#!/bin/sh
# Packs a Windows release of the port as SF3Recomp-<version>-Windows-x64.zip, the layout
# RecompLauncher installs: one folder with spectralforce3.exe, the DLLs, tools/,
# recomplauncher.json and the icon. It runs on Windows 10 or 11 (x64) with nothing to install.
#
#   tools/package_windows.sh [config] [out_dir]     config: RelWithDebInfo (default), Release, Debug
#
# Built from the win-amd64-mingw preset (cross-compiled on Linux with llvm-mingw). As the Linux
# release (tools/package_release.sh), it carries NO game data: not the game's programs
# (sf3_retail.exe, sf3.exe: recompiled from the game's code) nor the shaders the build translated
# from its effect files. The player builds them from their own disc with spectralforce3.exe
# --prepare (recomplauncher.json "prepare"), which uses tools/:
#   build/                        the build kit (tools/make_build_kit_windows.py): ReXGlue's code
#                                 generator, llvm-mingw's clang and lld for Windows, our own code
#                                 compiled; expected.sha256 holds the hashes of the programs
#   xenos_hlsl.exe, shader_common.h   XenosRecomp's shader translator (MIT)
#   dxc/                          Microsoft's DXC for Windows: dxc.exe and dxcompiler.dll (LLVM
#                                 license). dxil.dll, under Microsoft's own licence, is not needed
#                                 for SPIR-V and does not go in.
#   native_shaders/               the renderer's own shaders (src/native/shaders)
#   shaders.sha256                the hashes of this build's shaders, which the player's must match
#
# Everything else the programs need is part of Windows: the C runtime is the UCRT (in every
# Windows 10 and 11), the C++ runtime and FFmpeg are linked in, and vulkan-1.dll comes with every
# graphics driver that has Vulkan. The script fails on an import that is neither in the folder nor
# part of Windows, and on any file in the folder that is the game's.
#
# The check: as a player's PC does, the staged release builds the game under Wine
# (wine spectralforce3.exe --prepare) from this checkout's assets/retail (default.xex and fx/) and
# assets/default.xex (NOTES.md, "Setup"). spectralforce3.exe itself fails unless every program and
# shader it makes has the hash this build's has. A program whose XEX is missing here, or everything
# without Wine, is not checked; SF3_NO_CHECK=1 skips the check.
#
# Besides the preset's build it needs the Windows builds of two tools, unpacked, of the releases
# the build used:
#   LLVM_MINGW_WINDOWS   llvm-mingw-<version>-ucrt-x86_64.zip (default: the one unpacked in
#                        ~/xbox-recomp/llvm-mingw-win)
#   DXC_WINDOWS          dxc_<date>.zip (default ~/xbox-recomp/dxc-win)
set -eu
cd "$(dirname "$0")/.."
config=${1:-RelWithDebInfo}
out=${2:-out/release}
binary_dir=out/build/win-amd64-mingw
build=$binary_dir/$config
version=$(git describe --tags --always --dirty 2>/dev/null || echo dev)
version=${version#v}  # tag v0.1.0: SF3Recomp-0.1.0-...
name=SF3Recomp-$version-Windows-x64
cache_value() { sed -n "s/^$1:[A-Z]*=//p" "$binary_dir/CMakeCache.txt"; }
llvm_mingw=$(cache_value LLVM_MINGW)
sdk=$(cache_value rexglue_DIR | sed 's|/lib/cmake/rexglue$||')
xenos_root=$(cache_value SF3_XENOS_ROOT)
# The one unpacked there by default; tools/make_build_kit_windows.py checks it is the build's clang.
llvm_windows=${LLVM_MINGW_WINDOWS:-$(ls -d "$HOME"/xbox-recomp/llvm-mingw-win/llvm-mingw-*-ucrt-x86_64 2>/dev/null | tail -n 1)}
dxc_windows=${DXC_WINDOWS:-$HOME/xbox-recomp/dxc-win}

missing() { echo "Missing $1." >&2; exit 1; }
lower_config=$(echo "$config" | tr A-Z a-z)
for f in sf3_retail.exe sf3.exe spectralforce3.exe; do
  [ -f "$build/$f" ] || missing "$build/$f: build it first (cmake --build --preset win-amd64-mingw-$lower_config)"
done
[ -f "$build/shaders/index.tsv" ] || missing "$build/shaders: the build made no shaders (cmake/sf3_shaders.cmake)"
xenos_exe=$binary_dir/xenos_hlsl_windows/xenos_hlsl.exe
[ -f "$xenos_exe" ] || missing "$xenos_exe (cmake/sf3_shaders.cmake builds it)"
[ -f "$xenos_root/XenosRecomp/shader_common.h" ] || missing "XenosRecomp at $xenos_root"
readobj=$llvm_mingw/bin/llvm-readobj
[ -x "$readobj" ] || missing "llvm-readobj in $llvm_mingw/bin"
[ -f "$llvm_windows/bin/clang.exe" ] || missing "llvm-mingw for Windows at $llvm_windows (LLVM_MINGW_WINDOWS)"
[ -f "$dxc_windows/bin/x64/dxc.exe" ] || missing "DXC for Windows at $dxc_windows (DXC_WINDOWS)"

stage=$out/$name
rm -rf "$stage"
mkdir -p "$stage/licenses" "$stage/tools/dxc" "$stage/tools/native_shaders" "$stage/tools/licenses"

# The release's own programs: spectralforce3.exe and ReXGlue's runtime, never the game's.
cp "$build/spectralforce3.exe" "$build/spectralforce3.pdb" "$stage/"
for f in "$build"/*.dll; do
  cp "$f" "$stage/"
  [ ! -f "${f%.dll}.pdb" ] || cp "${f%.dll}.pdb" "$stage/"
done
cp recomplauncher.json "$stage/"
# The port's own icon (branding/, drawn for it: no game art).
cp branding/icon.svg "$stage/icon.svg"
cp branding/icon-512.png "$stage/icon.png"
cp tools/windows/README-Windows.txt "$stage/README.txt"
cp THIRD_PARTY.md "$stage/licenses/"
cp LICENSE "$stage/licenses/SF3Recomp-LICENSE.txt"
cp -R "$sdk/licenses" "$stage/licenses/rexglue"
cp "$llvm_mingw/LICENSE.TXT" "$stage/licenses/LLVM-libc++-libunwind.txt"
cp "$llvm_mingw/x86_64-w64-mingw32/share/mingw32/COPYING.MinGW-w64-runtime.txt" "$stage/licenses/"

# The shaders' tools.
cp "$xenos_exe" "$xenos_root/XenosRecomp/shader_common.h" "$stage/tools/"
cp "$xenos_root/LICENSE.md" "$stage/tools/licenses/XenosRecomp.md"
cp "$dxc_windows/bin/x64/dxc.exe" "$dxc_windows/bin/x64/dxcompiler.dll" "$stage/tools/dxc/"
cp "$dxc_windows/LICENSE-LLVM.txt" "$stage/tools/licenses/DXC.txt"
cp src/native/shaders/* "$stage/tools/native_shaders/"
# Hashes only: they say which files the player's build must make, and hold none of the game.
(cd "$build/shaders" && LC_ALL=C sha256sum -- *.spv index.tsv) > "$stage/tools/shaders.sha256"

# The programs' build kit, and the hashes the player's programs must have.
python3 -I tools/make_build_kit_windows.py "$binary_dir" "$config" "$stage/tools/build" "$llvm_windows"
(cd "$build" && sha256sum -- sf3_retail.exe sf3.exe) > "$stage/tools/build/expected.sha256"

# Every import must be in the program's folder or part of Windows.
system='^(api-ms-win-.*|kernel32|user32|gdi32|ole32|oleaut32|shell32|advapi32|ws2_32|bcrypt|winmm|dxgi|dbghelp|version|setupapi|imm32|shlwapi|comdlg32|cfgmgr32|hid|ntdll|uxtheme|dwmapi|winhttp|crypt32|psapi|powrprof|xinput1_4|combase|userenv|msvcrt|rpcrt4)\.dll$'
bad=""
for f in "$stage"/*.exe "$stage"/*.dll "$stage/tools/xenos_hlsl.exe" "$stage"/tools/dxc/*; do
  case $f in *.exe|*.dll) ;; *) continue ;; esac
  own=$(cd "$(dirname "$f")" && ls | tr A-Z a-z)
  for dll in $("$readobj" --coff-imports "$f" | sed -n 's/^ *Name: //p' | tr A-Z a-z); do
    if echo "$own" | grep -qx "$dll"; then continue; fi
    if echo "$dll" | grep -Eq "$system"; then continue; fi
    bad="$bad $(basename "$f")->$dll"
  done
done
if [ -n "$bad" ]; then
  echo "Imports that are neither in the folder nor part of Windows:$bad" >&2
  exit 1
fi

# None of the game: its programs, the shaders made from it, its files.
game_files=$(cd "$stage" && find . \( -iname 'sf3.exe' -o -iname 'sf3_retail.exe' -o -iname 'sf3.pdb' \
  -o -iname 'sf3_retail.pdb' -o -iname '*.xex' -o -iname '*.iso' -o -iname '*.xiso' -o -iname '*.spv' \
  -o -iname '*.pe' -o -path './shaders' -o -path './game' -o -iname 'sf3_leaf_gen.inc' \
  -o \( -iname 'sf3_leaf.cpp.obj' -size +64k \) -o -iname 'sf3_retail_recomp*' -o -iname 'sf3_recomp*' \
  -o \( -iname '*.hlsl' ! -path './tools/native_shaders/*' ! -path './tools/build/project/src/native/shaders/*' \) \) -print)
if [ -n "$game_files" ]; then
  echo "Files of the game in the release:" $game_files >&2
  exit 1
fi

# The check: the release builds the game from a disc, under Wine, as a player's PC does.
if [ -n "${SF3_NO_CHECK:-}" ]; then
  echo "SF3_NO_CHECK: the release's build is not checked." >&2
elif ! command -v wine >/dev/null; then
  echo "No Wine: the release's build is not checked." >&2
else
  check=$(mkdir -p "$out" && cd "$out" && pwd)/.check
  rm -rf "$check"
  mkdir -p "$check/data"
  cp -R "$stage" "$check/release"
  for variant in retail devkit; do
    case $variant in
      retail) xex=assets/retail/default.xex exe=sf3_retail.exe ;;
      *) xex=assets/default.xex exe=sf3.exe ;;
    esac
    if [ ! -f "$xex" ]; then
      echo "No $xex here: $exe is not checked." >&2
      continue
    fi
    # A game folder as on the disc: default.xex, and for the retail build the effect files.
    disc=$check/disc-$variant
    mkdir -p "$disc/360ResourceEN"
    cp "$xex" "$disc/default.xex"
    [ "$variant" != retail ] || cp assets/retail/fx/*.obj "$disc/360ResourceEN/"
    rm -rf "$check/data/game"
    echo "Checking that the release builds $exe as ours, as a player's PC does (under Wine)"
    if ! WINEDEBUG=-all RECOMPLAUNCHER_DATA=$(winepath -w "$check/data") \
        wine "$check/release/spectralforce3.exe" --prepare --game="$(winepath -w "$disc")" \
        > "$check/$variant.log" 2>&1; then
      grep -v '^progress' "$check/$variant.log" | tail -n 20 >&2
      echo "Building $exe with the release failed (log: $check/$variant.log)." >&2
      exit 1
    fi
    if ! cmp -s "$check/data/game/$exe" "$build/$exe"; then
      echo "The release's $exe differs from $build/$exe." >&2
      exit 1
    fi
    echo "  $exe: the same as ours"
  done
  rm -rf "$check"
fi

rm -f "$out/$name.zip"
(cd "$out" && zip -qr9 "$name.zip" "$name")
echo "$out/$name.zip"
