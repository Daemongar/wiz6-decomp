#!/usr/bin/env python3
"""Assemble the graphics drivers with Aztec as 4.10d and compare them with the game's.

    drvmatch.py [ega cga herc tandy] [-v]

Each src/DRV/<name>.asm and the *.inc files it includes become one object, which Aztec's
linker turns into a file in .COM format: the drivers are loaded at 100h, and the linker itself
puts the jump (E9 00 00) in front. Every byte of the file is compared. For a driver that
differs, the first differing instructions are listed, with -v all of them. build.py does the
same as a part of the whole game. The results are in build/drv/.
"""
import os
import re
import shutil
import sys
from concurrent.futures import ThreadPoolExecutor

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cmatch  # noqa: E402
from split import DEFAULT_GAME  # noqa: E402

GAME = os.environ.get("GAME", DEFAULT_GAME)
SRC = os.path.join(cmatch.ROOT, "src", "DRV")
DRIVERS = ["EGA", "CGA", "HERC", "TANDY"]
ORG = 0x100


def build(name, work):
    """Assemble and link one driver in the directory work. -> path of the .DRV, or raises."""
    shutil.rmtree(work, ignore_errors=True)
    os.makedirs(work)
    for f in os.listdir(SRC):
        if f.endswith(".inc") or f == name.lower() + ".asm":
            with open(os.path.join(SRC, f), encoding="latin1") as fi, \
                 open(os.path.join(work, f.upper()), "w", newline="\r\n", encoding="latin1") as fo:
                fo.write(fi.read())
    cmatch.dosrun(work, f"as -l {name}.ASM > AS.TXT", f"ln -t -o {name}.COM {name}.O > LN.TXT")
    log = "".join(open(os.path.join(work, f), encoding="latin1").read()
                  for f in ("AS.TXT", "LN.TXT") if os.path.exists(os.path.join(work, f)))
    com = os.path.join(work, name + ".COM")
    if "ERROR" in log or "file:" in log or not os.path.exists(com):
        raise RuntimeError(f"src/DRV/{name.lower()}.asm can't be built:\n" + log)
    return shutil.move(com, os.path.join(work, name + ".DRV"))


def report(name, work, limit):
    """Compare a built driver with the game's. -> (the same?, lines to print)"""
    a, b = (open(os.path.join(d, name + ".DRV"), "rb").read() for d in (work, GAME))
    diffs = [i for i in range(max(len(a), len(b))) if a[i:i + 1] != b[i:i + 1]]
    out = [f"{name}.DRV ({len(b)} bytes): " + ("MATCH, identical" if not diffs else
           f"DIFF ({len(diffs)} bytes" + (f", and it is {len(a)} long" if len(a) != len(b) else "") + ")")]
    if diffs:
        # the listing has the offset of every line after the linker's jump
        lines = {}
        for line in open(os.path.join(work, name + ".LST"), encoding="latin1"):
            m = re.match(r"([0-9a-f]{4})  .{18} *\d+ [ +]?(.*)", line)
            if m and m[2].strip() and not m[2].lstrip().startswith(";"):
                lines[int(m[1], 16) + ORG + 3] = m[2]
        bad = {ORG + i for i in diffs}
        mem, game = (bytes(ORG) + x for x in (a, b))
        start = min(diffs) + ORG
        start = max([x for x in lines if x <= start], default=start)
        theirs = {r[0]: r for r in cmatch.disasm(game, start, len(game))}
        shown = 0
        for off, code, text in cmatch.disasm(mem, start, len(mem)):
            if bad & set(range(off, off + len(code.split()))):
                g = theirs.get(off)
                out.append(f"  * {off:04x} {lines.get(off, text).expandtabs(8).strip():<48} | "
                           + (g[2] if g else bytes(game[off:off + 4]).hex(" ")))
                shown += 1
                if shown == limit:
                    out.append("    ...")
                    break
    return not diffs, out


def main():
    names = [a.upper() for a in sys.argv[1:] if not a.startswith("-")] or DRIVERS
    if set(names) - set(DRIVERS):
        sys.exit(__doc__)
    limit = None if "-v" in sys.argv else 20

    def one(name):
        work = os.path.join(cmatch.BUILD, "drv", name)
        try:
            build(name, work)
        except RuntimeError as e:
            return False, [str(e)]
        return report(name, work, limit)

    with ThreadPoolExecutor(len(names)) as pool:
        results = list(pool.map(one, names))
    for _, out in results:
        print("\n".join(out))
    sys.exit(0 if all(ok for ok, _ in results) else 1)


if __name__ == "__main__":
    main()
