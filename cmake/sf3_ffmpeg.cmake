# FFmpeg for the native movie decoder (src/hooks/sf3_movie.cpp), as the target sf3_ffmpeg.
#
# By default a trimmed FFmpeg is built from a pinned source release and linked statically, so
# nothing has to be installed: only the ASF demuxer and the Windows Media decoders the movies use
# (WMV1/2/3, VC-1, WMA Pro, WMA v2) are compiled, without programs, devices, filters or scalers.
# The tarball is checked against its SHA-256 (the release's GPG signature was verified once when
# it was pinned). FFmpeg is LGPL 2.1 or later; see THIRD_PARTY.md.
#
#   SF3_SYSTEM_FFMPEG=ON     use the system's libavformat/libavcodec/libavutil (pkg-config)
#   SF3_FFMPEG_TARBALL=path  build from a local copy of the tarball instead of downloading it

option(SF3_SYSTEM_FFMPEG "Use the system's FFmpeg instead of building the bundled one" OFF)
set(SF3_FFMPEG_TARBALL "" CACHE FILEPATH "Local ffmpeg-8.0.1.tar.xz to build instead of downloading")
set(SF3_FFMPEG_PREFIX "" CACHE PATH "An FFmpeg this file built before (include/, lib/*.a): a release's")

add_library(sf3_ffmpeg INTERFACE)

# Built before, as the release's GitHub build does for the player's PC (tools/release).
if (SF3_FFMPEG_PREFIX)
  if (NOT EXISTS "${SF3_FFMPEG_PREFIX}/lib/libavformat.a")
    message(FATAL_ERROR "No FFmpeg in SF3_FFMPEG_PREFIX=${SF3_FFMPEG_PREFIX}")
  endif ()
  find_package(Threads REQUIRED)
  set(_sf3_prev "")
  foreach (_lib avutil avcodec avformat)
    add_library(sf3_ffmpeg_${_lib} STATIC IMPORTED GLOBAL)
    set_target_properties(sf3_ffmpeg_${_lib} PROPERTIES
      IMPORTED_LOCATION "${SF3_FFMPEG_PREFIX}/lib/lib${_lib}.a"
      INTERFACE_INCLUDE_DIRECTORIES "${SF3_FFMPEG_PREFIX}/include"
      INTERFACE_LINK_LIBRARIES "${_sf3_prev}")
    set(_sf3_prev sf3_ffmpeg_${_lib})
  endforeach ()
  if (WIN32)
    set_property(TARGET sf3_ffmpeg_avutil PROPERTY INTERFACE_LINK_LIBRARIES bcrypt)
  else ()
    set_property(TARGET sf3_ffmpeg_avutil PROPERTY INTERFACE_LINK_LIBRARIES Threads::Threads m)
  endif ()
  target_link_libraries(sf3_ffmpeg INTERFACE sf3_ffmpeg_avformat)
  return()
endif ()

if (SF3_SYSTEM_FFMPEG)
  find_package(PkgConfig REQUIRED)
  pkg_check_modules(SF3_FFMPEG_PC REQUIRED IMPORTED_TARGET libavformat libavcodec libavutil)
  target_link_libraries(sf3_ffmpeg INTERFACE PkgConfig::SF3_FFMPEG_PC)
  return()
endif ()

# Configuring FFmpeg needs a POSIX shell: a build on Linux for Windows (llvm-mingw,
# cmake/toolchains) has one, a build on Windows does not.
if (CMAKE_HOST_WIN32)
  message(FATAL_ERROR "The bundled FFmpeg needs a POSIX shell to configure; set SF3_SYSTEM_FFMPEG=ON "
                      "and provide FFmpeg (for example from vcpkg) on Windows.")
endif ()

include(ExternalProject)
include(ProcessorCount)
find_package(Threads REQUIRED)

set(_sf3_ffmpeg_version 8.0.1)
set(_sf3_ffmpeg_sha256 05ee0b03119b45c0bdb4df654b96802e909e0a752f72e4fe3794f487229e5a41)
if (SF3_FFMPEG_TARBALL)
  set(_sf3_ffmpeg_url "${SF3_FFMPEG_TARBALL}")
else ()
  set(_sf3_ffmpeg_url "https://ffmpeg.org/releases/ffmpeg-${_sf3_ffmpeg_version}.tar.xz")
endif ()

