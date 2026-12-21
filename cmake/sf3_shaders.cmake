# The native renderer's shaders (src/native, SF3_NATIVE_GPU=1), as the target sf3_shaders.
#
# The game's 7 effect files (the retail disc's 360ResourceEN/*.obj, extracted to SF3_FX_DIR with
# tools/xiso.py) hold its 45 shaders. They are translated to HLSL by XenosRecomp's translator
# (tools/xenos, built here as an external project against a XenosRecomp checkout) and compiled to
# SPIR-V by Microsoft's DXC, into the build folder: the output is derived from game data and never
# goes into git. sf3_add_shaders copies the SPIR-V next to an executable as shaders/.
#
# When the effect files, the XenosRecomp checkout or DXC are missing, the shaders are skipped with
# a message and the rest builds as before: the native renderer then runs without them.
#
#   SF3_FX_DIR=path        the extracted effect files (default assets/retail/fx)
#   SF3_XENOS_ROOT=path    a XenosRecomp checkout (MIT; tools/xenos/sf3.patch must apply)
#   SF3_DXC_DIR=path       a DXC release with bin/dxc and lib/ (NOTES.md, "Native renderer step 3")

set(SF3_FX_DIR "${CMAKE_CURRENT_SOURCE_DIR}/assets/retail/fx" CACHE PATH
    "The retail disc's 360ResourceEN/*.obj effect files")
set(SF3_XENOS_ROOT "$ENV{HOME}/xbox-recomp/XenosRecomp" CACHE PATH "XenosRecomp checkout")
set(SF3_DXC_DIR "$ENV{HOME}/xbox-recomp/dxc/v1.10.2611" CACHE PATH "DXC release (bin/dxc, lib/)")

set(SF3_FX_NAMES Basic BasicEffect BasicOccluder BasicWorld Particle PostProcess Shadow)
set(SF3_FX_FILES "")
set(_sf3_shaders_missing "")
foreach (_n ${SF3_FX_NAMES})
  list(APPEND SF3_FX_FILES "${SF3_FX_DIR}/${_n}.obj")
  if (NOT EXISTS "${SF3_FX_DIR}/${_n}.obj")
    set(_sf3_shaders_missing "effect file ${SF3_FX_DIR}/${_n}.obj (extract it with "
        "tools/xiso.py extract <retail.iso> 360ResourceEN/${_n}.obj <that path>)")
  endif ()
endforeach ()
if (NOT EXISTS "${SF3_XENOS_ROOT}/XenosRecomp/shader_recompiler.cpp")
  set(_sf3_shaders_missing "XenosRecomp at ${SF3_XENOS_ROOT} (set SF3_XENOS_ROOT)")
endif ()
if (NOT EXISTS "${SF3_DXC_DIR}/bin/dxc")
  set(_sf3_shaders_missing "DXC at ${SF3_DXC_DIR}/bin/dxc (set SF3_DXC_DIR)")
endif ()

if (_sf3_shaders_missing)
  string(CONCAT _sf3_shaders_missing ${_sf3_shaders_missing})
  message(STATUS "sf3: native renderer shaders skipped, no ${_sf3_shaders_missing}")
  set(SF3_SHADERS OFF)
  macro (sf3_add_shaders exe)
  endmacro ()
  return()
endif ()
set(SF3_SHADERS ON)
message(STATUS "sf3: native renderer shaders from ${SF3_FX_DIR}")

# The translator: a host tool, always Debug so XenosRecomp's asserts stay on. A cross build (for
# Windows from Linux) builds it with the build machine's compiler, SF3_HOST_CXX.
include(ExternalProject)
set(SF3_HOST_CXX "clang++" CACHE STRING "The build machine's C++ compiler, for cross builds")
if (CMAKE_CROSSCOMPILING)
  set(_sf3_xenos_cxx "${SF3_HOST_CXX}")
else ()
  set(_sf3_xenos_cxx "${CMAKE_CXX_COMPILER}")
