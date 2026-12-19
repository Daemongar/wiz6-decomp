#!/usr/bin/env bash
# Match every src/<MODULE>/*.c, and WROOT's assembly, against the game and summarize. Without
# arguments it also builds the whole program with the graphics drivers (build.py) and compares
# the files.
#   tools/check_all.sh [MODULE ...]      JOBS=n files at a time (default 6)
cd "$(dirname "$0")/.."
mods=("$@"); [ ${#mods[@]} -eq 0 ] && mods=($(ls src | grep -vx DRV))
tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
build=0; [ $# -eq 0 ] && { build=1; python3 -I tools/build.py > "$tmp/build" 2>&1 & buildpid=$!; }
asm=0; asmrc=0; [[ " ${mods[*]} " == *" WROOT "* ]] && asm=1
[ $asm = 1 ] && { python3 -I tools/asmmatch.py > "$tmp/asm" 2>&1 & asmpid=$!; }
files=(); for m in "${mods[@]}"; do for f in src/$m/*.c; do	# tables.c and vars.c have no code: build.py checks them
  [[ -e "$f" && "$f" != */tables.c && "$f" != */vars.c ]] && files+=("$f"); done; done
one() {		# $1 = result dir, $2 = source file
  local o="$1/$(echo "$2" | tr / _)" m
  m=$(basename "$(dirname "$2")")
  python3 -I tools/cmatch.py "$m" "$2" > "$o" 2>&1; echo $? > "$o.rc"
}
export -f one
printf '%s\0' "${files[@]}" | xargs -0 -P "${JOBS:-6}" -I{} bash -c 'one "$0" "$1"' "$tmp" {}
[ $asm = 1 ] && { wait $asmpid; asmrc=$?; }
fail=0; npatch=0; nmatch=0; ndiff=0; bytes=0
for f in "${files[@]}"; do
  o="$tmp/$(echo "$f" | tr / _)"; rc=$(cat "$o.rc" 2>/dev/null || echo 99)
  grep -E '^[^ ].*: (MATCH|DIFF)' "$o" | sed "s|^|$f: |"
  [ "$rc" -ne 0 ] && ! grep -q ': DIFF' "$o" && { echo "$f: ERROR"; sed 's/^/    /' "$o" | head -5; }
  nmatch=$((nmatch + $(grep -c ': MATCH' "$o")))
  ndiff=$((ndiff + $(grep -c ': DIFF' "$o")))
  npatch=$((npatch + $(sed -nE 's/.*: MATCH, ([0-9]+) bytes hand.*/\1/p' "$o" | awk '{s+=$1} END {print s+0}')))
  bytes=$((bytes + $(grep ': MATCH' "$o" | sed -E 's/.*\(([0-9]+) bytes\): MATCH.*/\1/' | awk '{s+=$1} END {print s+0}')))
  [ "$rc" -ne 0 ] && fail=1
done
if [ $asm = 1 ]; then
  sed 's|^\([^ ]\)|src/WROOT/asm: \1|' "$tmp/asm"
  [ $asmrc -ne 0 ] && fail=1
  echo "== assembly: $(grep -c ': MATCH' "$tmp/asm") files match ($(sed -nE 's/.*\(([0-9]+) bytes\): MATCH.*/\1/p' "$tmp/asm" | awk '{s+=$1} END {print s+0}') bytes), $(grep -c ': DIFF' "$tmp/asm") differ$([ $asmrc -ne 0 ] && echo ' -- FAILED')"
fi
echo "== $nmatch functions match ($bytes bytes, $npatch of them hand-patched in the game), $ndiff differ"
if [ $build = 1 ]; then
  wait $buildpid || fail=1
  grep -v "== build" "$tmp/build" | sed "s|^|build: |"
  grep "== build" "$tmp/build" || echo "== build: FAILED"
fi
exit $fail
