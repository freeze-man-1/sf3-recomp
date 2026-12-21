#!/bin/sh
# check_no_game_data.sh <folder> | --git <repository>
#
# Fails when the folder (a release before it is packed) or the repository's files hold anything of
# the game: its executables and disc images, the code and shaders made from them (generated/, the
# short functions, SPIR-V), the decoded image, or the analysis files made from its strings.
set -eu
if [ "${1:-}" = --git ]; then
  list=$(git -C "$2" ls-files)
else
  list=$(cd "$1" && find . -type f | sed 's|^\./||')
fi
bad=$(printf '%s\n' "$list" | grep -iE \
  '(\.xex|\.xexp|\.iso|\.xiso|\.pe|\.spv|\.xbe)$|(^|/)(default|sf3|sf3_retail)(\.exe)?$|(^|/)generated/|sf3_leaf_gen\.inc$|_recomp\.[0-9]+\.cpp$|(^|/)analysis/|(^|/)assets/|(^|/)game/|functions_strings|360ResourceEN' \
  | grep -vE '(^|/)tools/build/source/src/' || true)
if [ -n "$bad" ]; then
  echo "Files of the game:" >&2
  printf '%s\n' "$bad" | head -n 20 >&2
  exit 1
fi
echo "Nothing of the game in ${2:-$1}."
