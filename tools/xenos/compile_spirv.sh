#!/bin/sh
# compile_spirv.sh <dxc dir> <hlsl dir> <out dir> [<native shader dir>]
# Compiles the HLSL from translate.sh, and the renderer's own shaders (src/native/shaders, named
# native_*), to SPIR-V with Microsoft's DXC (the release's bin/ and lib/),
# with the flags XenosRecomp uses for SPIR-V (dxc_compiler.cpp), minus UNLEASHED_RECOMP. DXC
# runs the SPIR-V validator on its output. Its messages (warnings, errors) go to <out dir>.log/.
set -u
export LC_ALL=C  # the same file order (index.tsv) in every locale
DXC=$1; IN=$2; OUT=$3; NATIVE=${4:-}
LOG=$OUT.log
mkdir -p "$OUT" "$LOG"
ok=0; bad=0
for f in "$IN"/*.hlsl ${NATIVE:+"$NATIVE"/*.hlsl}; do
  n=$(basename "$f" .hlsl)
  case $n in
    *_vs) target="-T vs_6_0 -fvk-invert-y" ;;
    *) target="-T ps_6_0" ;;
  esac
  if LD_LIBRARY_PATH="$DXC/lib" "$DXC/bin/dxc" $target -HV 2021 -all-resources-bound -spirv \
      -fvk-use-dx-layout -Qstrip_debug -Fo "$OUT/$n.spv" "$f" > "$LOG/$n.log" 2>&1; then
    ok=$((ok+1)); [ -s "$LOG/$n.log" ] || rm -f "$LOG/$n.log"
  else
    bad=$((bad+1)); echo "failed: $n (see $LOG/$n.log)"
  fi
done
cp "$IN/index.tsv" "$OUT/index.tsv" 2>/dev/null
echo "$ok compiled, $bad failed"
[ "$bad" -eq 0 ] && [ "$ok" -gt 0 ]
