# sf3 - ReXGlue Recompiled Project
#
# The SDK package provides rexglue_project and the rexglue_setup_* functions.

cmake_minimum_required(VERSION 3.25)
project(sf3 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if (REXSDK_DIR)
  add_subdirectory("${REXSDK_DIR}" rexglue-sdk)
else ()
  find_package(rexglue 0.14.0 REQUIRED CONFIG)
endif ()
# Two game builds, each recompiled into its own executable from the same host sources:
#   sf3         the devkit disc's default.xex (2008-04-08), sf3_manifest.toml -> generated/default
#   sf3_retail  the retail disc's default.xex (2008-06-22), sf3_retail_manifest.toml -> generated/retail
# The retail one compiles with SF3_RETAIL, which picks its generated headers and hook addresses.

# Host sources. src/main.cpp stays on the executable.
set(SF3_HOST_SOURCES src/hooks/sf3_hooks.cpp src/hooks/sf3_bgm.cpp src/hooks/sf3_imports.cpp src/hooks/sf3_crt.cpp src/hooks/sf3_xmp.cpp src/hooks/sf3_d3dx_codec.cpp src/hooks/sf3_xapi.cpp src/hooks/sf3_heap.cpp src/hooks/sf3_sound.cpp src/hooks/sf3_sfx.cpp src/hooks/sf3_xaudio.cpp src/hooks/sf3_movie.cpp src/hooks/sf3_present.cpp src/hooks/sf3_render.cpp src/hooks/sf3_d3dcount.cpp src/hooks/sf3_crt_runtime.cpp src/hooks/sf3_tables.cpp src/hooks/sf3_rules.cpp src/hooks/sf3_units.cpp src/hooks/sf3_skillplay.cpp src/hooks/sf3_battlemap.cpp src/hooks/sf3_movegrid.cpp src/hooks/sf3_battleai.cpp src/hooks/sf3_teststate.cpp src/hooks/sf3_stageobj.cpp src/hooks/sf3_engine.cpp src/hooks/sf3_leaf.cpp src/sf3_launcher.cpp src/sf3_saves.cpp src/native/sf3_native_gpu.cpp src/native/sf3_native_textures.cpp src/native/sf3_native_draws.cpp src/native/sf3_native_d3d.cpp src/native/sf3_native_driver.cpp
                     third_party/imgui_vulkan/imgui_impl_vulkan.cpp
                     src/sf3_menu.cpp src/sf3_disc.cpp)

# The movie decoder (src/hooks/sf3_movie.cpp) uses FFmpeg, built from source by default.
include(cmake/sf3_ffmpeg.cmake)

# The native renderer's shaders, from the game's effect files (target sf3_shaders, if present).
include(cmake/sf3_shaders.cmake)

# The game's short functions as C++, translated after the code generator (sf3_add_leaf).
include(cmake/sf3_leaf.cmake)

# The native renderer (src/native) loads Vulkan at run time and needs only its headers: the
# system's, else the copy in the ReXGlue SDK's source tree. A cross build (Windows from Linux) takes
# only that copy: the system's folder would put Linux headers in the way.
if (CMAKE_CROSSCOMPILING)
  find_path(SF3_VULKAN_INCLUDE vulkan/vulkan.h NO_DEFAULT_PATH NO_CMAKE_FIND_ROOT_PATH
    PATHS "$ENV{HOME}/xbox-recomp/rexglue-sdk/thirdparty/Vulkan-Headers/include")
else ()
  find_path(SF3_VULKAN_INCLUDE vulkan/vulkan.h
    HINTS "$ENV{HOME}/xbox-recomp/rexglue-sdk/thirdparty/Vulkan-Headers/include")
endif ()
if (NOT SF3_VULKAN_INCLUDE)
  message(FATAL_ERROR "Vulkan headers not found: install libvulkan-dev or set SF3_VULKAN_INCLUDE")
endif ()

# rexglue_project is a macro that sets the "current project" the setup calls below use, so each
# build is set up completely before the next rexglue_project.
macro (sf3_add_build exe manifest_name output_dir)
  rexglue_project(${manifest_name} OUTPUT_DIR ${output_dir})
  # OBJECT and never STATIC, an archive drops the REX_EXPORT symbols.
  add_library(${exe}_common OBJECT ${SF3_HOST_SOURCES})
  rexglue_setup_host_library(${exe}_common)
  # The BGM player (src/hooks/sf3_bgm.cpp) plays the XMP songs through SDL3.
  target_link_libraries(${exe}_common PRIVATE SDL3::SDL3-shared sf3_ffmpeg)
  # The native renderer's textures use the SDK's Xenos texture layouts (rex::xenos, static).
  target_link_libraries(${exe}_common PRIVATE rex::xenos)
  target_include_directories(${exe}_common PRIVATE ${SF3_VULKAN_INCLUDE}
                             ${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui_vulkan)
  # ImGui's Vulkan backend loads its functions through ImGui_ImplVulkan_LoadFunctions.
  target_compile_definitions(${exe}_common PRIVATE IMGUI_IMPL_VULKAN_NO_PROTOTYPES)
  if (TARGET sf3_ffmpeg_build)
    add_dependencies(${exe}_common sf3_ffmpeg_build)
  endif ()
  if (WIN32)
    add_executable(${exe} WIN32 src/main.cpp)
  else ()
    add_executable(${exe} src/main.cpp)
  endif ()
  rexglue_setup_target(${exe})
  target_link_libraries(${exe} PRIVATE ${exe}_common)
  if (WIN32 AND MINGW)
    # Reproducible programs: a Windows release builds the game on the player's PC and checks that
    # it is byte-identical to ours (tools/make_build_kit_windows.py). So no link time in the
    # headers, and the program names its PDB without our folder. lld still takes the PDB's GUID
    # from a hash of the PDB, which holds the folders it was built in: tools/windows/pe_stamp.py
    # replaces it with one from the program's own bytes, as spectralforce3.exe --prepare does.
    target_link_options(${exe} PRIVATE -Wl,--no-insert-timestamp "-Wl,-Xlink=-pdbaltpath:%_PDB%")
    find_package(Python3 REQUIRED COMPONENTS Interpreter)
    add_custom_command(TARGET ${exe} POST_BUILD
      COMMAND Python3::Interpreter -I ${CMAKE_CURRENT_SOURCE_DIR}/tools/windows/pe_stamp.py
              $<TARGET_FILE:${exe}>
      VERBATIM)
  endif ()
  foreach (_t ${exe}_common ${exe})
    target_compile_definitions(${_t} PRIVATE ${ARGN})
  endforeach ()
endmacro ()

sf3_add_build(sf3 sf3 generated/default)
sf3_add_build(sf3_retail sf3_retail generated/retail SF3_RETAIL=1)
sf3_add_shaders(sf3_retail)  # the native renderer is retail-only
sf3_add_leaf(sf3_retail_common)  # so are the native short functions

# spectralforce3: the program a release ships. It builds sf3_retail (or sf3) and the shaders from
# the player's own disc with the build kit a release carries (tools/package_release.sh,
# tools/package_windows.sh), then starts it. It reads the disc with ReXGlue's filesystem module,
# loaded from next to it, and carries the short functions' translator (tools/leafgen).
if (WIN32)
  # A GUI program, so no console window opens; RecompLauncher still reads its output. bcrypt: the
  # SHA-256 of the files it checks.
  add_executable(spectralforce3 WIN32 src/spectralforce3.cpp tools/leafgen/leafgen.cpp)
  target_link_libraries(spectralforce3 PRIVATE rex::base bcrypt)
else ()
  add_executable(spectralforce3 src/spectralforce3.cpp tools/leafgen/leafgen.cpp)
  target_link_libraries(spectralforce3 PRIVATE rex::base ${CMAKE_DL_LIBS})
  set_target_properties(spectralforce3 PROPERTIES BUILD_WITH_INSTALL_RPATH ON INSTALL_RPATH "$ORIGIN")
endif ()
add_dependencies(spectralforce3 sf3_retail)  # its runtime files (the rexglue libraries) beside it
