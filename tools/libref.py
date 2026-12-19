#!/usr/bin/env python3
"""Build reference executables containing every public symbol of an Aztec library.

For each library (default C.LIB) this:
  1. runs Aztec `cnm` on it to list modules and public symbols,
  2. recovers full symbol names (cnm truncates them to 8 chars),
  3. writes REFS.ASM, which references every public symbol, so `ln` pulls in
     the whole library,
  4. links two variants: A (plain) and B (with a padding module first, which
     moves all code by CODE_PAD and all data by DATA_PAD bytes). Bytes that
     differ between A and B are relocated address operands.

Output: build/libref/<LIB>/{REFA.EXE,REFA.SYM,REFB.EXE,REFB.SYM,cnm.txt,symbols.json}

Usage: libref.py [LIB|OBJ.O ...]   e.g. libref.py C OVLD.O OVBGN.O
       (default: C OVLD.O OVLDPATH.O OVBGN.O)
An OBJ.O is linked together with C.LIB, but only its own symbols are matched.
"""
import json
import os
import re
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, ".."))
AZTEC = os.environ.get("AZTEC", os.path.expanduser(
    "~/Games/gog/wizardry-6-bane-of-the-cosmic-forge/compilers/AztecC86"))
CODE_PAD, DATA_PAD = 0x30, 0x50


def dosrun(work, *cmds):
    subprocess.run([os.path.join(HERE, "dosrun.sh"), work, *cmds], check=True)


def parse_cnm(text):
    """-> list of (module, [(kind, name8)]) for defined symbols."""
    mods, cur = [], None
    for line in text.splitlines():
        m = re.match(r"(\S+?)(?:\((\S+)\s*\))?:\s+code:", line)
        if m:
            cur = (m.group(2) or os.path.basename(m.group(1)).split(".")[0].lower(), [])
            mods.append(cur)
            continue
        for off, kind, name in re.findall(r"([0-9a-f]{4}) (\w\w) (\S+)", line):
            if kind in ("Pg", "Dt", "Gl") and cur:
                cur[1].append((kind, name))
    return mods


def full_names(libbytes):
    return set(s.decode() for s in re.findall(rb"([$_A-Za-z][$_A-Za-z0-9]{7,})\0", libbytes))


def build(lib):
    is_obj = lib.endswith(".O")
    libfile = os.path.join(AZTEC, "LIB", lib if is_obj else f"{lib}.LIB")
    tag = lib[:-2] if is_obj else lib
    work = os.path.join(ROOT, "build", "libref", tag)
    shutil.rmtree(work, ignore_errors=True)
    os.makedirs(work)

    dosrun(work, f"cnm C:\\AZTECC86\\LIB\\{os.path.basename(libfile)} > CNM.TXT")
    cnm = open(os.path.join(work, "CNM.TXT"), encoding="latin1").read()
    mods = parse_cnm(cnm)
    longs = full_names(open(libfile, "rb").read())

    syms = []
    for mod, defs in mods:
        for kind, n8 in defs:
            name = n8
            if len(n8) == 8:
                cands = sorted(l for l in longs if l.startswith(n8))
                if len(cands) == 1:
                    name = cands[0]
                elif len(cands) > 1:
                    print(f"  ambiguous {n8}: {cands}; using shortest")
                    name = cands[0]
            syms.append(dict(module=mod, kind=kind, name=name))

    # Reference every code symbol from code, every data symbol from data.
    # $begin etc. come from the startup module anyway.
    with open(os.path.join(work, "REFS.ASM"), "w", newline="\r\n") as f:
        f.write("codeseg segment para public 'code'\n")
        code = [s["name"] for s in syms if s["kind"] == "Pg"]
        data = [s["name"] for s in syms if s["kind"] != "Pg"]
        for n in code + data:
            f.write(f"\textrn\t{n}:byte\n")
        f.write("\tpublic\tmain_\nmain_\tproc\tnear\n\tret\nmain_\tendp\n")
        if not any(s["name"] == "ovmain_" for s in syms):   # needed by OVBGN.O
            f.write("\tpublic\tovmain_\novmain_\tproc\tnear\n\tret\novmain_\tendp\n")
        for n in code + data:
            f.write(f"\tdw\toffset {n}\n")
        f.write("codeseg ends\n\tend\n")
    with open(os.path.join(work, "PAD.ASM"), "w", newline="\r\n") as f:
        f.write("codeseg segment para public 'code'\n")
        f.write(f"\tdb\t{CODE_PAD} dup (0)\ncodeseg ends\n")
        f.write("dataseg segment para public 'data'\n")
        f.write(f"\tdb\t{DATA_PAD} dup (0)\ndataseg ends\n\tend\n")

    if is_obj:
        objs = f"C:\\AZTECC86\\LIB\\{lib} -lc"
    else:
        objs = f"-l{lib.lower()}" + ("" if lib == "C" else " -lc")
    dosrun(work,
           "as REFS.ASM > AS.TXT", "as PAD.ASM >> AS.TXT",
           f"ln -t -o REFA.EXE REFS.O {objs} > LNA.TXT",
           f"ln -t -o REFB.EXE PAD.O REFS.O {objs} > LNB.TXT")
    for f in ("AS.TXT", "LNA.TXT", "LNB.TXT"):
        txt = open(os.path.join(work, f), encoding="latin1").read().strip()
        if txt:
            print(f"--- {lib}/{f}\n{txt[-1500:]}")
    json.dump(syms, open(os.path.join(work, "symbols.json"), "w"), indent=1)
    ok = os.path.exists(os.path.join(work, "REFA.EXE")) and os.path.exists(os.path.join(work, "REFB.EXE"))
    print(f"{lib}: {len(mods)} modules, {len(syms)} public symbols, link {'OK' if ok else 'FAILED'}")


if __name__ == "__main__":
    for lib in (sys.argv[1:] or ["C", "OVLD.O", "OVLDPATH.O", "OVBGN.O"]):
        build(lib.upper())
