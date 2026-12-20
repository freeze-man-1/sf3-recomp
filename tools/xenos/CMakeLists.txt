# xenos_hlsl: XenosRecomp's shader translator without DXC, for step 3 of the native renderer.
# Builds against a XenosRecomp checkout (MIT): cmake -S tools/xenos -B <dir> -DXENOS_ROOT=<checkout>
cmake_minimum_required(VERSION 3.20)
project(xenos_hlsl CXX)
set(CMAKE_CXX_STANDARD 20)
set(XENOS_ROOT "$ENV{HOME}/xbox-recomp/XenosRecomp" CACHE PATH "XenosRecomp checkout")
add_subdirectory(${XENOS_ROOT}/thirdparty/fmt fmt EXCLUDE_FROM_ALL)
# The translator gets SF3's changes (sf3.patch: vertex input locations, 1D textures) on a copy,
# so the XenosRecomp checkout stays as fetched.
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
  ${CMAKE_CURRENT_SOURCE_DIR}/sf3.patch ${XENOS_ROOT}/XenosRecomp/shader_recompiler.cpp)
set(SF3_XENOS_SRC ${CMAKE_CURRENT_BINARY_DIR}/xenos_src)
file(REMOVE_RECURSE ${SF3_XENOS_SRC})
file(COPY ${XENOS_ROOT}/XenosRecomp/shader_recompiler.cpp DESTINATION ${SF3_XENOS_SRC})
execute_process(COMMAND patch -p1 -i ${CMAKE_CURRENT_SOURCE_DIR}/sf3.patch
  WORKING_DIRECTORY ${SF3_XENOS_SRC} RESULT_VARIABLE SF3_PATCH_RESULT)
if(NOT SF3_PATCH_RESULT EQUAL 0)
  message(FATAL_ERROR "sf3.patch does not apply to ${XENOS_ROOT}")
endif()
add_executable(xenos_hlsl main.cpp ${SF3_XENOS_SRC}/shader_recompiler.cpp)
# Our pch.h comes first so XenosRecomp's (Windows and DXC headers) is not used.
target_include_directories(xenos_hlsl BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${XENOS_ROOT}/XenosRecomp)
target_precompile_headers(xenos_hlsl PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/pch.h)
target_link_libraries(xenos_hlsl PRIVATE fmt::fmt)
target_compile_definitions(xenos_hlsl PRIVATE XENOS_ROOT_DIR="${XENOS_ROOT}")
if(WIN32)
  # A Windows build (a release's tools/xenos_hlsl.exe) reads its arguments as UTF-16. llvm-mingw's
  # libc++ does not bring in <cstdlib> by itself, which XenosRecomp's fmt uses (malloc, free).
  target_link_libraries(xenos_hlsl PRIVATE shell32)
  target_compile_options(fmt PRIVATE -include cstdlib)
endif()
