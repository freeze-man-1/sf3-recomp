# The toolchain of a Windows release's build (tools/build/toolchain.cmake): spectralforce3.exe
# --prepare builds the game with it on the player's PC. Everything comes from the release: llvm-mingw
# (llvm/: clang, lld, mingw-w64 and libc++, linked into each program statically), the ReXGlue SDK
# built for it, FFmpeg and the Vulkan headers. As cmake/toolchains/llvm-mingw-x86_64.cmake, but
# running on Windows.
set(_kit "${CMAKE_CURRENT_LIST_DIR}")
set(CMAKE_C_COMPILER "${_kit}/llvm/bin/x86_64-w64-mingw32-clang.exe")
set(CMAKE_CXX_COMPILER "${_kit}/llvm/bin/x86_64-w64-mingw32-clang++.exe")
set(CMAKE_RC_COMPILER "${_kit}/llvm/bin/x86_64-w64-mingw32-windres.exe")
set(CMAKE_AR "${_kit}/llvm/bin/llvm-ar.exe" CACHE FILEPATH "")
set(CMAKE_RANLIB "${_kit}/llvm/bin/llvm-ranlib.exe" CACHE FILEPATH "")
set(CMAKE_C_FLAGS_INIT "-fms-extensions -gcodeview")
set(CMAKE_CXX_FLAGS_INIT "-fms-extensions -gcodeview")
set(_link "-Wl,--pdb= -static-libstdc++ -static-libgcc")
set(CMAKE_EXE_LINKER_FLAGS_INIT "${_link}")
set(CMAKE_SHARED_LINKER_FLAGS_INIT "${_link}")
set(CMAKE_MODULE_LINKER_FLAGS_INIT "${_link}")
set(CMAKE_PREFIX_PATH "${_kit}/sdk")
set(SF3_FFMPEG_PREFIX "${_kit}/ffmpeg" CACHE PATH "")
set(SF3_VULKAN_INCLUDE "${_kit}/vulkan/include" CACHE PATH "")
set(REXGLUE_CODEGEN_TOOL "${_kit}/sdk/bin/rexgluerd.exe" CACHE FILEPATH "")
set(SF3_PE_STAMP OFF CACHE BOOL "")  # no Python on the player's PC
set(SF3_TRACED_CHECKS OFF CACHE BOOL "")  # test code; the player does not need it
