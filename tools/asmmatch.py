#!/usr/bin/env python3
"""Assemble WROOT's hand-written code with Aztec as 4.10d and compare it with the game.

    asmmatch.py [src/WROOT/asm/wroot.asm] [-v]

The file and the *.inc files next to it are assembled as one object and linked at ORG
(CS:1462), where the code sits in the game, so the compared bytes include all addresses:
no masking. Each include file gets a line in the report. Names that end in _ are called
from C; their addresses must be the ones in names.txt. -v lists the differing instructions
of a file that is all wrong after its first difference, too.
"""
import os
import re
import shutil
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cmatch  # noqa: E402

ORG, END = 0x1462, 0x36DC


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("-")]
    src = os.path.abspath(args[0] if args else os.path.join(cmatch.ROOT, "src", "WROOT", "asm", "wroot.asm"))
    limit = None if "-v" in sys.argv else 20
    game, _ = cmatch.module_images("WROOT")
    names = cmatch.Names("WROOT")

    work = os.path.join(cmatch.BUILD, "cmatch", "WROOT-asm-" + os.path.splitext(os.path.basename(src))[0])
    shutil.rmtree(work, ignore_errors=True)
    os.makedirs(work)
    incs = [f for f in os.listdir(os.path.dirname(src)) if f.lower().endswith(".inc")]
    for f, to in [(os.path.basename(src), "SRC.ASM")] + [(f, f.upper()) for f in incs]:
        with open(os.path.join(os.path.dirname(src), f), encoding="latin1") as fi, \
             open(os.path.join(work, to), "w", newline="\r\n", encoding="latin1") as fo:
            fo.write(fi.read())
    objs = cmatch.layout(work, "L", "code", [], 0, ORG)
    cmatch.dosrun(work, "as -l SRC.ASM > AS.TXT", *[f"as {o}.ASM >> AS.TXT" for o in objs],
                  "ln -t -o OUT.EXE " + " ".join(o + ".O" for o in objs) + " SRC.O > LN.TXT")
    log = "".join(open(os.path.join(work, f), encoding="latin1").read()
                  for f in ("AS.TXT", "LN.TXT") if os.path.exists(os.path.join(work, f)))
    if "ERROR" in log or not os.path.exists(os.path.join(work, "OUT.EXE")):
        sys.exit("assembly failed:\n" + log)
    exe = open(os.path.join(work, "OUT.EXE"), "rb").read()
    mine = exe[int.from_bytes(exe[8:10], "little") * 16:]

    # the listing gives the offset of every line; an include line starts a file
    parts, lines, size = [], {}, 0
    for line in open(os.path.join(work, "SRC.LST"), encoding="latin1"):
        m = re.match(r"([0-9a-f]{4})  .{18} *\d+  (.*)", line)
        if not m:
            continue
        size = int(m.group(1), 16)
        inc = re.match(r"\s*include\s+(\S+)", m.group(2), re.I)
        if inc:
            parts.append((ORG + size, inc.group(1).lower()))
        elif m.group(2).strip() and not m.group(2).lstrip().startswith(";"):
            lines[ORG + size] = m.group(2)
    end = ORG + size
    ok = True
    if end != END:
        ok = False
        print(f"wrong size: the code ends at CS:{end:04x}, in the game at CS:{END:04x}")

    for line in open(os.path.join(work, "OUT.SYM")):
        addr, sym = line.split()
        seg, off = (int(x, 16) for x in addr.split(":"))
        n = cmatch.Names.cname(sym)
        if seg == 0 and off >= ORG and sym.endswith("_") and n in names.by_name and not sym.startswith("_"):
            if names.by_name[n] != ("CS", off):
                ok = False
                print(f"{n} is at CS:{off:04x}, in names.txt at CS:{names.by_name[n][1]:04x}")

    for (start, name), (stop, _) in zip(parts, parts[1:] + [(max(end, END), "")]):
        a, b = mine[start:stop], game[start:min(stop, END)]
        diffs = [k for k in range(max(len(a), len(b))) if a[k:k + 1] != b[k:k + 1]]
        print(f"{name} @ WROOT CS:{start:04x}-{stop:04x} ({stop - start} bytes): "
              + ("MATCH" if not diffs else f"DIFF ({len(diffs)} bytes)"))
        if diffs:
            ok = False
            bad = {start + k for k in diffs}
            theirs = {r[0]: r for r in cmatch.disasm(game, start, stop)}
            shown = 0
            for off, code, text in cmatch.disasm(mine, start, stop):
                if bad & set(range(off, off + len(code.split()))):
                    g = theirs.get(off)
                    print(f"  * {off:04x} {lines.get(off, text).expandtabs(8).strip():<48} | "
                          + (g[2] if g else bytes(game[off:off + 4]).hex(" ")))
                    shown += 1
                    if shown == limit:
                        print("    ...")
                        break
    sys.exit(0 if ok else 1)


if __name__ == "__main__":
    main()
