#!/bin/sh
# Packs a Linux release of the port as SF3Recomp-<version>-Linux-x64.tar.xz, the layout
# RecompLauncher installs: one folder with spectralforce3, the libraries, tools/,
# recomplauncher.json and the icon.
#
#   tools/package_release.sh [config] [out_dir]     config: RelWithDebInfo (default), Release, Debug
#
# No game data goes in: not the game's programs (sf3_retail, sf3: recompiled from the game's
# code), not the shaders the build translated from its effect files, not the user/ (saves), logs/
# or sf3.toml a run left in the build folder. The player builds the game from their own disc with
# spectralforce3 --prepare (recomplauncher.json "prepare"), which uses tools/:
#   build/                        the build kit (tools/make_build_kit.py): ReXGlue's code
#                                 generator, clang and the headers our build used, our own code
#                                 compiled; expected.sha256 holds the hashes of the programs
#   xenos_hlsl, shader_common.h   XenosRecomp's shader translator (MIT, licenses/XenosRecomp.md)
#   translate.sh, compile_spirv.sh the same scripts as the source build (cmake/sf3_shaders.cmake)
#   dxc/                          Microsoft's DXC, bin/dxc and lib/ (LLVM license, licenses/DXC.txt)
#   native_shaders/               the renderer's own shaders (src/native/shaders)
#   shaders.sha256                the hashes of this build's shaders, which the player's must match
#
# The kit builds programs byte-identical to this build's (it runs our build's commands with the
# same compiler, headers and paths), so tools/build/expected.sha256 holds the hashes of
# $build/sf3_retail and $build/sf3. To be sure the release does, packaging builds each one with the
# kit, as a player's PC does, from this checkout's assets/retail/default.xex and assets/default.xex
# (NOTES.md, "Setup"), and fails if one differs. A program whose XEX is missing here is not checked.
set -eu
cd "$(dirname "$0")/.."
config=${1:-RelWithDebInfo}
out=${2:-out/release}
binary_dir=out/build/linux-amd64
build=$binary_dir/$config
version=$(git describe --tags --always --dirty 2>/dev/null || echo dev)
version=${version#v}  # tag v0.1.0: SF3Recomp-0.1.0-...
name=SF3Recomp-$version-Linux-x64
cache_value() { sed -n "s/^$1:[A-Z]*=//p" "$binary_dir/CMakeCache.txt"; }
xenos_root=$(cache_value SF3_XENOS_ROOT)
dxc_dir=$(cache_value SF3_DXC_DIR)

missing() { echo "Missing $1." >&2; exit 1; }
for f in sf3_retail sf3 spectralforce3; do
  [ -x "$build/$f" ] || missing "$build/$f: build it first (cmake --build --preset linux-amd64-$(echo "$config" | tr A-Z a-z))"
done
[ -f "$build/shaders/index.tsv" ] || missing "$build/shaders: the build made no shaders (cmake/sf3_shaders.cmake)"
[ -x "$binary_dir/xenos_hlsl/xenos_hlsl" ] || missing "$binary_dir/xenos_hlsl/xenos_hlsl"
[ -f "$xenos_root/XenosRecomp/shader_common.h" ] || missing "XenosRecomp at $xenos_root"
[ -x "$dxc_dir/bin/dxc" ] || missing "DXC at $dxc_dir"

stage=$out/$name
rm -rf "$stage"
mkdir -p "$stage/tools/dxc/bin" "$stage/tools/dxc/lib" "$stage/tools/native_shaders" "$stage/tools/licenses"
cp -a "$build/spectralforce3" "$stage/"
cp -a "$build"/*.so "$build"/*.so.* "$stage/" 2>/dev/null || true
cp recomplauncher.json "$stage/"
mkdir -p "$stage/licenses"
cp LICENSE "$stage/licenses/SF3Recomp-LICENSE.txt"
cp THIRD_PARTY.md "$stage/licenses/"
# The port's own icon (branding/, drawn for it: no game art), for the game's page on
# recomplauncher.com and desktop shortcuts. tools/render_icon.py renders the PNGs.
cp branding/icon.svg "$stage/icon.svg"
cp branding/icon-512.png "$stage/icon.png"

# The shaders.
cp "$binary_dir/xenos_hlsl/xenos_hlsl" "$xenos_root/XenosRecomp/shader_common.h" \
   tools/xenos/translate.sh tools/xenos/compile_spirv.sh "$stage/tools/"
cp "$xenos_root/LICENSE.md" "$stage/tools/licenses/XenosRecomp.md"
cp "$dxc_dir/bin/dxc" "$stage/tools/dxc/bin/"
cp "$dxc_dir"/lib/*.so "$stage/tools/dxc/lib/"
cp "$dxc_dir/LICENSE-LLVM.txt" "$stage/tools/licenses/DXC.txt"
cp src/native/shaders/* "$stage/tools/native_shaders/"
# Hashes only: they say which files the player's build must make, and hold none of the game.
(cd "$build/shaders" && LC_ALL=C sha256sum -- *.spv index.tsv) > "$stage/tools/shaders.sha256"

# The programs.
python3 -I tools/make_build_kit.py "$binary_dir" "$config" "$stage/tools/build"
reference=$out/.reference
rm -rf "$reference"
mkdir -p "$reference"
(cd "$build" && sha256sum -- sf3_retail sf3) > "$stage/tools/build/expected.sha256"
for variant in retail devkit; do
  manifest=$(sed -n 's/^SF3_MANIFEST=//p' "$stage/tools/build/$variant.sh")
  exe=$(sed -n 's/^SF3_EXE=//p' "$stage/tools/build/$variant.sh")
  xex=$(sed -n 's/^file_path *= *"\(.*\)"/\1/p' "$manifest")
  if [ ! -f "$xex" ]; then
    echo "No $xex here: $exe is not checked." >&2
    continue
  fi
  echo "Checking that the kit builds $exe as ours, as a player's PC does (a few minutes)"
  if ! SF3_PE=$(pwd)/analysis/retail.pe LIBDIR=$(cd "$stage" && pwd) sh "$stage/tools/build/build_game.sh" "$variant" "$xex" \
      "$reference/$exe" "$reference/work-$variant" > "$reference/$variant.log" 2>&1; then
    grep -v '^progress' "$reference/$variant.log" | tail -n 20 >&2
    echo "Building $exe with the kit failed." >&2
    exit 1
  fi
  if ! cmp -s "$reference/$exe" "$build/$exe"; then
    echo "The kit's $exe differs from $build/$exe: the release would not build ours." >&2
    exit 1
  fi
  rm -rf "$reference/work-$variant" "$reference/$exe"
done
rm -rf "$reference"

# None of the game: its programs, the shaders and code made from it, its files.
game_files=$(cd "$stage" && find . \( -name 'sf3' -o -name 'sf3_retail' -o -iname '*.xex' -o -iname '*.iso' \
  -o -iname '*.xiso' -o -iname '*.spv' -o -iname '*.pe' -o -path './shaders' -o -path './game' \
  -o -name 'sf3_leaf_gen.inc' -o \( -name 'sf3_leaf.cpp.o' -size +64k \) -o -name 'sf3_retail_recomp*' -o -name 'sf3_recomp*' \
  -o \( -iname '*.hlsl' ! -path './tools/native_shaders/*' ! -path './tools/build/project/src/native/shaders/*' \) \) -print)
if [ -n "$game_files" ]; then
  echo "Files of the game in the release:" $game_files >&2
  exit 1
fi

XZ_OPT=${XZ_OPT:--T0} tar -C "$out" -cJf "$out/$name.tar.xz" "$name"
echo "$out/$name.tar.xz"
