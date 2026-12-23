# The toolchain of a Linux release's build (tools/build/toolchain.cmake): spectralforce3 --prepare
# builds the game with it on the player's PC. Everything comes from the release: clang and lld
# (llvm/), the C and C++ headers and libraries of Ubuntu 22.04 with GCC 13's C++ library
# (sysroot/), the ReXGlue SDK, FFmpeg and the Vulkan headers. The C++ library is linked into each
# program statically, so the game runs on any Linux with glibc 2.35 or newer.
set(_kit "${CMAKE_CURRENT_LIST_DIR}")
set(CMAKE_C_COMPILER "${_kit}/llvm/bin/clang")
set(CMAKE_CXX_COMPILER "${_kit}/llvm/bin/clang++")
set(CMAKE_SYSROOT "${_kit}/sysroot")
set(_gcc "${_kit}/sysroot/usr/lib/gcc/x86_64-linux-gnu/13")
set(CMAKE_C_FLAGS_INIT "--gcc-install-dir=${_gcc}")
set(CMAKE_CXX_FLAGS_INIT "--gcc-install-dir=${_gcc}")
set(_link "-fuse-ld=lld --gcc-install-dir=${_gcc} -static-libstdc++ -static-libgcc")
set(CMAKE_EXE_LINKER_FLAGS_INIT "${_link}")
set(CMAKE_SHARED_LINKER_FLAGS_INIT "${_link}")
set(CMAKE_MODULE_LINKER_FLAGS_INIT "${_link}")
set(CMAKE_PREFIX_PATH "${_kit}/sdk")
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE BOTH)
set(SF3_FFMPEG_PREFIX "${_kit}/ffmpeg" CACHE PATH "")
set(SF3_VULKAN_INCLUDE "${_kit}/vulkan/include" CACHE PATH "")
set(SF3_REXGLUE_TOOL "${_kit}/sdk/bin/rexglue" CACHE FILEPATH "")
set(SF3_TRACED_CHECKS OFF CACHE BOOL "")  # test code; the player does not need it
