#!/usr/bin/env python3
"""only.py SRC.c NAME OUT.c: copy SRC keeping its declarations but only the
function NAME, so `cmatch.py MOD OUT.c --only NAME` can check one function
from the middle of a file."""
import re, sys

src, name, out = sys.argv[1:4]
text = open(src, encoding="latin1").read()
start = re.compile(r"^(?:[A-Za-z_][\w \t]*\*?\s*\n)?([A-Za-z_]\w*)\(", re.M)
keep, pos = [], 0
for m in start.finditer(text):
    if m.start() < pos:
        continue
    body = text.find("\n{\n", m.end())
    end = text.find("\n}\n", body) + 3
    if body < 0 or end < 3 or ";" in text[m.end():text.find("\n", m.end())]:
        continue
    keep.append(text[pos:m.start()])
    if m.group(1) == name:
        keep.append(text[m.start():end])
    elif "\n" in m.group(0):	# still declare a function whose type is not int
        keep.append(m.group(0).split("\n")[0] + " " + m.group(1) + "();\n")
    pos = end
keep.append(text[pos:])
open(out, "w", encoding="latin1").write("".join(keep))
