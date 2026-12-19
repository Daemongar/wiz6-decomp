#!/usr/bin/env bash
# Match every src/<MODULE>/*.c against the game and summarize.
#   tools/check_all.sh [MODULE ...]
cd "$(dirname "$0")/.."
mods=("$@"); [ ${#mods[@]} -eq 0 ] && mods=($(ls src))
fail=0; nmatch=0; ndiff=0; bytes=0
for m in "${mods[@]}"; do
  for f in src/$m/*.c; do
    [ -e "$f" ] || continue
    out=$(python3 -I tools/cmatch.py "$m" "$f" 2>&1); rc=$?
    echo "$out" | grep -E '^[^ ].*: (MATCH|DIFF)' | sed "s|^|$f: |"
    [ $rc -ne 0 ] && ! echo "$out" | grep -q ': DIFF' && { echo "$f: ERROR"; echo "$out" | sed 's/^/    /' | head -5; }
    nmatch=$((nmatch + $(echo "$out" | grep -c ': MATCH$')))
    ndiff=$((ndiff + $(echo "$out" | grep -c ': DIFF')))
    bytes=$((bytes + $(echo "$out" | grep ': MATCH$' | sed -E 's/.*\(([0-9]+) bytes\).*/\1/' | paste -sd+ | bc 2>/dev/null || echo 0)))
    [ $rc -ne 0 ] && fail=1
  done
done
echo "== $nmatch functions match ($bytes bytes), $ndiff differ"
exit $fail
