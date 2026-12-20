# Cross-compiles for Windows x64 from Linux with llvm-mingw (github.com/mstorsjo/llvm-mingw, UCRT):
# clang, lld, mingw-w64 and libc++, all freely redistributable, so nothing from Microsoft is
# needed. LLVM_MINGW names its folder (default ~/xbox-recomp/llvm-mingw).
set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR AMD64)
if (NOT LLVM_MINGW)
  if (DEFINED ENV{LLVM_MINGW})
    set(LLVM_MINGW "$ENV{LLVM_MINGW}")
  else ()
    set(LLVM_MINGW "$ENV{HOME}/xbox-recomp/llvm-mingw")
  endif ()
endif ()
set(LLVM_MINGW "${LLVM_MINGW}" CACHE PATH "The llvm-mingw toolchain folder")
set(_triple x86_64-w64-mingw32)
set(CMAKE_C_COMPILER "${LLVM_MINGW}/bin/${_triple}-clang")
set(CMAKE_CXX_COMPILER "${LLVM_MINGW}/bin/${_triple}-clang++")
set(CMAKE_RC_COMPILER "${LLVM_MINGW}/bin/${_triple}-windres")
set(CMAKE_AR "${LLVM_MINGW}/bin/llvm-ar")
set(CMAKE_RANLIB "${LLVM_MINGW}/bin/llvm-ranlib")
set(CMAKE_FIND_ROOT_PATH "${LLVM_MINGW}/${_triple}")
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
# Packages also from CMAKE_PREFIX_PATH as given: the SDK built for MinGW lives outside the sysroot.
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE BOTH)
# ReXGlue's recompiled code uses __try/__except (rex/ppc/seh.h), which clang accepts on MinGW
# with -fms-extensions.
#
# libc++ and libunwind are linked statically into each program and DLL, so nothing of the
# toolchain has to ship. It is also what ReXGlue's allocator needs: every module replaces
# operator new and delete with ReXGlue's (rexglue_host_alloc_stub.cpp), which hands each block to
# the one allocator in rexbase. A shared libc++.dll would keep its own operator new for what it
# allocates inside (a std::string it grows, say), and ReXGlue's delete would then free a block it
# never made. The C runtime is the UCRT that every Windows 10 and 11 has.
set(CMAKE_C_FLAGS_INIT "-fms-extensions -gcodeview")
set(CMAKE_CXX_FLAGS_INIT "-fms-extensions -gcodeview")
# Debug information as PDBs next to each program and DLL (-gcodeview above), as an MSVC build has,
# so crash reports name functions.
set(_sf3_mingw_link "-Wl,--pdb= -static-libstdc++ -static-libgcc")
set(CMAKE_EXE_LINKER_FLAGS_INIT "${_sf3_mingw_link}")
set(CMAKE_SHARED_LINKER_FLAGS_INIT "${_sf3_mingw_link}")
set(CMAKE_MODULE_LINKER_FLAGS_INIT "${_sf3_mingw_link}")
