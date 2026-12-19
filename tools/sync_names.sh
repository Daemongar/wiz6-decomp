#!/usr/bin/env bash
# Synchronize names between names.txt and every program in ghidra/Wiz6.gpr:
#   1. export the names you set in Ghidra (all programs)
#   2. three-way merge with names.txt (tools/names_merge.py); names.txt is rewritten
#   3. apply the merged names to every program (root names go into all 12)
# Close the project in the Ghidra GUI first.
set -euo pipefail
cd "$(dirname "$0")/.."
GHIDRA="${GHIDRA:-$HOME/.local/ghidra_12.1.4_PUBLIC}"
PROJ="$PWD/ghidra"
WORK="$PWD/build/ghidra/names"
LOG="$PWD/build/ghidra/logs"

if ls "$PROJ"/Wiz6.lock* >/dev/null 2>&1; then
  echo "The Ghidra project is open (ghidra/Wiz6.lock exists); close it in Ghidra first." >&2
  exit 1
fi
rm -rf "$WORK"; mkdir -p "$WORK/export" "$WORK/apply" "$LOG"

headless() {  # log-name, analyzeHeadless args...
  local log="$LOG/$1.log"; shift
  "$GHIDRA/support/analyzeHeadless" "$PROJ" Wiz6 -process -noanalysis \
    -scriptPath "$PWD/tools/ghidra" "$@" > "$log" 2>&1 \
    || { echo "Ghidra failed, see $log"; tail -15 "$log"; exit 1; }
}

echo "== exporting names from Ghidra"
headless names_export -readOnly -postScript WizNamesExport.java "$WORK/export"

echo "== merging with names.txt"
python3 -I tools/names_merge.py "$WORK/export" "$WORK/apply"

echo "== applying names to Ghidra"
headless names_apply -postScript WizNamesApply.java "$WORK/apply"
grep -h -E 'WizNamesApply [A-Z]+: ' "$LOG/names_apply.log" \
  | sed 's/^.*\(WizNamesApply\)/  \1/;s/ *(GhidraScript) *$//' \
  | grep -v ': 0 set, 0 removed, 0 errors' || true
mv "$PROJ/.names_base.json.new" "$PROJ/.names_base.json"
echo "== done"
