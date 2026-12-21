#!/bin/bash
# Builds the Linux release: SF3Recomp-<version>-Linux-x64.tar.xz and the same folder as
# SF3Recomp-<version>-Linux-x64.AppImage, in $WORK/dist. Run by .github/workflows/release.yml on
# Ubuntu 22.04 after tools/release/linux_packages.sh, so everything in it runs on glibc 2.35 or
# newer: the C++ library is linked into every program statically.
#
#   VERSION=0.1.1 tools/release/build_linux.sh
#
# A release holds nothing of the game. It holds what builds the game on the player's PC from their
# own disc (spectralforce3 --prepare, src/spectralforce3.cpp), in tools/build:
#
#   source/          this project's sources, as in git
#   sdk/             the ReXGlue SDK, built here as RelWithDebInfo (its libraries are the release's
#                    own, in the release folder: sdk/lib links to them), and its code generator
#   ffmpeg/          FFmpeg as cmake/sf3_ffmpeg.cmake builds it, static
#   vulkan/include   the Vulkan headers (the SDK's copy)
#   llvm/            clang and lld 20, with the libraries they need that glibc doesn't provide
#   sysroot/         Ubuntu 22.04's C library and GCC 13's C++ library, headers and link files
#   cmake/, ninja/   CMake and Ninja
#   toolchain.cmake  tools/release/toolchain-linux.cmake
#
# and in tools/ the shader tools (XenosRecomp's translator, DXC), as 0.1.0 had them.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../.." && pwd)
. "$here/versions.sh"
version=${VERSION:-dev}
work=${WORK:-$root/out/ci}
name=SF3Recomp-$version-Linux-x64
gcc_dir=/usr/lib/gcc/x86_64-linux-gnu/13
llvm=/usr/lib/llvm-20
static="-static-libstdc++ -static-libgcc"
cc=(-DCMAKE_C_COMPILER=clang-20 -DCMAKE_CXX_COMPILER=clang++-20)
if command -v ccache >/dev/null; then
  cc+=(-DCMAKE_C_COMPILER_LAUNCHER=ccache -DCMAKE_CXX_COMPILER_LAUNCHER=ccache)
fi
[ -d "$gcc_dir" ] || { echo "No GCC 13 at $gcc_dir (tools/release/linux_packages.sh)" >&2; exit 1; }
mkdir -p "$work"
cd "$work"

echo "::group::ReXGlue SDK $REXGLUE_TAG"
checkout "$REXGLUE_REPO" "$REXGLUE_TAG" rexglue-sdk
[ "$(git -C rexglue-sdk rev-parse HEAD)" = "$REXGLUE_COMMIT" ] || { echo "rexglue-sdk $REXGLUE_TAG moved" >&2; exit 1; }
cmake -G Ninja -S rexglue-sdk -B sdk-build "${cc[@]}" -DCMAKE_BUILD_TYPE=RelWithDebInfo \
  -DCMAKE_C_FLAGS=-march=x86-64-v2 -DCMAKE_CXX_FLAGS=-march=x86-64-v2 -DCMAKE_CXX_STANDARD=23 \
  -DREXGLUE_BUILD_TESTS=OFF -DREXGLUE_GCC_INSTALL_DIR=$gcc_dir \
  -DCMAKE_EXE_LINKER_FLAGS="$static" -DCMAKE_SHARED_LINKER_FLAGS="$static" -DCMAKE_MODULE_LINKER_FLAGS="$static" \
  -DCMAKE_INSTALL_PREFIX="$work/sdk"
cmake --build sdk-build
rm -rf sdk
cmake --install sdk-build >/dev/null
# The code generator: the SDK installs it only from a Release build (CMakeLists.txt, SF3_REXGLUE_TOOL).
tool=$(find rexglue-sdk/out sdk-build -name rexgluerd -type f -perm -u+x | head -n 1)
[ -n "$tool" ] || { echo "The SDK build made no rexgluerd" >&2; exit 1; }
mkdir -p sdk/bin
cp "$tool" sdk/bin/rexglue
patchelf --set-rpath '$ORIGIN/../lib' sdk/bin/rexglue
cp rexglue-sdk/docs/licenses/disasm/COPYING sdk/bin/rexglue-COPYING.txt
cp rexglue-sdk/src/rexglue/NOTICE sdk/bin/rexglue-NOTICE.txt
echo "::endgroup::"

