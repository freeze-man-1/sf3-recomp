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
# The SDK installs its code generator only from a Release build; a release's SDK, built as
# RelWithDebInfo only (tools/release), names its own here.
set(SF3_REXGLUE_TOOL "" CACHE FILEPATH "The SDK's code generator, when its install has none")
if (SF3_REXGLUE_TOOL AND TARGET rex::rexglue)
  # rexglueConfig.cmake maps every configuration to Release for it.
  set_target_properties(rex::rexglue PROPERTIES IMPORTED_LOCATION "${SF3_REXGLUE_TOOL}"
    IMPORTED_LOCATION_RELEASE "${SF3_REXGLUE_TOOL}")
endif ()
# Two game builds, each recompiled into its own executable from the same host sources:
#   sf3         the devkit disc's default.xex (2008-04-08), sf3_manifest.toml -> generated/default
#   sf3_retail  the retail disc's default.xex (2008-06-22), sf3_retail_manifest.toml -> generated/retail
# The retail one compiles with SF3_RETAIL, which picks its generated headers and hook addresses.

# A release's GitHub build makes everything but the game: SF3_LAUNCHER_ONLY builds only
# spectralforce3 (and FFmpeg), without the game's programs, which need the player's disc.
option(SF3_LAUNCHER_ONLY "Build only spectralforce3, for a release (tools/release)" OFF)
# The release's version, for spectralforce3 (a build of an older release is built again).
set(SF3_VERSION "dev" CACHE STRING "The release's version")
# Our own Windows builds are reproducible (tools/windows/pe_stamp.py, with Python); a player's
# build, which has no Python, leaves the PDB's GUID as lld writes it.
option(SF3_PE_STAMP "Set the PDB GUID of Windows programs from their bytes (needs Python)" ON)
option(SF3_TRACED_CHECKS "Build the traced originals the check modes compare with (needs Python)" ON)

# Host sources. src/main.cpp stays on the executable.
set(SF3_HOST_SOURCES src/hooks/sf3_hooks.cpp src/hooks/sf3_bgm.cpp src/hooks/sf3_imports.cpp src/hooks/sf3_crt.cpp src/hooks/sf3_xmp.cpp src/hooks/sf3_d3dx_codec.cpp src/hooks/sf3_xapi.cpp src/hooks/sf3_heap.cpp src/hooks/sf3_sound.cpp src/hooks/sf3_sfx.cpp src/hooks/sf3_xaudio.cpp src/hooks/sf3_movie.cpp src/hooks/sf3_present.cpp src/hooks/sf3_render.cpp src/hooks/sf3_d3dcount.cpp src/hooks/sf3_crt_runtime.cpp src/hooks/sf3_tables.cpp src/hooks/sf3_rules.cpp src/hooks/sf3_units.cpp src/hooks/sf3_skillplay.cpp src/hooks/sf3_battlemap.cpp src/hooks/sf3_movegrid.cpp src/hooks/sf3_battlemove.cpp src/hooks/sf3_battleqol.cpp src/hooks/sf3_scenes.cpp src/hooks/sf3_battleai.cpp src/hooks/sf3_teststate.cpp src/hooks/sf3_stageobj.cpp src/hooks/sf3_engine.cpp src/hooks/sf3_appdata.cpp src/hooks/sf3_worldmap.cpp src/hooks/sf3_trace.cpp src/hooks/sf3_battlecombat.cpp src/hooks/sf3_battlecombat_ai.cpp src/hooks/sf3_battlecombat_plan.cpp src/hooks/sf3_battlecombat_actions.cpp src/hooks/sf3_battlecombat_effects.cpp src/hooks/sf3_battleui.cpp src/hooks/sf3_battleui_stage.cpp src/hooks/sf3_battleui_boards.cpp src/hooks/sf3_battleui_menus.cpp src/hooks/sf3_battleui_numbers.cpp src/hooks/sf3_leaf.cpp src/hooks/sf3_journal.cpp src/hooks/sf3_screens.cpp src/sf3_launcher.cpp src/sf3_saves.cpp src/sf3_achievements.cpp src/native/sf3_native_gpu.cpp src/native/sf3_native_textures.cpp src/native/sf3_native_draws.cpp src/native/sf3_native_d3d.cpp src/native/sf3_native_driver.cpp
                     third_party/imgui_vulkan/imgui_impl_vulkan.cpp
                     src/sf3_menu.cpp src/sf3_disc.cpp src/sf3_pad.cpp src/sf3_ui.cpp
                     src/sf3_settings_view.cpp)

