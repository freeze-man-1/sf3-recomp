#!/bin/sh
# build_game.sh <variant> <default.xex> <output program> <work folder>
#
# Builds one of the game's programs (variant retail: sf3_retail, devkit: sf3) from a default.xex,
# with the build kit this script is in (tools/build, made by tools/make_build_kit.py): ReXGlue's
# code generator writes the C++ for the XEX, the kit's clang compiles it as our build does
# (<variant>.sh holds our build's commands), and it is linked with our own code, compiled.
# SF3_PE names the decoded executable (retail: the short functions are translated from it).
# LIBDIR names the folder with the release's libraries (librex*.so, libSDL3), JOBS the compiles at
# once (default: the processors). Prints "progress <0..1> <text>" lines for spectralforce3.
set -eu
export LC_ALL=C
VARIANT=$1 XEX=$2 OUT=$3 WORK=$4
# Absolute paths: the compiles run in the work folder's copy of our build folder.
abs() { case $1 in /*) echo "$1" ;; *) echo "$PWD/$1" ;; esac; }
XEX=$(abs "$XEX") OUT=$(abs "$OUT") WORK=$(abs "$WORK")
KIT=$(cd "$(dirname "$0")" && pwd)
LIBDIR=$(abs "${LIBDIR:?the folder with the release libraries}")
JOBS=${JOBS:-$(nproc 2>/dev/null || echo 2)}
PROJ=$WORK/project
CXX=$KIT/llvm/bin/clang++
SYSROOT=$KIT/sysroot
export KIT WORK PROJ LIBDIR CXX SYSROOT VARIANT
# clang and lld find the LLVM libraries the kit carries; nothing else of the system is changed.
export LD_LIBRARY_PATH="$KIT/llvm/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
. "$KIT/$VARIANT.sh"

rm -rf "$WORK"
mkdir -p "$PROJ/$SF3_BUILD"
cp -R "$KIT/project/." "$PROJ/"
mkdir -p "$PROJ/$(dirname "$SF3_XEX")"
cp "$XEX" "$PROJ/$SF3_XEX"

echo "progress 0.05 Generating the code of $SF3_EXE"
(cd "$PROJ" && "$KIT/rexglue/bin/rexglue" --log-level warn codegen "$SF3_MANIFEST")

# Our build's commands, run in the same layout: $PROJ is the repository, $PROJ/$SF3_BUILD its
# binary dir.
cd "$PROJ/$SF3_BUILD"
echo "progress 0.09 Translating the short functions of $SF3_EXE"
# The short functions (retail): translated and compiled alongside the generated files.
( sf3_leaf ) & leaf_pid=$!
echo "progress 0.10 Compiling $SF3_EXE"
sf3_pch

total=$(echo $SF3_SOURCES | wc -w)
export total
# One compile per file, JOBS at once; each prints the share done when it finishes.
echo $SF3_SOURCES | tr ' ' '\n' | xargs -P "$JOBS" -I{} sh -c '
  . "$KIT/$VARIANT.sh"
  sf3_compile "$1" || { echo "failed: $1"; exit 255; }
  done=$(ls "$SF3_OBJ_DIR" | grep -c "\.o$")
  awk -v d="$done" -v t="$total" "BEGIN { printf \"progress %.2f Compiling (%d of %d)\\n\", 0.10 + 0.80 * d / t, d, t }"
' _ {}

wait "$leaf_pid" || { echo "failed: the short functions"; exit 1; }

echo "progress 0.92 Linking $SF3_EXE"
mkdir -p "$(dirname "$OUT")"
sf3_link "$OUT"