endif ()
set(_sf3_xenos_bin "${CMAKE_BINARY_DIR}/xenos_hlsl")
ExternalProject_Add(sf3_xenos_hlsl
  SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/tools/xenos"
  BINARY_DIR "${_sf3_xenos_bin}"
  CMAKE_GENERATOR Ninja
  CMAKE_ARGS -DCMAKE_BUILD_TYPE=Debug -DXENOS_ROOT=${SF3_XENOS_ROOT}
             -DCMAKE_CXX_COMPILER=${_sf3_xenos_cxx}
  INSTALL_COMMAND ""
  BUILD_ALWAYS ON  # a no-op for Ninja when nothing changed
  BUILD_BYPRODUCTS "${_sf3_xenos_bin}/xenos_hlsl")
# A Windows build also builds the translator for Windows, for a release's tools/xenos_hlsl.exe: the
# player's PC translates the shaders itself (tools/release/build_windows.sh builds its own; src/spectralforce3.cpp).
if (CMAKE_CROSSCOMPILING AND WIN32)
  ExternalProject_Add(sf3_xenos_hlsl_windows
    SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/tools/xenos"
    BINARY_DIR "${CMAKE_BINARY_DIR}/xenos_hlsl_windows"
    CMAKE_GENERATOR Ninja
    CMAKE_ARGS -DCMAKE_BUILD_TYPE=Debug -DXENOS_ROOT=${SF3_XENOS_ROOT}
               -DCMAKE_TOOLCHAIN_FILE=${CMAKE_TOOLCHAIN_FILE} -DLLVM_MINGW=${LLVM_MINGW}
    INSTALL_COMMAND ""
    BUILD_ALWAYS ON
    BUILD_BYPRODUCTS "${CMAKE_BINARY_DIR}/xenos_hlsl_windows/xenos_hlsl.exe")
endif ()

# The decoded executable (analysis/retail.pe, NOTES.md "Setup") holds D3D's and the movie player's shaders; optional.
set(SF3_SHADER_PE "${CMAKE_CURRENT_SOURCE_DIR}/analysis/retail.pe" CACHE FILEPATH
    "The decoded retail executable, for the shaders it holds (optional)")
set(_sf3_extra_shader_files "")
if (EXISTS "${SF3_SHADER_PE}")
  set(_sf3_extra_shader_files "${SF3_SHADER_PE}")
endif ()
file(GLOB _sf3_native_shaders CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/native/shaders/*.hlsl")

set(SF3_SHADER_DIR "${CMAKE_BINARY_DIR}/sf3_shaders")
add_custom_command(
  OUTPUT "${SF3_SHADER_DIR}/spv.stamp"
  COMMAND ${CMAKE_COMMAND} -E rm -rf "${SF3_SHADER_DIR}/hlsl" "${SF3_SHADER_DIR}/spv"
          "${SF3_SHADER_DIR}/spv.log"
  COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/tools/xenos/translate.sh" "${_sf3_xenos_bin}/xenos_hlsl"
          "${SF3_FX_DIR}" "${SF3_SHADER_DIR}/hlsl" ${_sf3_extra_shader_files}
  COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/tools/xenos/compile_spirv.sh" "${SF3_DXC_DIR}"
          "${SF3_SHADER_DIR}/hlsl" "${SF3_SHADER_DIR}/spv"
          "${CMAKE_CURRENT_SOURCE_DIR}/src/native/shaders"
  COMMAND ${CMAKE_COMMAND} -E touch "${SF3_SHADER_DIR}/spv.stamp"
  DEPENDS ${SF3_FX_FILES} ${_sf3_extra_shader_files} ${_sf3_native_shaders}
          "${_sf3_xenos_bin}/xenos_hlsl" sf3_xenos_hlsl
          "${CMAKE_CURRENT_SOURCE_DIR}/tools/xenos/translate.sh"
          "${CMAKE_CURRENT_SOURCE_DIR}/tools/xenos/compile_spirv.sh"
  COMMENT "Translating and compiling the game's shaders to SPIR-V"
  VERBATIM)
add_custom_target(sf3_shaders DEPENDS "${SF3_SHADER_DIR}/spv.stamp")

# Copies the SPIR-V next to exe as shaders/, on every build (45 small files; only changed ones).
macro (sf3_add_shaders exe)
  add_custom_target(${exe}_shaders ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different "${SF3_SHADER_DIR}/spv"
            "$<TARGET_FILE_DIR:${exe}>/shaders"
    DEPENDS sf3_shaders
    COMMENT "Copying the shaders next to ${exe}"
    VERBATIM)
  add_dependencies(${exe} ${exe}_shaders)
endmacro ()
