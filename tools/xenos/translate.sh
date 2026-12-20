#!/bin/sh
# translate.sh <xenos_hlsl> <effects dir> <out dir> [<extra file>...]
# Translates every shader container in the effect files (from 360ResourceEN/) to HLSL, one
# process per shader so a failure stays with that shader, and writes <out dir>/index.tsv: each
# shader's name and the FNV-1a 64 hash of its container, which the renderer matches against the
# containers the game creates shaders from. Extra files (the decoded executable, which holds D3D's
# and the movie player's shaders) are translated too, but their failures do not fail the build.
# The output is derived from game data: keep it out of git.
set -u
export LC_ALL=C  # the same file order (index.tsv) in every locale
X=$1; IN=$2; OUT=$3; shift 3
mkdir -p "$OUT"
: > "$OUT/index.tsv"
ok=0; bad=0; extra_bad=0
run() {  # run <list file> <required: 1 or 0>
  while IFS="$(printf '\t')" read -r f off size stage hash; do
    n=$(basename "$f"); n=${n%.*}_${off}_$stage
    if timeout 20 "$X" one "$f" "$off" "$OUT/$n.hlsl" > "$OUT/$n.err" 2>&1; then
      ok=$((ok+1)); rm -f "$OUT/$n.err"
      printf '%s\t%s\n' "$n" "$hash" >> "$OUT/index.tsv"
    else
      rm -f "$OUT/$n.hlsl"
      if [ "$2" = 1 ]; then bad=$((bad+1)); echo "failed: $n (see $OUT/$n.err)"
      else extra_bad=$((extra_bad+1)); fi
    fi
  done < "$1"
}
"$X" list "$IN"/* > "$OUT/shaders.tsv" || exit 1
run "$OUT/shaders.tsv" 1
if [ $# -gt 0 ]; then
  "$X" list "$@" > "$OUT/extra.tsv" || exit 1
  run "$OUT/extra.tsv" 0
fi
echo "$ok translated, $bad failed, $extra_bad of the extra files' shaders not translated"
[ "$bad" -eq 0 ] && [ "$ok" -gt 0 ]
