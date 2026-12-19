#!/usr/bin/env bash
# Run DOS commands headlessly in dosbox-x with the Aztec C86 toolchain.
#
#   tools/dosrun.sh WORKDIR 'cmd1' 'cmd2' ...
#
# WORKDIR is mounted as D: (and is the current dir); the Aztec install is
# mounted as C:\AZTECC86. Output of commands should be redirected to files
# in WORKDIR, since dosbox-x has no console output here.
#
# Both are mounted through links with fixed names. The compiler reads some memory it never
# set, where DOS leaves the host path: with a path of 77 to 79 characters it compiled a loop
# in WMNPC differently. This way it always sees the same.
set -euo pipefail
AZTEC="${AZTEC:-$HOME/Games/gog/wizardry-6-bane-of-the-cosmic-forge/compilers/AztecC86}"
work="$(cd "$1" && pwd)"; shift

bat="$work/_RUN.BAT"
{
  echo '@echo off'
  echo 'set CLIB=C:\AZTECC86\LIB\'
  echo 'set INCLUDE=C:\AZTECC86\INCLUDE\'
  echo 'set PATH=C:\AZTECC86\BIN'
  echo 'd:'
  for c in "$@"; do echo "$c"; done
} | sed 's/$/\r/' > "$bat"

links="$(mktemp -d /tmp/dosrun.XXXXXX)"
trap 'rm -f "$links/c/AZTECC86" "$links/d" "$bat"; rmdir "$links/c" "$links"' EXIT
[ -d "$AZTEC" ] || { echo "no Aztec C in $AZTEC (set AZTEC)" >&2; exit 1; }
mkdir "$links/c"; ln -s "$(cd "$AZTEC" && pwd)" "$links/c/AZTECC86"
ln -s "$work" "$links/d"
cd "$links"
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy timeout "${DOSRUN_TIMEOUT:-30}" \
  dosbox-x -silent -nogui -nomenu -fastlaunch \
    -set "cpu cycles=max" -set "cpu turbo=true" \
    -c "mount c c" \
    -c "mount d d" \
    -c "d:" -c "call _RUN.BAT" -c "exit" >/dev/null 2>&1
