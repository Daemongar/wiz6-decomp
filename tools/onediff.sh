#!/usr/bin/env bash
# Show only the differing instructions of one function, aligned, even when its
# size is wrong (cmatch's own listing runs out of step after the first insertion).
#   tools/onediff.sh MODULE SRC.c FUNCTION [max lines]
cd "$(dirname "$0")/.."
src="build/one_$3.c"; out="build/one_$3.txt"; mkdir -p build
python3 -I tools/only.py "$2" "$3" "$src"
timeout 100 python3 -I tools/cmatch.py "$1" "$src" --only "$3" > "$out" 2>&1
grep "@" "$out" || head -c 600 "$out"
python3 - "$out" "${4:-60}" <<'PY'
import sys, re, difflib
mine, game = [], []
for l in open(sys.argv[1]):
    if ' | ' not in l: continue
    for s, o in zip(l[4:].rstrip('\n').split('|', 1), (mine, game)):
        if re.match('[0-9a-f]{4} ', s.strip()): o.append(s.strip())
key = lambda s: re.sub(r'^(j\w+) .*', r'\1', s[5:])		# jump targets shift
n = 0
for t, i, j, k, l in difflib.SequenceMatcher(None, [*map(key, mine)], [*map(key, game)], False).get_opcodes():
    # literals live at f000+ in the compiled copy; cmatch compares their text
    if t == 'equal' or j - i == l - k and all(re.search(r'\$0xf[0-7][0-9a-f]{2},', x) for x in mine[i:j]): continue
    print(t)
    for s in mine[i:j]: print('   mine', s)
    for s in game[k:l]: print('   game', s)
    n += j - i + l - k
    if n > int(sys.argv[2]): break
PY
