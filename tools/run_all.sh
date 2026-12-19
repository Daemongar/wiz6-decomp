#!/usr/bin/env bash
# Split the game into modules, build library references, and label library code.
set -euo pipefail
cd "$(dirname "$0")/.."
GAME="${GAME:-$HOME/Games/gog/wizardry-6-bane-of-the-cosmic-forge/HDD/wizardry}"

(cd "$GAME" && sha256sum -c --quiet "$OLDPWD/game.sha256") ||
  echo "Warning: these files aren't the version this repo matches (see README.md)" >&2
python3 -I tools/split.py "$GAME" build/split
if [ ! -f build/libref/C/REFA.EXE ] || [ "${REBUILD_REFS:-0}" = 1 ]; then
  python3 -I tools/libref.py
fi
python3 -I tools/libmatch.py
