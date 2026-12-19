#!/usr/bin/env python3
"""Compile a C file with Aztec C86 4.10d and compare it byte-for-byte with the game.

    cmatch.py MODULE file.c [-v] [--only NAME]

--only NAME places the file so that function NAME sits at its game address and compares
just that function, even when other functions in the file don't line up yet.

The compiled module is linked at the address of its first function, between two
generated layout modules that define every external symbol it uses at the symbol's
real game address. So the compared bytes include resolved calls, jumps and global
data addresses: no masking. References to the file's own data (string literals)
are checked by comparing the bytes they point to.

Naming (Aztec appends '_' to C names; write C names without it):
  sub_XXXX       code at CS:XXXX         dat_XXXX   data at DS:XXXX
  library names  from build/labels/      other names from names.txt ("MODULE SEG:OFF name";
                                         WROOT names apply to every module)
A function defined in the file must be named sub_XXXX or appear in names.txt.

Compiler flags: put  /* cflags: ... */  in the C file (default: none).
Own statics: put  /* udata: 0xADDR */  in the C file to give the game address of the file's
uninitialized statics (e.g. the hidden copy a function returning a struct uses); words that
point at them then match when they point at the same offset from ADDR.
Hand patches: put  /* patched: 0xFROM-0xTO why */  in the C file where the game's machine code
was edited by hand after compiling (so no C compiles to it). Differences in FROM..TO-1 are
then reported ("MATCH, n bytes hand-patched") but don't fail; the size must still be equal.
"""
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, ".."))
BUILD = os.path.join(ROOT, "build")
OVERLAY_ORG = 0x4572
DATA_RESERVED = 2      # ln puts a word at DS:0000 before the first module's data
OWN_DATA = int(os.environ.get("OWN_DATA", "0xF000"), 16)      # the compiled file's own data (literals) is linked here, clear of game data


def dosrun(work, *cmds):
    subprocess.run([os.path.join(HERE, "dosrun.sh"), work, *cmds], check=True)


class Names:
    """name (without trailing _) <-> (seg, off) for one module."""

    def __init__(self, module):
        self.by_name = {}
        for mod in dict.fromkeys(["WROOT", module]):
            path = os.path.join(BUILD, "labels", f"{mod}.sym")
            for line in open(path):
                addr, rest = line.split(None, 1)
                seg, off = addr.split(":")
                for n in rest.split(";")[0].strip().split("/"):
                    self.by_name.setdefault(self.cname(n), (seg, int(off, 16)))
        npath = os.path.join(ROOT, "names.txt")
        if os.path.exists(npath):
            for line in open(npath):
                line = line.split("#")[0].strip()
                if not line:
                    continue
                mod, addr, name = line.split()
                if mod in ("WROOT", module):
                    seg, off = addr.split(":")
                    self.by_name[name] = (seg.upper(), int(off, 16))

    @staticmethod
    def cname(n):
        return n[:-1] if n.endswith("_") and not n.startswith("$") else n

    def lookup(self, aztec_name):
        n = self.cname(aztec_name)
        m = re.fullmatch(r"(sub|dat)_([0-9a-fA-F]{4})", n)
        if m:
            return ("CS" if m.group(1) == "sub" else "DS", int(m.group(2), 16))
        return self.by_name.get(n)


def game_starts(module, names):
    """Function starts of one module: those Ghidra found plus the ones in names.txt."""
    path = os.path.join(BUILD, "ghidra", "decomp", f"{module}.c")
    starts = {off for seg, off in names.by_name.values() if seg == "CS"}
    if os.path.exists(path):
        starts |= {int(a, 16) for a in re.findall(r"^/\* 1000:([0-9a-f]{4}) \*/", open(path).read(), re.M)}
    return sorted(starts)