# The menus' fonts, compiled in (src/sf3_ui.cpp).
include(cmake/sf3_fonts.cmake)

# The movie decoder (src/hooks/sf3_movie.cpp) uses FFmpeg, built from source by default.
include(cmake/sf3_ffmpeg.cmake)

# The native renderer's shaders, from the game's effect files (target sf3_shaders, if present).
include(cmake/sf3_shaders.cmake)

# The game's short functions as C++, translated after the code generator (sf3_add_leaf).
include(cmake/sf3_leaf.cmake)
# Traced copies of the originals, for the checks of native code that calls others (sf3_add_refs).
include(cmake/sf3_refgen.cmake)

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
                             ${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui_vulkan ${SF3_FONTS_DIR})
  # ImGui's Vulkan backend loads its functions through ImGui_ImplVulkan_LoadFunctions.
  target_compile_definitions(${exe}_common PRIVATE IMGUI_IMPL_VULKAN_NO_PROTOTYPES)
  # The launcher's About tab names the release.
  set_property(SOURCE src/sf3_settings_view.cpp APPEND PROPERTY COMPILE_DEFINITIONS SF3_VERSION="${SF3_VERSION}")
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
  if (WIN32 AND MINGW AND SF3_PE_STAMP)
    # Reproducible programs: two builds of the same sources make the same files. So no link time in the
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

# The programs to set up: a player's build (spectralforce3 --prepare) sets up only the one it has
# the XEX for, since each one's code generator runs when the build files are made again.
set(SF3_PROGRAMS "sf3;sf3_retail" CACHE STRING "The game's programs to build: sf3, sf3_retail")
if (NOT SF3_LAUNCHER_ONLY AND "sf3" IN_LIST SF3_PROGRAMS)
  sf3_add_build(sf3 sf3 generated/default)
endif ()
if (NOT SF3_LAUNCHER_ONLY AND "sf3_retail" IN_LIST SF3_PROGRAMS)
  sf3_add_build(sf3_retail sf3_retail generated/retail SF3_RETAIL=1)
  sf3_add_shaders(sf3_retail)  # the native renderer is retail-only
  sf3_add_leaf(sf3_retail_common)  # so are the native short functions
  if (SF3_TRACED_CHECKS)
    sf3_add_refs(sf3_retail_common sf3_battleui_ref.inc
      src/sites/retail/battleui_stage_sites.h src/sites/retail/battleui_boards_sites.h
      src/sites/retail/battleui_menus_sites.h src/sites/retail/battleui_numbers_sites.h)
  endif ()
endif ()

# spectralforce3: the program a release ships. It builds sf3_retail (or sf3) and the shaders from
# the player's own disc with what a release carries in tools/build (this project's sources,
# ReXGlue, clang, CMake and Ninja: tools/release), then starts it. It reads the disc with
# ReXGlue's filesystem module, loaded from next to it.
if (WIN32)
  # A GUI program, so no console window opens; RecompLauncher still reads its output.
  add_executable(spectralforce3 WIN32 src/spectralforce3.cpp)
  target_link_libraries(spectralforce3 PRIVATE rex::base)
else ()
  add_executable(spectralforce3 src/spectralforce3.cpp)
  target_link_libraries(spectralforce3 PRIVATE rex::base ${CMAKE_DL_LIBS})
  set_target_properties(spectralforce3 PROPERTIES BUILD_WITH_INSTALL_RPATH ON INSTALL_RPATH "$ORIGIN")
endif ()
target_compile_definitions(spectralforce3 PRIVATE SF3_VERSION="${SF3_VERSION}")
if (TARGET sf3_retail)
  add_dependencies(spectralforce3 sf3_retail)  # its runtime files (the rexglue libraries) beside it
endif ()