echo "::group::spectralforce3 and FFmpeg"
cmake -G Ninja -S "$root" -B app-build "${cc[@]}" -DCMAKE_BUILD_TYPE=RelWithDebInfo \
  -DCMAKE_PREFIX_PATH="$work/sdk" -DSF3_LAUNCHER_ONLY=ON -DSF3_VERSION="$version" \
  -DSF3_VULKAN_INCLUDE="$work/rexglue-sdk/thirdparty/Vulkan-Headers/include" \
  -DSF3_REXGLUE_TOOL="$work/sdk/bin/rexglue" -DCMAKE_EXE_LINKER_FLAGS="$static"
cmake --build app-build --target spectralforce3 sf3_ffmpeg_build
echo "::endgroup::"

echo "::group::XenosRecomp's shader translator"
checkout "$XENOS_REPO" "$XENOS_COMMIT" XenosRecomp thirdparty/fmt
cmake -G Ninja -S "$root/tools/xenos" -B xenos-build "${cc[@]}" -DCMAKE_BUILD_TYPE=Release \
  -DXENOS_ROOT="$work/XenosRecomp" -DCMAKE_EXE_LINKER_FLAGS="$static"
cmake --build xenos-build
echo "::endgroup::"

echo "::group::DXC $DXC_TAG"
if [ ! -x dxc/bin/dxc ]; then  # kept between runs by the workflow's cache
  checkout "$DXC_REPO" "$DXC_TAG" dxc-src
  cmake -G Ninja -S dxc-src -B dxc-build -C dxc-src/cmake/caches/PredefinedParams.cmake "${cc[@]}" \
    -DCMAKE_BUILD_TYPE=Release -DLLVM_ENABLE_ASSERTIONS=OFF -DLLVM_INCLUDE_TESTS=OFF \
    -DCLANG_INCLUDE_TESTS=OFF -DHLSL_INCLUDE_TESTS=OFF -DSPIRV_BUILD_TESTS=OFF \
    -DCMAKE_EXE_LINKER_FLAGS="$static" -DCMAKE_SHARED_LINKER_FLAGS="$static"
  cmake --build dxc-build --target dxc
  rm -rf dxc
  mkdir -p dxc/bin dxc/lib
  cp dxc-build/bin/dxc dxc/bin/
  cp -a dxc-build/lib/libdxcompiler.so* dxc/lib/
  cp dxc-src/LICENSE.TXT dxc/LICENSE-LLVM.txt
  patchelf --set-rpath '$ORIGIN/../lib' dxc/bin/dxc
fi
dxc/bin/dxc --version
echo "::endgroup::"

echo "::group::The release folder"
stage=$work/dist/$name
rm -rf "$work/dist"
mkdir -p "$stage/licenses" "$stage/tools/dxc" "$stage/tools/native_shaders" "$stage/tools/licenses" \
         "$stage/tools/build"