def module_images(module):
    meta = json.load(open(os.path.join(BUILD, "split", "modules.json")))
    mods = {m["name"]: m for m in meta["modules"]}
    rcode = open(os.path.join(BUILD, "split", "WROOT", "code.bin"), "rb").read()
    data = bytearray(0x10000)
    rdata = open(os.path.join(BUILD, "split", "WROOT", "data.bin"), "rb").read()
    data[:len(rdata)] = rdata
    if module == "WROOT":
        return rcode, data
    m = mods[module]
    odata = open(os.path.join(BUILD, "split", module, "data.bin"), "rb").read()
    data[m["data_org"]:m["data_org"] + len(odata)] = odata
    code = rcode[:m["code_org"]] + open(os.path.join(BUILD, "split", module, "code.bin"), "rb").read()
    return code, data


def parse_cnm(text):
    """-> (code_size, data_size, {name: offset} defined, [undefined names])"""
    m = re.search(r"code:\s*(\d+)\s+data:\s*(\d+)", text)
    csize, dsize = int(m.group(1)), int(m.group(2))
    defined, undef = {}, []
    for off, kind, name in re.findall(r"([0-9a-f]{4}) (\w\w) (\S+)", text):
        if kind == "Pg":
            defined[name] = int(off, 16)
        elif kind in ("Un", "Ud"):
            undef.append(name)
    return csize, dsize, defined, undef


def pad(n):
    """db lines for n zero bytes (as rejects dup counts above 32767)."""
    out = []
    while n > 0:
        k = min(n, 0x4000)
        out.append(f"\tdb\t{k} dup (0)")
        n -= k
    return out


CHUNK = 0x4000   # as/ln reject labels 32 KB or more into one object, so layouts are chunked


def layout(work, prefix, kind, syms, start, end):
    """Write chunked layout objects <prefix>N.ASM placing labels `syms` [(addr, name)]
    in [start, end) of the code or data segment. end=None: stop after the last label.
    Returns the object names in link order."""
    seg = ("codeseg segment para public 'code'", "codeseg ends") if kind == "code" else \
          ("dataseg segment para public 'data'", "dataseg ends")
    ltype = "near" if kind == "code" else "byte"
    syms = sorted(syms)
    stop = end if end is not None else (syms[-1][0] if syms else start)
    objs, cur, k = [], start, 0
    while cur < stop or (k == 0 and syms):
        hi = min(cur + CHUNK, stop)
        lines = [seg[0]]
        here = [(a, n) for a, n in syms if cur <= a < hi or (a == stop and hi == stop)]
        pos = cur
        for a, n in here:
            lines += pad(a - pos)
            pos = a
            lines += [f"\tpublic\t{n}", f"{n}\tlabel\t{ltype}"]
        if end is not None or hi < stop:
            lines += pad(hi - pos)
        lines += [seg[1], "\tend"]
        name = f"{prefix}{k}"
        with open(os.path.join(work, name + ".ASM"), "w", newline="\r\n") as f:
            f.write("\n".join(lines) + "\n")
        objs.append(name)
        cur, k = hi, k + 1
        if hi >= stop:
            break
    return objs


def load_link(work):
    """-> (code image, data image, {code sym: off}, {data sym: off}) of OUT.EXE.
    DGROUP is taken from _Dorg_ in the map, not from the header's SS."""
    syms = []
    for line in open(os.path.join(work, "OUT.SYM")):
        a, n = line.split()
        s_, o = (int(x, 16) for x in a.split(":"))
        syms.append((s_, o, n))
    dgroup = next(s_ for s_, o, n in syms if n == "_Dorg_")
    d = open(os.path.join(work, "OUT.EXE"), "rb").read()
    img = d[int.from_bytes(d[8:10], "little") * 16:]
    code = {n: o for s_, o, n in syms if s_ == 0}
    data = {n: o for s_, o, n in syms if s_ == dgroup}
    return img[:dgroup * 16], img[dgroup * 16:], code, data


