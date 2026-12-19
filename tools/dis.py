#!/usr/bin/env python3
"""Disassemble game functions with known names filled in.

    dis.py MODULE ADDR [ADDR ...]     e.g. dis.py WROOT 0d26
    dis.py MODULE ADDR -c             also print Ghidra's decompilation

A function runs from ADDR to the next function start Ghidra found.
"""
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, ".."))
sys.path.insert(0, HERE)
from cmatch import Names, module_images  # noqa: E402

BUILD = os.path.join(ROOT, "build")


def function_starts(module):
    starts = set()
    for mod in dict.fromkeys(["WROOT", module]):
        path = os.path.join(BUILD, "ghidra", "decomp", f"{mod}.c")
        starts |= {int(a, 16) for a in re.findall(r"^/\* 1000:([0-9a-f]{4}) \*/", open(path).read(), re.M)}
    return sorted(starts)


def decomp_of(module, addr):
    mod = "WROOT" if addr < 0x4572 else module
    s = open(os.path.join(BUILD, "ghidra", "decomp", f"{mod}.c")).read()
    m = re.search(rf"^/\* 1000:{addr:04x} \*/\n(.*?)(?=^/\* 1000:|\Z)", s, re.S | re.M)
    return m.group(1).strip() if m else "(no decompilation)"


def main():
    module = sys.argv[1].upper()
    show_c = "-c" in sys.argv
    addrs = [int(a, 16) for a in sys.argv[2:] if a != "-c"]
    names = Names(module)
    by_addr = {}
    for n, (seg, off) in names.by_name.items():
        by_addr.setdefault((seg, off), n)
    code, _ = module_images(module)
    starts = function_starts(module)
    tmp = os.path.join(BUILD, "cmatch", f"_dis{os.getpid()}.bin")   # several may run at once
    os.makedirs(os.path.dirname(tmp), exist_ok=True)
    open(tmp, "wb").write(code)

    for a in addrs:
        end = next((s for s in starts if s > a), len(code))
        print(f"== {module} CS:{a:04x}-{end:04x} {by_addr.get(('CS', a), '')} ({end - a} bytes)")
        out = subprocess.run(["objdump", "-D", "-b", "binary", "-m", "i8086", "-M", "intel",
                              f"--start-address={a}", f"--stop-address={end}", tmp],
                             capture_output=True, text=True).stdout
        for line in out.splitlines():
            m = re.match(r"\s*([0-9a-f]+):\s+(?:[0-9a-f]{2} )+\s*(.*)", line)
            if not m:
                continue
            ins = " ".join(m.group(2).split())
            notes = []
            mc = re.search(r"\b(call|jmp)\s+0x([0-9a-f]+)$", ins)
            if mc and mc.group(1) == "call":
                t = int(mc.group(2), 16)
                notes.append(by_addr.get(("CS", t), f"sub_{t:04x}"))
            for v in re.findall(r"(?:ds:|\[|,|\bWORD PTR |\bBYTE PTR )0x([0-9a-f]{3,4})\b", ins):
                n = by_addr.get(("DS", int(v, 16)))
                if n:
                    notes.append(n)
            note = ("    ; " + ", ".join(notes)) if notes else ""
            print(f"  {int(m.group(1), 16):04x}  {ins}{note}")
        if show_c:
            print("-- ghidra:")
            print(decomp_of(module, a))
        print()
    os.remove(tmp)


if __name__ == "__main__":
    main()