cp "$(find app-build -maxdepth 2 -name spectralforce3 -type f | head -n 1)" "$stage/"
cp -a sdk/lib/*.so* "$stage/"  # ReXGlue's libraries and modules, SDL3, Tracy
cp "$root/recomplauncher.json" "$stage/"
cp "$root/branding/icon.svg" "$stage/icon.svg"
cp "$root/branding/icon-512.png" "$stage/icon.png"
cp "$here/README-Linux.txt" "$stage/README.txt"
cp "$root/LICENSE" "$stage/licenses/SF3Recomp-LICENSE.txt"
cp "$root/THIRD_PARTY.md" "$stage/licenses/"
cp -R sdk/licenses "$stage/licenses/rexglue" 2>/dev/null || true
cp sdk/bin/rexglue-COPYING.txt sdk/bin/rexglue-NOTICE.txt "$stage/licenses/"

# The shader tools.
cp xenos-build/xenos_hlsl XenosRecomp/XenosRecomp/shader_common.h "$root/tools/xenos/translate.sh" \
   "$root/tools/xenos/compile_spirv.sh" "$stage/tools/"
cp -a dxc/bin dxc/lib "$stage/tools/dxc/"
cp "$root"/src/native/shaders/* "$stage/tools/native_shaders/"
cp XenosRecomp/LICENSE.md "$stage/tools/licenses/XenosRecomp.md"
cp dxc/LICENSE-LLVM.txt "$stage/tools/licenses/DXC.txt"

kit=$stage/tools/build
# This project's sources, as in git (and new files not ignored).
mkdir -p "$kit/source"
(cd "$root" && git ls-files -z | xargs -0 cp -P --parents -t "$kit/source")
# The SDK, its libraries replaced by links to the release's own.
cp -a sdk "$kit/sdk"
for f in "$kit"/sdk/lib/*.so*; do
  rm "$f"
  ln -s "../../../../$(basename "$f")" "$f"
done
mkdir -p "$kit/ffmpeg"
cp -R app-build/ffmpeg/include app-build/ffmpeg/lib "$kit/ffmpeg/"
rm -rf "$kit/ffmpeg/lib/pkgconfig"
mkdir -p "$kit/vulkan"
cp -R rexglue-sdk/thirdparty/Vulkan-Headers/include "$kit/vulkan/"
cp rexglue-sdk/thirdparty/Vulkan-Headers/LICENSE.md "$kit/vulkan/" 2>/dev/null || true
cp "$here/toolchain-linux.cmake" "$kit/toolchain.cmake"

# clang and lld, with the libraries they need besides glibc and the C++ runtime.
mkdir -p "$kit/llvm/bin" "$kit/llvm/lib/clang"
cp "$(readlink -f $llvm/bin/clang)" "$kit/llvm/bin/clang-20"
ln -s clang-20 "$kit/llvm/bin/clang"
ln -s clang-20 "$kit/llvm/bin/clang++"
cp "$(readlink -f $llvm/bin/lld)" "$kit/llvm/bin/lld"
ln -s lld "$kit/llvm/bin/ld.lld"
resource=$(clang-20 -print-resource-dir)
mkdir -p "$kit/llvm/lib/clang/$(basename "$resource")"
cp -R "$resource/include" "$kit/llvm/lib/clang/$(basename "$resource")/"
for binary in "$kit/llvm/bin/clang-20" "$kit/llvm/bin/lld"; do
  ldd "$binary" | awk '$2 == "=>" {print $1, $3}' | while read -r soname path; do
    case $soname in
      libc.so*|libm.so*|libdl.so*|librt.so*|libpthread.so*|ld-linux*|libstdc++.so*|libgcc_s.so*) ;;
      *) [ -e "$kit/llvm/lib/$soname" ] || cp "$(readlink -f "$path")" "$kit/llvm/lib/$soname" ;;
    esac
  done
  patchelf --set-rpath '$ORIGIN/../lib' "$binary"
done
cp /usr/share/doc/clang-20/copyright "$kit/llvm/LICENSE-clang.txt" 2>/dev/null || true
cp /usr/share/doc/lld-20/copyright "$kit/llvm/LICENSE-lld.txt" 2>/dev/null || true

# The sysroot: Ubuntu 22.04's packages, unpacked (X11 and Wayland for their headers only: the
# native renderer makes its Vulkan surface from the window SDL gives it).
rm -rf debs
mkdir debs
(cd debs && apt-get download libc6 libc6-dev libcrypt1 libcrypt-dev linux-libc-dev libgcc-s1 \
   libgcc-13-dev libstdc++-13-dev libx11-dev x11proto-dev libwayland-dev >/dev/null)
for deb in debs/*.deb; do dpkg-deb -x "$deb" "$kit/sysroot"; done
(cd debs && for deb in *.deb; do dpkg-deb -f "$deb" Package Version Source | paste -sd' '; done) \
  > "$kit/sysroot/PACKAGES.txt"
rm -rf "$kit/sysroot/usr/share/man" "$kit/sysroot/usr/share/lintian" "$kit/sysroot/usr/share/locale" \
       "$kit/sysroot/usr/share/i18n" "$kit/sysroot/usr/lib/x86_64-linux-gnu/gconv" "$kit/sysroot/usr/bin" \
       "$kit/sysroot/usr/sbin" "$kit/sysroot/sbin" "$kit/sysroot/usr/libexec" "$kit/sysroot/etc"
# The packages' absolute links (/lib64/ld-linux-x86-64.so.2 -> /lib/...) would lead to the player's
# own glibc: make them relative, inside the sysroot.
find "$kit/sysroot" -type l -lname '/*' | while read -r link; do
  ln -sfn "$(realpath -m --relative-to="$(dirname "$link")" "$kit/sysroot$(readlink "$link")")" "$link"
done
# GCC's links to the runtime libraries of the packages it was not unpacked with (libstdc++.so.6 and
# so on: the C++ library is linked statically).
find -L "$kit/sysroot" -type l -delete
[ -f "$kit/sysroot/$gcc_dir/crtbegin.o" ] || { echo "The sysroot has no GCC 13" >&2; exit 1; }

# CMake and Ninja.
fetch "$CMAKE_BASE_URL/cmake-$CMAKE_VERSION-SHA-256.txt" cmake-sha256.txt
fetch "$CMAKE_BASE_URL/cmake-$CMAKE_VERSION-linux-x86_64.tar.gz" cmake-linux.tar.gz \
  "$(awk -v f="cmake-$CMAKE_VERSION-linux-x86_64.tar.gz" '$2 == f {print $1}' cmake-sha256.txt)"
mkdir -p "$kit/cmake"
tar -xzf cmake-linux.tar.gz -C "$kit/cmake" --strip-components=1
rm -rf "$kit/cmake/man" "$kit/cmake/share/aclocal" "$kit/cmake/share/bash-completion" \
       "$kit/cmake/share/emacs" "$kit/cmake/share/vim" "$kit/cmake/bin/ccmake" "$kit/cmake/bin/cmake-gui" \
       "$kit/cmake/bin/cpack" "$kit/cmake/bin/ctest"
find "$kit/cmake/doc" -mindepth 2 ! -name 'Copyright.txt' -delete 2>/dev/null || true
fetch "$NINJA_BASE_URL/ninja-linux.zip" ninja-linux.zip
mkdir -p "$kit/ninja"
unzip -q -o ninja-linux.zip -d "$kit/ninja"
echo "Ninja $(basename "$NINJA_BASE_URL"): Apache License 2.0, https://github.com/ninja-build/ninja" \
  > "$kit/ninja/LICENSE.txt"
"$kit/cmake/bin/cmake" --version | head -n 1
"$kit/ninja/ninja" --version
"$kit/llvm/bin/clang" --version | head -n 1
echo "::endgroup::"

echo "::group::Nothing of the game"
sh "$here/check_no_game_data.sh" "$stage"
# Every link stays inside the release, whatever folder it is unpacked to.
abs=$(find "$stage" -type l -lname '/*')
[ -z "$abs" ] || { echo "Links to absolute paths:" >&2; echo "$abs" >&2; exit 1; }
broken=$(find -L "$stage" -type l)
[ -z "$broken" ] || { echo "Broken links:" >&2; echo "$broken" >&2; exit 1; }
echo "::endgroup::"

echo "::group::Packing"
XZ_OPT=${XZ_OPT:--T0} tar -C "$work/dist" -cJf "$work/dist/$name.tar.xz" "$name"
appdir=$work/AppDir
rm -rf "$appdir"
cp -a "$stage" "$appdir"
cat > "$appdir/AppRun" <<'EOF'
#!/bin/sh
# The AppImage starts spectralforce3; RecompLauncher unpacks it and starts this from the folder.
here=$(dirname "$(readlink -f "$0")")
exec "$here/spectralforce3" "$@"
EOF
chmod +x "$appdir/AppRun"
cat > "$appdir/sf3-recomp.desktop" <<'EOF'
[Desktop Entry]
Type=Application
Name=Spectral Force 3 Recomp
Comment=Spectral Force 3, built from your own disc
Exec=spectralforce3
Icon=sf3-recomp
Categories=Game;
Terminal=false
EOF
cp "$root/branding/icon-256.png" "$appdir/sf3-recomp.png"
ln -s sf3-recomp.png "$appdir/.DirIcon"
fetch "$APPIMAGETOOL_URL" appimagetool
chmod +x appimagetool
APPIMAGE_EXTRACT_AND_RUN=1 ARCH=x86_64 ./appimagetool --no-appstream "$appdir" "$work/dist/$name.AppImage" >/dev/null
rm -rf "$appdir"
echo "::endgroup::"
ls -la "$work/dist"
