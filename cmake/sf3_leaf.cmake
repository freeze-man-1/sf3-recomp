# The game's short functions as C++ (src/hooks/sf3_leaf.cpp, retail only): tools/leafgen
# translates them from the decoded retail executable after the code generator ran, into
# generated/retail/sf3_leaf_gen.inc. Like the rest of generated/, the file is made from the game's
# code, so it is never in git and never in a release: a release's build kit runs the same
# translator on the player's PC (spectralforce3 --leafgen, src/spectralforce3.cpp).
#
#   sf3_add_leaf(<retail common target>)

# The decoded retail executable (NOTES.md, "Setup"). Without it the retail build has no native
# short functions (all of them run recompiled) and is not the program a release builds.
set(SF3_RETAIL_PE "${CMAKE_CURRENT_SOURCE_DIR}/analysis/retail.pe" CACHE FILEPATH
    "The decoded retail default.xex, for the native short functions (tools/leafgen)")

# The translator runs on the build machine: in a cross build it is built with SF3_HOST_CXX.
if (CMAKE_CROSSCOMPILING)
  include(ExternalProject)
  set(SF3_HOST_CXX "clang++" CACHE STRING "The build machine's C++ compiler, for cross builds")
  set(_sf3_leafgen_bin "${CMAKE_BINARY_DIR}/sf3_leafgen")
  ExternalProject_Add(sf3_leafgen_host
    SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/tools/leafgen"
    BINARY_DIR "${_sf3_leafgen_bin}"
    CMAKE_GENERATOR Ninja
    CMAKE_ARGS -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=${SF3_HOST_CXX}
    INSTALL_COMMAND ""
    BUILD_ALWAYS ON  # a no-op for Ninja when nothing changed
    BUILD_BYPRODUCTS "${_sf3_leafgen_bin}/sf3_leafgen")
  set(_sf3_leafgen "${_sf3_leafgen_bin}/sf3_leafgen")
  set(_sf3_leafgen_dep sf3_leafgen_host)
else ()
  add_executable(sf3_leafgen tools/leafgen/leafgen.cpp tools/leafgen/main.cpp)
  set(_sf3_leafgen "$<TARGET_FILE:sf3_leafgen>")
  set(_sf3_leafgen_dep sf3_leafgen)
endif ()

function (sf3_add_leaf common_target)
  set(gen "${CMAKE_CURRENT_SOURCE_DIR}/generated/retail")
  set(inc "${gen}/sf3_leaf_gen.inc")
  if (EXISTS "${SF3_RETAIL_PE}")
    # What it reads besides the executable: the generated code (after the code generator), our
    # labels, and src/ (functions our own code replaces stay as they are).
    file(GLOB_RECURSE _sources CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.*")
    add_custom_command(
      OUTPUT "${inc}"
      COMMAND "${_sf3_leafgen}" --root "${CMAKE_CURRENT_SOURCE_DIR}" --pe "${SF3_RETAIL_PE}" --out "${inc}"
      DEPENDS ${_sf3_leafgen_dep} "${gen}/codegen.build.stamp" "${SF3_RETAIL_PE}"
              "${CMAKE_CURRENT_SOURCE_DIR}/labels/retail_native.tsv"
              "${CMAKE_CURRENT_SOURCE_DIR}/labels/retail_labels.tsv" ${_sources}
      COMMENT "Translating the game's short functions (tools/leafgen)"
      VERBATIM)
  else ()
    message(WARNING "sf3: no ${SF3_RETAIL_PE}: the retail build's short functions all run "
                    "recompiled, and it is not the program a release builds (NOTES.md, \"Setup\")")
    add_custom_command(
      OUTPUT "${inc}"
      COMMAND "${CMAKE_COMMAND}" -E touch "${inc}"  # empty: no native short functions
      VERBATIM)
  endif ()
  set_source_files_properties("${inc}" PROPERTIES HEADER_FILE_ONLY ON GENERATED ON)
  target_sources(${common_target} PRIVATE "${inc}")
endfunction ()
