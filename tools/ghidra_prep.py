#!/usr/bin/env python3
"""Prepare per-module inputs for the Ghidra import (see ghidra_import.sh).

Each module becomes one Ghidra program that mirrors runtime memory:
  code  CS=LOAD_SEG:        root code 0000-4572, plus the overlay's code at 4572
  data  DS=LOAD_SEG+DGROUP: a full 64 KB DGROUP with the root's initialized data at 0000
                            and the overlay's initialized data at 4FEE (BSS stays zero)

Writes build/ghidra/input/<MODULE> (the code image, imported as the program),
<MODULE>.data (DGROUP image) and <MODULE>.labels ("CS|DS offset name kind", kind
being lib, libdata or entry).
"""
import json
import os

HERE = os.path.dirname(os.path.abspath(__file__))
BUILD = os.path.abspath(os.path.join(HERE, "..", "build"))
LOAD_SEG = 0x1000


PSEUDO = {"_Corg_", "_Cend_", "_Dorg_", "_Dend_", "_Uorg_", "_Uend_"}


def pick_alias(names, seg, off, m):
    """Choose one name from the aliases that share an address in the reference build."""
    if set(names) == {"_Dend_", "_Uend_", "_Uorg_"} and m["kind"] == "overlay":
        return "_Uorg_" if off == m["data_org"] + m["data_size"] else "_Uend_"
    real = [n for n in names if n not in PSEUDO]
    return (real or names)[0]


def read_labels(name, m):
    out = []
    path = os.path.join(BUILD, "labels", f"{name}.sym")
    for line in open(path):
        addr, rest = line.split(None, 1)
        sym, how = rest.split(";", 1)
        seg, off = addr.split(":")
        sym = pick_alias(sym.strip().split("/"), seg, int(off, 16), m)
        kind = "lib" if seg == "CS" and "ref from" not in how else (
               "libdata" if seg == "DS" else "libref")
        out.append((seg, int(off, 16), sym, kind))
    return out


def main():
    meta = json.load(open(os.path.join(BUILD, "split", "modules.json")))
    mods = {m["name"]: m for m in meta["modules"]}
    root = mods["WROOT"]
    rcode = open(os.path.join(BUILD, "split", "WROOT", "code.bin"), "rb").read()
    rdata = open(os.path.join(BUILD, "split", "WROOT", "data.bin"), "rb").read()
    rlabels = read_labels("WROOT", root)
    outdir = os.path.join(BUILD, "ghidra", "input")
    os.makedirs(outdir, exist_ok=True)

    for name, m in mods.items():
        data = bytearray(0x10000)
        data[:len(rdata)] = rdata
        labels = list(rlabels)
        entries = [("CS", root["entry"], "$begin")]
        if m["kind"] == "root":
            code = rcode
        else:
            ocode = open(os.path.join(BUILD, "split", name, "code.bin"), "rb").read()
            odata = open(os.path.join(BUILD, "split", name, "data.bin"), "rb").read()
            code = rcode[:m["code_org"]] + ocode
            data[m["data_org"]:m["data_org"] + len(odata)] = odata
            labels += read_labels(name, m)
            entries += [("CS", m["entry"], "$ovbgn"), ("CS", m["code_org"], "ovmain_")]
        open(os.path.join(outdir, name), "wb").write(code)
        open(os.path.join(outdir, f"{name}.data"), "wb").write(bytes(data))
        with open(os.path.join(outdir, f"{name}.labels"), "w") as f:
            f.write(f"# module {name} load_seg {LOAD_SEG:04x} dgroup {root['dgroup_para']:04x} "
                    f"code_size {len(code):04x}\n")
            seen = set()
            for seg, off, sym in entries:
                f.write(f"{seg} {off:04x} {sym} entry\n")
                seen.add((seg, off))
            for seg, off, sym, kind in sorted(labels):
                if (seg, off) not in seen:
                    f.write(f"{seg} {off:04x} {sym} {kind}\n")
                    seen.add((seg, off))
        print(f"{name}: code {len(code):#07x} bytes, {len(seen)} labels")


if __name__ == "__main__":
    main()
