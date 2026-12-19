#!/usr/bin/env python3
"""Build the whole game program from src/ and compare the files with the game's.

    build.py [-v] [--keep]
    build.py --play [--keep]        build a game to play, see play.sh

Compiles every C file and WROOT's assembler code with Aztec C86 4.10d, links WROOT.EXE,
then each overlay against it, and the four graphics drivers, all with Aztec's own assembler and
linker, and compares every byte of the sixteen files with your copy of the game. The result is in build/game/; play.sh runs it. cmatch.py checks one
file at its known address; here nothing is told where it goes, so a match also proves the
order of the files, the sizes and order of all variables, and the contents of the tables.

Bytes the sources mark as patched by hand (see cmatch.py) are counted separately. -v lists
the places that differ. --keep reuses objects newer than their sources.

--play doesn't compare. It defines PLAY, which replaces code that the makers patched by hand
in the finished file with C that does the same, and leaves the result in build/game-play/.
"""
import os
import re
import shutil
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cmatch  # noqa: E402
import drvmatch  # noqa: E402
from split import DEFAULT_GAME, OVR_HEADER  # noqa: E402

GAME = os.environ.get("GAME", DEFAULT_GAME)
PLAY = "--play" in sys.argv
OUT = os.path.join(cmatch.BUILD, "game-play" if PLAY else "game")
SRC = os.path.join(cmatch.ROOT, "src")
INC = os.path.join(cmatch.ROOT, "include")
JOBS = int(os.environ.get("JOBS", "6"))

# the files of each module, in link order
MODULES = {
    "WROOT": ["tables", "sys", "window", "msg", "util", "sound", "path", "disk", "main", "wroot.asm", "vars"],
    "WINIT": ["main", "load", "title"],
    "WBASE": ["base", "vars"],
    "WMAZE": ["maze", "view", "event", "vars"],
    "WMELE": ["mele", "view", "vars"],
    "WPOPS": ["pops", "view", "vars"],
    "WMEXE": ["exec1", "exec2", "view", "vars"],
    "WTREA": ["trea", "view", "vars"],
    "WPCMK": ["pcmk", "vars"],
    "WPCVW": ["cvw1", "cvw2", "cvw3", "vars"],
    "WMNPC": ["npc", "talk", "view", "vars"],
    "WDOPT": ["dopt", "view", "vars"],
}
# room for the overlays after the main program: code, then data
CODE_ROOM, DATA_ROOM = 0xB800, 0x2000


def put(src, dst):
    with open(src, encoding="latin1") as fi, open(dst, "w", newline="\r\n", encoding="latin1") as fo:
        fo.write(fi.read())


def read(path):
    return open(path, encoding="latin1").read() if os.path.exists(path) else ""


def compile_one(mod, name):
    """-> path of the object, or raises with the compiler's output."""
    asm = name.endswith(".asm")
    src = os.path.join(SRC, mod, "asm", name) if asm else os.path.join(SRC, mod, name + ".c")
    work = os.path.join(OUT, "obj", f"{mod}-{name.split('.')[0]}")
    obj = os.path.join(work, "SRC.O")
    others = os.path.dirname(src) if asm else INC
    deps = [src] + [os.path.join(others, f) for f in os.listdir(others)]
    if "--keep" in sys.argv and os.path.exists(obj) and \
            os.path.getmtime(obj) > max(os.path.getmtime(f) for f in deps):
        return obj
    shutil.rmtree(work, ignore_errors=True)
    os.makedirs(work)
    for f in deps[1:]:
        if f != src and f.lower().endswith((".h", ".c", ".inc")):
            put(f, os.path.join(work, os.path.basename(f).upper()))
    put(src, os.path.join(work, "SRC.ASM" if asm else "SRC.C"))
    m = re.search(r"/\*\s*cflags:(.*?)\*/", read(src))
    cmatch.dosrun(work, f"{'as' if asm else 'cc ' + '-dPLAY ' * PLAY + (m[1].strip() if m else '')} SRC{'.ASM' if asm else '.C'} > CC.TXT")
    if not os.path.exists(obj):
        raise RuntimeError(f"{os.path.relpath(src, cmatch.ROOT)} doesn't compile:\n" + read(os.path.join(work, "CC.TXT")))
    return obj


