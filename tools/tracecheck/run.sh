#!/bin/bash
# Checks native functions against the recompiled originals on made-up data, without the game.
#
#   tools/tracecheck/run.sh ai|plan|actions|effects|all [tracecheck's options, function names]
#
# Needs analysis/retail.pe, generated/retail and the ReXGlue SDK's headers (SDK=..., default
# ~/xbox-recomp/rexglue-bin/linux-amd64). Builds in out/tracecheck/<group>.
set -eu
cd "$(dirname "$0")/../.."
group=${1:?ai, plan, actions, effects or all}; shift
SDK=${SDK:-$HOME/xbox-recomp/rexglue-bin/linux-amd64}
CXX=${CXX:-clang++-20}
out=out/tracecheck/$group
mkdir -p "$out"
if [ "$group" = all ]; then
  sites=sites/retail/battlecombat_sites.h; sources="ai plan actions effects"
else
  sites=sites/retail/battlecombat_${group}_sites.h; sources=$group
fi
python3 tools/tracegen.py --sites "$group" --out "$out/sf3_trace_orig.inc"
flags="-std=gnu++23 -O2 -g1 -msse4.1 -mcmodel=medium -ffp-contract=off -Wall -Wno-unused-function -Wno-unused-variable
  -Wno-unused-label -DSF3_RETAIL=1 -DSF3_TRACE_OFFLINE=1 -DREX_PHYSICAL_OFFSET_IN_CODE=0 -DNDEBUG
  -DSF3_COMBAT_SITES=\"$sites\" -I$out -Isrc -Igenerated/retail -isystem $SDK/include -isystem $SDK/include/tracy"
[ -d /usr/lib/gcc/x86_64-linux-gnu/13 ] && flags="$flags --gcc-install-dir=/usr/lib/gcc/x86_64-linux-gnu/13"
objects=""
compile() {  # source, object: when the source or what it includes is newer
  local dep="$2.d"
  if [ ! -e "$2" ] || [ ! -e "$dep" ] ||
     [ -n "$(sed -e 's/^[^:]*://' -e 's/\\$//' "$dep" | tr ' ' '\n' | grep -v '^$' | while read -r f; do [ "$f" -nt "$2" ] && echo y; done | head -1)" ]; then
    echo "compiling $1"
    $CXX $flags -MMD -MF "$dep" -c "$1" -o "$2"
  fi
  objects="$objects $2"
}
for s in $sources; do compile "src/hooks/sf3_battlecombat_$s.cpp" "$out/$s.o"; done
compile src/hooks/sf3_battlecombat.cpp "$out/list.o"
compile src/hooks/sf3_trace.cpp "$out/trace.o"
compile tools/tracecheck/tracecheck.cpp "$out/main.o"
compile tools/tracecheck/planning.cpp "$out/planning.o"
# The game's functions are never called here, but each needs an address of its own.
{
  echo '#include <cstdlib>'
  nm -u $objects | grep -oE '\b(sub_[0-9A-F]{8}|__imp__\w+)$' | sort -u |
    awk '{printf "extern \"C\" void %s() { static volatile int n = %d; (void)n; std::abort(); }\n", $1, NR}'
} > "$out/stubs.cpp.new"
cmp -s "$out/stubs.cpp.new" "$out/stubs.cpp" || cp "$out/stubs.cpp.new" "$out/stubs.cpp"
compile "$out/stubs.cpp" "$out/stubs.o"
if [ -n "$(find $objects -newer "$out/tracecheck" 2>/dev/null)" ] || [ ! -e "$out/tracecheck" ]; then  # so two runs can go side by side
  $CXX --gcc-install-dir=/usr/lib/gcc/x86_64-linux-gnu/13 -mcmodel=medium $objects -o "$out/tracecheck"
fi
# A native loop on made-up data can run away and fill the PC's memory: each process gets at most
# 1.5 GB, and is the first to go when memory runs out.
ulimit -v 1500000
echo 1000 > /proc/self/oom_score_adj 2>/dev/null || true
steps=""
[ "$group" = plan ] && steps="--steps 150000"  # one function that fills tables of thousands of entries
exec "$out/tracecheck" $steps "$@"
