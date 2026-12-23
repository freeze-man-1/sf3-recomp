# Traced copies of recompiled functions, for checking native rewrites that call other game
# functions (tools/refgen.py, src/hooks/sf3_battleui_check.h). Like the rest of generated/, the
# copies are made from the game's code, so they are never in git. Only the check modes
# (SF3_NATIVE_<AREA>=check) use them; without Python the file is not made and those checks run
# the native code alone (each source tests for it with __has_include).
#
#   sf3_add_refs(<retail common target> <output name> <sites header>...)

find_package(Python3 COMPONENTS Interpreter)

function (sf3_add_refs common_target out_name)
  if (NOT Python3_Interpreter_FOUND)
    return()
  endif ()
  set(gen "${CMAKE_CURRENT_SOURCE_DIR}/generated/retail")
  set(out "${gen}/${out_name}")
  set(args)
  set(deps)
  foreach (s ${ARGN})
    list(APPEND args --sites "${CMAKE_CURRENT_SOURCE_DIR}/${s}")
    list(APPEND deps "${CMAKE_CURRENT_SOURCE_DIR}/${s}")
  endforeach ()
  add_custom_command(
    OUTPUT "${out}"
    COMMAND Python3::Interpreter -I "${CMAKE_CURRENT_SOURCE_DIR}/tools/refgen.py" --gen "${gen}" ${args} --out "${out}"
    DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/tools/refgen.py" "${gen}/codegen.build.stamp" ${deps}
    COMMENT "Traced copies of the originals for the check (tools/refgen.py): ${out_name}"
    VERBATIM)
  set_source_files_properties("${out}" PROPERTIES HEADER_FILE_ONLY ON GENERATED ON)
  target_sources(${common_target} PRIVATE "${out}")
endfunction ()