def link(mod, objs):
    """Link one module in its own directory. -> path of the result."""
    work = os.path.join(OUT, "link", mod)
    shutil.rmtree(work, ignore_errors=True)
    os.makedirs(work)
    names = []
    for i, o in enumerate(objs):
        names.append(f"F{i}.O")
        shutil.copy(o, os.path.join(work, names[-1]))
    lib = r"C:\AZTECC86\LIB" + "\\"
    out = mod + (".EXE" if mod == "WROOT" else ".OVR")
    if mod == "WROOT":
        cmd = f"-r +c {CODE_ROOM:x} +d {DATA_ROOM:x} -t -o {out} -f FILES"
        names.append(lib + "OVLD.O")
    else:
        shutil.copy(os.path.join(OUT, "link", "WROOT", "WROOT.RSM"), work)
        cmd = f"-t -o {out} -f FILES"
        names += [lib + "OVBGN.O", "WROOT.RSM"]
    with open(os.path.join(work, "FILES"), "w", newline="\r\n") as f:
        f.write("\n".join(names + ["-lc"]) + "\n")
    cmatch.dosrun(work, f"ln {cmd} > LN.TXT")
    path = os.path.join(work, out)
    log = read(os.path.join(work, "LN.TXT"))
    if "ERROR" in log or not os.path.exists(path):
        raise RuntimeError(f"{out} doesn't link:\n" + log)
    if "multiply" in log:
        print(log)
    shutil.copy(path, os.path.join(OUT, out))
    return path


def driver(name):
    path = drvmatch.build(name, os.path.join(OUT, "link", name))
    return shutil.copy(path, os.path.join(OUT, name + ".DRV"))


def patched(mod):
    """File offsets in the .OVR that the sources mark as patched by hand."""
    text = "".join(read(os.path.join(SRC, mod, n + ".c")) for n in MODULES[mod])
    return {a - cmatch.OVERLAY_ORG + 14 for lo, hi in
            re.findall(r"/\*\s*patched:\s*(0x[0-9a-fA-F]+)-(0x[0-9a-fA-F]+)", text)
            for a in range(int(lo, 0), int(hi, 0))}


def check_size(mod, path):
    if mod != "WROOT":
        _, _, csize, _, dsize, bss, _ = OVR_HEADER.unpack(open(path, "rb").read(OVR_HEADER.size))
        for what, size, room in ("code", csize, CODE_ROOM), ("data", dsize + bss, DATA_ROOM):
            if size > room:
                sys.exit(f"{os.path.basename(path)}: {size - room} bytes too much {what}; "
                         "it would overwrite other memory")


def compare(mod, path):
    name = os.path.basename(path)
    a, b = open(path, "rb").read(), open(os.path.join(GAME, name), "rb").read()
    diff = [i for i in range(max(len(a), len(b))) if a[i:i + 1] != b[i:i + 1]]
    hand = [i for i in diff if i in patched(mod)] if mod and len(a) == len(b) else []
    rest = [i for i in diff if i not in set(hand)]
    print(f"{name} ({len(b)} bytes): " + (
        f"DIFF ({len(rest)} bytes" + (f", and it is {len(a)} long" if len(a) != len(b) else "") + ")" if rest
        else "MATCH" + (f", {len(hand)} bytes hand-patched" if hand else ", identical")))
    if rest and "-v" in sys.argv:
        i = 0
        while i < len(rest) and i < 400:
            j = i
            while j + 1 < len(rest) and rest[j + 1] - rest[j] < 4:
                j += 1
            lo, hi = rest[i], min(rest[j] + 1, rest[i] + 16)
            print(f"    at {lo:#07x}: {a[lo:hi].hex(' ')} | game {b[lo:hi].hex(' ')}"
                  + (f" ... to {rest[j]:#07x}" if rest[j] >= hi else ""))
            i = j + 1
    return not rest


def main():
    os.makedirs(OUT, exist_ok=True)
    done = os.path.join(OUT, ".done")       # only there after a build without errors
    if os.path.exists(done):
        os.remove(done)
    jobs = [(m, f) for m, files in MODULES.items() for f in files]
    try:
        with ThreadPoolExecutor(JOBS) as pool:
            drivers = [pool.submit(driver, n) for n in drvmatch.DRIVERS]
            objs = dict(zip(jobs, pool.map(lambda j: compile_one(*j), jobs)))
            mods = {m: [objs[m, f] for f in files] for m, files in MODULES.items()}
            paths = {"WROOT": link("WROOT", mods["WROOT"])}
            rest = [m for m in mods if m != "WROOT"]
            paths.update(zip(rest, pool.map(lambda m: link(m, mods[m]), rest)))
            drivers = [d.result() for d in drivers]
    except (RuntimeError, subprocess.CalledProcessError) as e:
        sys.exit(str(e))
    for m, p in paths.items():
        check_size(m, p)
    open(done, "w").close()
    if PLAY:
        print(f"== built in {os.path.relpath(OUT, cmatch.ROOT)}")
        return
    good = [compare(m, p) for m, p in paths.items()] + [compare(None, p) for p in drivers]
    print(f"== build: {sum(good)} of {len(good)} files match")
    sys.exit(0 if all(good) else 1)


if __name__ == "__main__":
    main()
