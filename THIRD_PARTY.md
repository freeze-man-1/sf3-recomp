# Third-party software

## FFmpeg

The native movie decoder (`src/hooks/sf3_movie.cpp`) uses FFmpeg's libavformat, libavcodec and
libavutil. By default the build downloads the FFmpeg 8.0.1 release
(https://ffmpeg.org/releases/ffmpeg-8.0.1.tar.xz, SHA-256
`05ee0b03119b45c0bdb4df654b96802e909e0a752f72e4fe3794f487229e5a41`, signed by the FFmpeg release
signing key FCF9 86EA 15E6 E293 A564 4F10 B432 2F04 D676 58D8), configures it with only the ASF
demuxer and the Windows Media decoders (`cmake/sf3_ffmpeg.cmake`), and links it statically.

FFmpeg is licensed under the GNU Lesser General Public License, version 2.1 or later; this
configuration enables no GPL or nonfree parts (its configure reports "LGPL version 2.1 or
later"). FFmpeg's source and license are at https://ffmpeg.org/ and in the downloaded tarball
(`COPYING.LGPLv2.1`, `LICENSE.md`). Everything needed to relink the game against another build of
FFmpeg is in this repository: set `SF3_FFMPEG_TARBALL` to another source tarball, or
`SF3_SYSTEM_FFMPEG=ON` to use the system's shared libraries.

## Noto fonts

The launcher and the in-game menu draw their text with Noto Serif Display Bold (titles) and Noto Sans Regular
and Bold (`third_party/fonts/*.ttf`), compiled into the game's programs by `cmake/sf3_fonts.cmake`. They are the
unmodified files of the Noto project (Copyright 2010, 2012-2020 Google Inc. and Google LLC), as Debian and Ubuntu
ship them in `fonts-noto-core` 20201225, and are licensed under the SIL Open Font License, Version 1.1, with no
Reserved Font Name (`third_party/fonts/OFL.txt`). The menus' frame, toggles and button glyphs are drawn with Dear
ImGui's primitives by our own code; no art or font of the game is used.

## Dear ImGui Vulkan backend

`third_party/imgui_vulkan/imgui_impl_vulkan.cpp` and `.h` are Dear ImGui's Vulkan renderer
backend, version 1.92.5 (the version of the ImGui in the ReXGlue SDK v0.14.0, copied from its
`thirdparty/imgui/backends`). Changed, each change marked `SF3:`: the backend keeps its state in a
static pointer instead of the current ImGui context's IO and touches no ImGui context, because it
draws ReXGlue's private context from another thread. The native renderer (`src/native/sf3_native_gpu.cpp`) uses
it to draw ReXGlue's ImGui overlays. Dear ImGui is Copyright (c) 2014-2025 Omar Cornut, under the
MIT License (`third_party/imgui_vulkan/LICENSE.txt`).

## Windows builds: llvm-mingw

The Windows build (`cmake/toolchains/llvm-mingw-x86_64.cmake`, `tools/release/build_windows.sh`) is
compiled with llvm-mingw (https://github.com/mstorsjo/llvm-mingw). LLVM's libc++, libc++abi and
libunwind (Apache License 2.0 with LLVM Exceptions) and the mingw-w64 runtime (public domain and
permissive licences, `COPYING.MinGW-w64-runtime.txt`) are linked statically into its programs; the
zip carries their licences in `licenses/`, and llvm-mingw itself in `tools/build/llvm` (the
player's PC builds the game with it). `tools/windows/rexglue-sdk-0.14.0-mingw.patch` changes
the ReXGlue SDK (BSD 3-Clause) so it builds with MinGW.

