#!/usr/bin/env bash
# Build the Ghidra project ghidra/Wiz6.gpr: one program per module
# (WROOT and each overlay, the overlay programs including the root code), with
# segments, DS context, labels and library prototypes applied, plus a reference
# decompilation in build/ghidra/decomp/.
#
#   tools/ghidra_import.sh [MODULE ...]      (default: all)
#
# Close the project in the Ghidra GUI before running this. Modules already in the
# project are skipped, because re-importing discards your annotations; set FORCE=1
# to re-import them anyway.
set -euo pipefail
cd "$(dirname "$0")/.."
GHIDRA="${GHIDRA:-$HOME/.local/ghidra_12.1.4_PUBLIC}"
IN="$PWD/build/ghidra/input"
PROJ="$PWD/ghidra"
DONE="$PROJ/.imported"
OUT="$PWD/build/ghidra/decomp"
LOG="$PWD/build/ghidra/logs"

python3 -I tools/ghidra_prep.py >/dev/null
mkdir -p "$PROJ" "$OUT" "$LOG" "$DONE"

mods=("$@")
if [ ${#mods[@]} -eq 0 ]; then
  mods=($(cd "$IN" && ls | grep -v '\.' ))
fi

for m in "${mods[@]}"; do
  if [ -e "$DONE/$m" ] && [ "${FORCE:-0}" != 1 ]; then
    echo "== $m: already in project, skipped (FORCE=1 to re-import and lose edits)"
    continue
  fi
  echo "== $m"
  "$GHIDRA/support/analyzeHeadless" "$PROJ" Wiz6 \
    -import "$IN/$m" -overwrite \
    -processor "x86:LE:16:Real Mode" -cspec default \
    -loader BinaryLoader -loader-baseAddr 0x10000 \
    -scriptPath "$PWD/tools/ghidra" \
    -preScript WizSetup.java "$IN" \
    -postScript WizPost.java "$PWD/tools/ghidra/aztec_lib.h" "$OUT" \
    > "$LOG/$m.log" 2>&1 || { echo "  failed, see $LOG/$m.log"; tail -20 "$LOG/$m.log"; exit 1; }
  touch "$DONE/$m"
  grep -h -E 'WizSetup [A-Z]|WizPost [A-Z]' "$LOG/$m.log" | sed 's/^.*\(Wiz[SP]\)/  \1/;s/ *(GhidraScript) *$//'
done

# put the names from names.txt (and any made in Ghidra) into the new programs
if grep -q '^[A-Z]' names.txt 2>/dev/null; then
  tools/sync_names.sh
fi
