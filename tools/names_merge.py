#!/usr/bin/env python3
"""Three-way merge of names between names.txt and the Ghidra project (see sync_names.sh).

    names_merge.py EXPORT_DIR APPLY_DIR

Inputs:  names.txt                     names in git ("MODULE SEG:OFF name  # comment")
         EXPORT_DIR/<PROGRAM>.txt      user-defined names per Ghidra program ("SEG OFF name")
         ghidra/.names_base.json       names at the last sync, and when each program synced
Outputs: names.txt (rewritten), APPLY_DIR/<PROGRAM>.txt (SET/DEL lines for WizNamesApply),
         ghidra/.names_base.json.new (becomes the base once the apply succeeds)

Ownership: CS below 4572 and DS below 4FEE belong to WROOT and appear in every program;
everything else belongs to the overlay whose program it is in.

For each name: changed only in names.txt -> names.txt wins; changed only in Ghidra ->
Ghidra wins; changed in both, differently -> conflict, names.txt kept. A program that was
(re)imported after its last sync has lost its user names, so its missing names are not
taken as deletions; the apply step restores them.
"""
import json
import os
import re
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, ".."))
NAMES = os.path.join(ROOT, "names.txt")
PROJ = os.path.join(ROOT, "ghidra")
BASE = os.path.join(PROJ, ".names_base.json")
OVERLAY_CODE, OVERLAY_DATA = 0x4572, 0x4FEE
IDENT = re.compile(r"[A-Za-z_][A-Za-z0-9_]*$")


def owner(prog, seg, off):
    if prog == "WROOT":
        return "WROOT"
    return "WROOT" if off < (OVERLAY_CODE if seg == "CS" else OVERLAY_DATA) else prog


def key_str(k):
    return f"{k[0]} {k[1]}:{k[2]:04x}"


def read_names():
    header, names, comments = [], {}, {}
    for line in open(NAMES):
        raw = line.rstrip("\n")
        body, _, comment = raw.partition("#")
        if not body.strip():
            if not names:
                header.append(raw)
            continue
        mod, addr, name = body.split()
        seg, off = addr.split(":")
        k = (mod.upper(), seg.upper(), int(off, 16))
        names[k] = name
        if comment.strip():
            comments[k] = comment.strip()
    return header, names, comments


def write_names(header, names, comments):
    order = lambda k: (k[0] != "WROOT", k[0], k[1], k[2])
    with open(NAMES, "w") as f:
        for h in header:
            f.write(h + "\n")
        for k in sorted(names, key=order):
            line = f"{k[0]:6} {k[1]}:{k[2]:04x} {names[k]}"
            if k in comments:
                line = f"{line:40} # {comments[k]}"
            f.write(line + "\n")


def main():
    export_dir, apply_dir = sys.argv[1], sys.argv[2]
    header, fnames, comments = read_names()
    base_state = json.load(open(BASE)) if os.path.exists(BASE) else {"names": {}, "synced": {}}
    base = {}
    for ks, n in base_state["names"].items():
        mod, addr = ks.split()
        seg, off = addr.split(":")
        base[(mod, seg, int(off, 16))] = n
    synced = base_state["synced"]

    progs = sorted(f[:-4] for f in os.listdir(export_dir) if f.endswith(".txt"))
    exported = {}            # prog -> {key: name}
    for p in progs:
        exported[p] = {}
        for line in open(os.path.join(export_dir, p + ".txt")):
            seg, off, name = line.split()
            off = int(off, 16)
            exported[p][(owner(p, seg, off), seg, off)] = name

    def fresh(p):   # imported after its last sync: user names were wiped
        marker = os.path.join(PROJ, ".imported", p)
        return p not in synced or (os.path.exists(marker) and os.path.getmtime(marker) > synced[p])

    def holders(k):
        return progs if k[0] == "WROOT" else [p for p in progs if p == k[0]]

    keys = set(fnames) | set(base) | {k for e in exported.values() for k in e}
    result, notes, conflicts = {}, [], []
    for k in sorted(keys, key=lambda k: (k[0] != "WROOT", k)):
        b, f = base.get(k), fnames.get(k)
        changes = {}
        for p in holders(k):
            v = exported[p].get(k)
            if v is None and fresh(p):
                continue          # wiped by re-import, not a deletion
            if v != b:
                changes.setdefault(v, []).append(p)
        if not changes:
            g = b
        elif len(changes) == 1:
            g = next(iter(changes))
        else:
            desc = "; ".join(f"{v or '(removed)'} in {','.join(ps)}" for v, ps in changes.items())
            conflicts.append(f"{key_str(k)}: Ghidra programs disagree ({desc}); kept {f or '(none)'}")
            g = f
        if g is not None and not IDENT.match(g):
            conflicts.append(f"{key_str(k)}: Ghidra name {g!r} is not a C identifier; ignored")
            g = b
        if f == b:
            r = g
        elif g == b or f == g:
            r = f
        else:
            conflicts.append(f"{key_str(k)}: names.txt has {f or '(removed)'}, Ghidra has "
                             f"{g or '(removed)'} (was {b or 'unnamed'}); kept names.txt")
            r = f
        if r != f:
            notes.append(f"names.txt: {key_str(k)} {f or '(none)'} -> {r or '(removed)'}")
        if r is not None:
            result[k] = r

    # duplicate names make C and the harness ambiguous
    seen = {}
    for k, n in result.items():
        for other in seen.get(n, []):
            if other[0] in ("WROOT", k[0]) or k[0] == "WROOT":
                conflicts.append(f"name {n} used at both {key_str(other)} and {key_str(k)}")
        seen.setdefault(n, []).append(k)

    write_names(header, result, {k: c for k, c in comments.items() if k in result})

    os.makedirs(apply_dir, exist_ok=True)
    for p in progs:
        lines = []
        for k, n in result.items():
            if p in holders(k):
                lines.append(f"SET {k[1]} {k[2]:04x} {n}")
        for k in exported[p]:
            if k not in result:
                lines.append(f"DEL {k[1]} {k[2]:04x}")
        with open(os.path.join(apply_dir, p + ".txt"), "w") as fh:
            fh.write("\n".join(lines) + ("\n" if lines else ""))

    now = time.time()
    json.dump({"names": {key_str(k): n for k, n in sorted(result.items())},
               "synced": {p: now for p in progs}},
              open(BASE + ".new", "w"), indent=1)

    for n in notes:
        print("  " + n)
    for c in conflicts:
        print("  CONFLICT " + c)
    print(f"names: {len(result)} ({len(notes)} changed in names.txt, {len(conflicts)} conflicts)")


if __name__ == "__main__":
    main()