set(_sf3_ffmpeg_prefix "${CMAKE_BINARY_DIR}/ffmpeg")
file(MAKE_DIRECTORY "${_sf3_ffmpeg_prefix}/include")

# x86 assembly needs nasm; without it FFmpeg's C code is used (slower, still fast enough).
find_program(SF3_NASM nasm)
if (SF3_NASM)
  set(_sf3_ffmpeg_asm "")
else ()
  set(_sf3_ffmpeg_asm --disable-x86asm)
endif ()

# For Windows, cross-compiled with the same MinGW toolchain as the rest.
set(_sf3_ffmpeg_cross "")
if (WIN32)
  get_filename_component(_sf3_llvm_bin "${CMAKE_C_COMPILER}" DIRECTORY)
  set(_sf3_ffmpeg_cross --enable-cross-compile --target-os=mingw32 --arch=x86_64
      --ar=${CMAKE_AR} --ranlib=${CMAKE_RANLIB} --nm=${_sf3_llvm_bin}/llvm-nm
      --strip=${_sf3_llvm_bin}/llvm-strip --windres=${CMAKE_RC_COMPILER})
endif ()

ProcessorCount(_sf3_jobs)
if (_sf3_jobs EQUAL 0)
  set(_sf3_jobs 4)
endif ()

set(_sf3_ffmpeg_libs avformat avcodec avutil)
set(_sf3_ffmpeg_byproducts "")
foreach (_lib ${_sf3_ffmpeg_libs})
  list(APPEND _sf3_ffmpeg_byproducts "${_sf3_ffmpeg_prefix}/lib/lib${_lib}.a")
endforeach ()

ExternalProject_Add(sf3_ffmpeg_build
  URL "${_sf3_ffmpeg_url}"
  URL_HASH SHA256=${_sf3_ffmpeg_sha256}
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE
  PREFIX "${CMAKE_BINARY_DIR}/ffmpeg-build"
  INSTALL_DIR "${_sf3_ffmpeg_prefix}"
  CONFIGURE_COMMAND <SOURCE_DIR>/configure
    --prefix=<INSTALL_DIR>
    --cc=${CMAKE_C_COMPILER}
    ${_sf3_ffmpeg_cross}
    --enable-static --disable-shared --enable-pic
    --disable-programs --disable-doc --disable-network --disable-autodetect
    --disable-avdevice --disable-avfilter --disable-swscale --disable-swresample
    --disable-everything
    --enable-demuxer=asf
    --enable-decoder=wmv1,wmv2,wmv3,vc1,wmapro,wmav2
    ${_sf3_ffmpeg_asm}
  BUILD_COMMAND make -j${_sf3_jobs}
  INSTALL_COMMAND make install
  BUILD_BYPRODUCTS ${_sf3_ffmpeg_byproducts}
  LOG_CONFIGURE TRUE
  LOG_BUILD TRUE
  LOG_INSTALL TRUE
  LOG_OUTPUT_ON_FAILURE TRUE)

# The archives in link order (avformat needs avcodec, which needs avutil).
foreach (_lib ${_sf3_ffmpeg_libs})
  add_library(sf3_ffmpeg_${_lib} STATIC IMPORTED GLOBAL)
  set_target_properties(sf3_ffmpeg_${_lib} PROPERTIES
    IMPORTED_LOCATION "${_sf3_ffmpeg_prefix}/lib/lib${_lib}.a"
    INTERFACE_INCLUDE_DIRECTORIES "${_sf3_ffmpeg_prefix}/include")
  add_dependencies(sf3_ffmpeg_${_lib} sf3_ffmpeg_build)
endforeach ()
set_property(TARGET sf3_ffmpeg_avformat PROPERTY INTERFACE_LINK_LIBRARIES sf3_ffmpeg_avcodec)
set_property(TARGET sf3_ffmpeg_avcodec PROPERTY INTERFACE_LINK_LIBRARIES sf3_ffmpeg_avutil)
if (WIN32)
  # Its random seed reads BCryptGenRandom.
  set_property(TARGET sf3_ffmpeg_avutil PROPERTY INTERFACE_LINK_LIBRARIES bcrypt)
else ()
  set_property(TARGET sf3_ffmpeg_avutil PROPERTY INTERFACE_LINK_LIBRARIES Threads::Threads m)
endif ()

target_link_libraries(sf3_ffmpeg INTERFACE sf3_ffmpeg_avformat)
add_dependencies(sf3_ffmpeg sf3_ffmpeg_build)
