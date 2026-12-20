#!/bin/sh
# Launch Spectral Force 3 (the launcher opens first; pick the devkit disc or the retail ISO there).
# SF3_DISC=<folder or .iso> forces a game folder for this run, over the launcher's choice.
# Keys: Enter/X = Start, Space/; = A, Backspace/' = B, L = X, P = Y, WASD = left stick,
#       Shift+arrows = d-pad, Tab/Z = Back, 1/3 = LB/RB, Q/E = LT/RT
cd "$(dirname "$0")"
if [ -n "$SF3_DISC" ]; then
  exec ./out/build/linux-amd64/Debug/sf3 --title.game_root="$SF3_DISC" "$@"
fi
exec ./out/build/linux-amd64/Debug/sf3 "$@"
