#!/usr/bin/env bash
# Play the game built from src/ in dosbox-x.
#   tools/play.sh
# Builds it, then runs it in its own copy of the game folder, build/play, so the original is
# never touched. Saved games stay in build/play from one time to the next. Nothing in there
# may be published: most of it is the game's own data.
set -euo pipefail
cd "$(dirname "$0")/.."
GAME="${GAME:-$HOME/Games/gog/wizardry-6-bane-of-the-cosmic-forge/HDD/wizardry}"
play=build/play/wizardry
python3 -I tools/build.py --play --keep
[ -d "$play" ] || { mkdir -p build/play; cp -r "$GAME" "$play.new"; mv "$play.new" "$play"; }
cp build/game-play/*.EXE build/game-play/*.OVR build/game-play/*.DRV "$play/"
[ "${1:-}" = --no-run ] && exit 0
exec dosbox-x -fastlaunch -set "sdl output=opengl" -set "render aspect=true" \
  -c "mount c \"$PWD/build/play\"" -c "c:" -c "cd wizardry" -c "wroot.exe" -c "exit"
