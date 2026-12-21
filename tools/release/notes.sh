#!/bin/sh
# notes.sh <version>: the release notes, from CHANGELOG.md's section for the version.
set -eu
v=$1
cd "$(dirname "$0")/../.."
echo "## What's new in $v"
echo
# Links to the repository's files work on the release page only as full links.
awk -v v="## $v" '$0 == v {on=1; next} on && /^## / {exit} on' CHANGELOG.md |
  sed -E 's#\]\(([A-Za-z0-9_./-]+\.md)\)#](https://github.com/freeze-man-1/sf3-recomp/blob/main/\1)#g'
cat <<EOT

Earlier changes: [CHANGELOG.md](https://github.com/freeze-man-1/sf3-recomp/blob/main/CHANGELOG.md)

Nothing of the game is included: you need your own copy of Spectral Force 3 [North America] (AT-2003, 415407D3) for Xbox 360, as a disc image
(.iso) or a folder. In RecompLauncher, add the game and run Easy Setup; by hand, unpack the release and run
\`spectralforce3 --prepare --game=<your .iso or folder>\` once (about 10 minutes), then start \`spectralforce3\`. See
the README.

- \`SF3Recomp-$v-Windows-x64.zip\`: Windows 10 or 11, x64, a Vulkan driver.
- \`SF3Recomp-$v-Linux-x64.tar.xz\` or \`.AppImage\`: Linux x86-64 with glibc 2.35 or newer (Ubuntu 22.04 or newer), a
  Vulkan driver.

SF3-Recomp is an unofficial, fan-made project. It is not affiliated with, endorsed by or sponsored by Idea Factory or
Atlus. Spectral Force is a trademark of its owner and is used here only to say which game this works with.
EOT
