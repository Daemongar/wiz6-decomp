#!/usr/bin/env bash
# Run DOS commands headlessly in dosbox-x with the Aztec C86 toolchain.
#
#   tools/dosrun.sh WORKDIR 'cmd1' 'cmd2' ...
#
# WORKDIR is mounted as D: (and is the current dir); the Aztec install is
# mounted as C:\AZTECC86. Output of commands should be redirected to files
# in WORKDIR, since dosbox-x has no console output here.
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

SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy timeout "${DOSRUN_TIMEOUT:-120}" \
  dosbox-x -silent -nogui -nomenu -fastlaunch \
    -set "cpu cycles=max" -set "cpu turbo=true" \
    -c "mount c \"$(dirname "$AZTEC")\"" \
    -c "mount d \"$work\"" \
    -c "d:" -c "call _RUN.BAT" -c "exit" >/dev/null 2>&1
rm -f "$bat"