def disasm(code, start, end):
    with tempfile.NamedTemporaryFile(suffix=".bin") as tmp:     # several matches may run at once
        tmp.write(code)
        tmp.flush()
        out = subprocess.run(["objdump", "-D", "-b", "binary", "-m", "i8086",
                              f"--start-address={start}", f"--stop-address={end}", tmp.name],
                             capture_output=True, text=True).stdout
    rows = []
    for line in out.splitlines():
        m = re.match(r"\s*([0-9a-f]+):\s+((?:[0-9a-f]{2} )+)\s*(.*)", line)
        if m:
            rows.append((int(m.group(1), 16), m.group(2).strip(), " ".join(m.group(3).split())))
    return rows


def cstring(buf, off):
    end = buf.find(b"\0", off)
    return bytes(buf[off:end if end >= 0 else off + 32])


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    module, src = sys.argv[1].upper(), os.path.abspath(sys.argv[2])
    verbose = "-v" in sys.argv[3:]
    only = sys.argv[sys.argv.index("--only") + 1] if "--only" in sys.argv else None
    names = Names(module)
    gcode, gdata = module_images(module)

    text = open(src, encoding="latin1").read()
    m = re.search(r"/\*\s*cflags:(.*?)\*/", text)
    cflags = m.group(1).strip() if m else ""
    m = re.search(r"/\*\s*udata:\s*(0x[0-9a-fA-F]+|\d+)\s*\*/", text)
    udata_base = int(m.group(1), 0) if m else None
    patched = {a for lo, hi in re.findall(r"/\*\s*patched:\s*(0x[0-9a-fA-F]+)-(0x[0-9a-fA-F]+)", text)
               for a in range(int(lo, 0), int(hi, 0))}

    # one directory per source file, so several files can be matched at once
    work = os.path.join(BUILD, "cmatch", f"{module}-{os.path.splitext(os.path.basename(src))[0]}")
    shutil.rmtree(work, ignore_errors=True)
    os.makedirs(work)
    with open(os.path.join(work, "SRC.C"), "w", newline="\r\n", encoding="latin1") as f:
        f.write(text)
    # Shared headers (include/*.h) and shared code linked into several
    # overlays (include/*.c) are copied next to SRC.C for #include "x.h".
    incdir = os.path.join(ROOT, "include")
    for h in sorted(os.listdir(incdir)) if os.path.isdir(incdir) else []:
        if h.lower().endswith((".h", ".c")):
            with open(os.path.join(incdir, h), encoding="latin1") as fi, \
                 open(os.path.join(work, h.upper()), "w", newline="\r\n", encoding="latin1") as fo:
                fo.write(fi.read())
    dosrun(work, f"cc {cflags} SRC.C > CC.TXT", "cnm SRC.O > CNM.TXT", "obd SRC.O > OBD.TXT")
    cc_out = open(os.path.join(work, "CC.TXT"), encoding="latin1").read()
    if not os.path.exists(os.path.join(work, "SRC.O")):
        sys.exit(f"compile failed:\n{cc_out}")
    warnings = [l for l in cc_out.splitlines() if "Aztec" not in l and l.strip()]

    csize, dsize, defined, undef = parse_cnm(open(os.path.join(work, "CNM.TXT"), encoding="latin1").read())
    # cnm truncates names to 8 characters; obd has them in full. Undefined symbols are
    # the referenced names that the file does not define.
    obd = open(os.path.join(work, "OBD.TXT"), encoding="latin1").read()
    referenced = set(re.findall(r"GBLSYM \d+, (\S+)", obd))
    declared = set(re.findall(r"Global var #\d+, (\S+)", obd))
    def full(n):
        c = sorted(x for x in declared | referenced if x.startswith(n)) if len(n) == 8 else [n]
        if len(c) != 1:
            sys.exit(f"can't tell which of {c} the object defines; give them distinct first 8 characters")
        return c[0]
    defined = {full(n): o for n, o in defined.items()}
    # cnm's undefined list adds symbols with no relocation (e.g. $begin); names of 8
    # characters may be truncated, and those are all in `referenced` anyway
    undef = sorted((referenced | {n for n in undef if len(n) < 8}) - set(defined))
    if not defined:
        sys.exit("no public functions in file")

    # place the file so its first function lands at its game address
    funcs = sorted(defined.items(), key=lambda kv: kv[1])
    if only:
        funcs = [(n, o) for n, o in funcs if Names.cname(n) == only] + \
                [(n, o) for n, o in funcs if Names.cname(n) != only]
        if Names.cname(funcs[0][0]) != only:
            sys.exit(f"{only} is not defined in the file")
    placed = {}
    for n, off in funcs[:1] if only else funcs:
        loc = names.lookup(n)
        if loc is None or loc[0] != "CS":
            sys.exit(f"don't know the game address of {Names.cname(n)} (use sub_XXXX or names.txt)")
        placed[n] = loc[1]
    base = placed[funcs[0][0]] - funcs[0][1]
    if only:   # compare just this function; its extent is up to the next function in the file
        o = funcs[0][1]
        nxt = min([x for _, x in funcs if x > o] + [csize])
        funcs = [(funcs[0][0], o)]
        csize_only = nxt
    for (n, off) in funcs[1:]:
        if placed[n] != base + off:
            want = ", ".join(f"{Names.cname(x)}@{placed[x]:04x}" for x, _ in funcs)
            sys.exit(f"the file's functions must be consecutive in the game, in file order, with no gaps.\n"
                     f"  compiled offsets put {Names.cname(n)} at {base + off:04x}, but it is at {placed[n]:04x}\n"
                     f"  ({want}); is a function between them missing, or one too long/short?")

    code_syms_lo, code_syms_hi, data_syms, missing = [], [], [], []
    for n in sorted(set(undef)):
        loc = names.lookup(n)
        if loc is None:
            missing.append(Names.cname(n))
        elif loc[0] == "CS":
            (code_syms_lo if loc[1] < base else code_syms_hi).append((loc[1], n))
        else:
            data_syms.append((loc[1], n))
    if missing:
        sys.exit("unknown external symbols: " + ", ".join(missing))
    bad = [(a, n) for a, n in code_syms_hi if a < base + csize]
    if bad and only:      # the function is too long: still show where (calls to these look wrong)
        lo = sorted(set(a for a, _ in bad))
        code_syms_hi = [(base + csize + lo.index(a), n) if a in lo else (a, n) for a, n in code_syms_hi]
        print("too long: reaches", ", ".join(Names.cname(n) for _, n in bad))
    elif bad:
        sys.exit("externals inside the compiled range: " + ", ".join(Names.cname(n) for _, n in bad))

    if any(a >= OWN_DATA for a, _ in data_syms):
        sys.exit(f"data symbol above DS:{OWN_DATA:04x}; move OWN_DATA")
    # data labels (after the word ln reserves at DS:0000), padded up to OWN_DATA;
    # code labels below the file, then the file, then code labels above it
    objs = layout(work, "D", "data", data_syms, DATA_RESERVED, OWN_DATA)
    objs += layout(work, "L", "code", code_syms_lo, 0, base)
    objs.append("SRC")
    objs += layout(work, "H", "code", [(a - (base + csize), n) for a, n in code_syms_hi], 0, None)
    asm = [o for o in objs if o != "SRC"]
    dosrun(work, *[f"as {o}.ASM {'>' if i == 0 else '>>'} AS.TXT" for i, o in enumerate(asm)],
           "ln -t -o OUT.EXE " + " ".join(o + ".O" for o in objs) + " > LN.TXT")
    if not os.path.exists(os.path.join(work, "OUT.EXE")):
        sys.exit("link failed:\n" + open(os.path.join(work, "AS.TXT")).read()
                 + open(os.path.join(work, "LN.TXT")).read())

    ccode, cdata, csym, dsym = load_link(work)
    for a, n in data_syms + code_syms_lo:
        got = (dsym if (a, n) in data_syms else csym).get(n)
        if got != a:
            sys.exit(f"layout error: {n} linked at {got if got is None else hex(got)}, wanted {a:#06x}")
    own_lo = OWN_DATA
    m = re.search(r"udata:\s*(\d+)", open(os.path.join(work, "CNM.TXT"), encoding="latin1").read())
    usize = int(m.group(1)) if m else 0
    own_bss = (own_lo + dsize + 1) & ~1     # the statics start on an even address
    for n, game_addr in placed.items():
        if csym.get(n) != game_addr:
            sys.exit(f"layout error: {Names.cname(n)} linked at {csym.get(n, -1):04x}, wanted {game_addr:04x}")

    total_ok = True
    for i, (n, off) in enumerate(funcs):
        start = base + off
        end = base + (funcs[i + 1][1] if i + 1 < len(funcs) else (csize_only if only else csize))
        mine = ccode[start:end]
        theirs = gcode[start:end]
        if only:   # the game function's own extent, from Ghidra's function starts
            gend = next((a for a in game_starts(module, names) if a > start), len(gcode))
            theirs = gcode[start:gend]
            end = max(end, gend)
        diffs = [k for k in range(len(mine)) if k >= len(theirs) or mine[k] != theirs[k]]

        # words that point into this file's own data: compare the strings they name
        lits, seen = [], set()
        for k in list(diffs):
            for w in (k, k - 1):
                if 0 <= w and w + 1 < min(len(mine), len(theirs)) and w not in seen:
                    mv = mine[w] | mine[w + 1] << 8
                    gv = theirs[w] | theirs[w + 1] << 8
                    if udata_base is not None and own_bss <= mv < own_bss + usize:
                        same = gv == mv - own_bss + udata_base
                        lits.append((start + w, mv, gv, same))
                        seen.add(w)
                        if same:
                            diffs = [d for d in diffs if d not in (w, w + 1)]
                        break
                    if own_lo <= mv < own_lo + dsize:
                        same = cstring(cdata, mv) == cstring(gdata, gv)
                        lits.append((start + w, mv, gv, same))
                        seen.add(w)
                        if same:
                            diffs = [d for d in diffs if d not in (w, w + 1)]
                        break
        # the next game byte must not continue the function (size check)
        npatch = sum(start + k in patched for k in diffs)
        if len(mine) == len(theirs):
            diffs = [k for k in diffs if start + k not in patched]
        ok = not diffs and len(mine) == len(theirs)
        total_ok &= ok
        status = "MATCH" + f", {npatch} bytes hand-patched" * (npatch > 0) if ok else f"DIFF ({len(diffs)} bytes)"
        print(f"{Names.cname(n)} @ {module} CS:{start:04x}-{end:04x} ({end - start} bytes): {status}")
        for addr, mv, gv, same in lits:
            if udata_base is not None and mv >= own_bss:
                print(f"    static at CS:{addr:04x} -> DS:{gv:04x} {'ok' if same else 'WRONG OFFSET'}")
                continue
            s = cstring(gdata, gv)
            print(f"    literal at CS:{addr:04x} -> DS:{gv:04x} {s[:40]!r} {'ok' if same else 'DIFFERENT TEXT'}")
        if not ok or verbose:
            a = disasm(ccode, start, end)
            b = disasm(gcode, start, end + 16)
            b = [r for r in b if r[0] < end]
            print(f"    {'compiled':<44} | game")
            for k in range(max(len(a), len(b))):
                ra = a[k] if k < len(a) else None
                rb = b[k] if k < len(b) else None
                la = f"{ra[0]:04x} {ra[2]}" if ra else ""
                lb = f"{rb[0]:04x} {rb[2]}" if rb else ""
                mark = " " if ra and rb and ra[1] == rb[1] and ra[0] == rb[0] else "*"
                print(f"  {mark} {la:<44} | {lb}")
    if warnings:
        print("compiler output:\n  " + "\n  ".join(warnings))
    sys.exit(0 if total_ok else 1)


if __name__ == "__main__":
    main()
