#!/usr/bin/env bash
# Diff every function of a source file on its own, in parallel (a wrong size in one
# does not disturb the others). Details of each go to build/alldiff/MOD/NAME.
# A function that calls a struct-returning one defined earlier in the file is listed even
# when it matches (WDOPT cast_effect); cmatch.py on the whole file has the last word.
#   tools/alldiff.sh MODULE SRC.c [function...]
cd "$(dirname "$0")/.."
mod=$1; src=$2; shift 2
out=build/alldiff/$mod; mkdir -p "$out"
[ $# -gt 0 ] || set -- $(awk -v m="$mod" '$1 == m && $2 ~ /^CS/ {print $3}' names.txt)
names=()
for f in "$@"; do grep -qE "^([a-z]+ )*\*?$f\(" "$src" && names+=("$f"); done
printf '%s\n' "${names[@]}" | xargs -P "${JOBS:-6}" -I{} sh -c "tools/onediff.sh $mod $src {} 400 > $out/{} 2>&1"
bad=0
for f in "${names[@]}"; do
	grep -q ': MATCH' "$out/$f" && continue
	bad=$((bad + 1)); echo "$f: $(grep -cE '^   (mine|game)' "$out/$f") lines in $out/$f"
done
echo "== ${#names[@]} functions, $bad to look at"
