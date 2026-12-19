#!/usr/bin/env python3
"""Find functions of one overlay that also occur in others, to copy their C.

    shared.py MODULE                           closest function elsewhere, for each function
    shared.py MODULE MOD:ADDR:ADDR ...         how addresses differ: MOD's function at the
                                               first ADDR against MODULE's at the second

The first form prints a similarity from 0 to 1; 1.000 = the same instructions, addresses
aside. The second prints OLD>NEW for each code and data address, ready for search and
replace in the copied C.
"""
import difflib
import os
import re
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from cmatch import Names, module_images  # noqa: E402
from dis import function_starts  # noqa: E402

MODULES = "WBASE WDOPT WINIT WMAZE WMELE WMEXE WMNPC WPCMK WPCVW WPOPS WTREA".split()
ORG = 0x4572


def own(v):
    """An address in the overlay's own code or data."""
    return ORG <= int(v, 16) < 0xE000


def functions(module):
    """{address: (label, [(masked instruction, [addresses])])}"""
    code, _ = module_images(module)
    starts = [a for a in function_starts(module) if a >= ORG]
    names = {off: n for n, (seg, off) in Names(module).by_name.items() if seg == "CS"}
    with tempfile.NamedTemporaryFile() as f:
        f.write(code)
        f.flush()
        procs = [subprocess.Popen(
            ["objdump", "-D", "-b", "binary", "-m", "i8086", "-M", "intel", f"--start-address={a}",
             f"--stop-address={b}", f.name], stdout=subprocess.PIPE, text=True)
            for a, b in zip(starts, starts[1:] + [len(code)])]
        texts = [p.communicate()[0] for p in procs]
    out = {}
    for a, text in zip(starts, texts):
        ins = []
        for m in re.finditer(r"^\s*[0-9a-f]+:\s+(?:[0-9a-f]{2} )+\s*(.*)$", text, re.M):
            t = " ".join(m.group(1).split())
            if not t:
                continue
            if re.match(r"(j\w+|loop\w*) ", t):
                t = t.split()[0]
            addrs = [v for v in re.findall(r"0x([0-9a-f]{4})\b", t) if own(v)]
            ins.append((re.sub(r"0x([0-9a-f]{4})\b", lambda k: "ADDR" if own(k.group(1)) else k.group(0), t),
                        addrs))
        out[a] = (f"{module} {a:04x} {names.get(a, '')}", ins)
    return out


def closest(module):
    mine = functions(module)
    others = [(label, [t for t, _ in ins])
              for m in MODULES if m != module for label, ins in functions(m).values()]
    for label, ins in mine.values():
        a = [t for t, _ in ins]
        best = (0, "")
        for label2, b in others:
            if abs(len(a) - len(b)) > 0.4 * max(len(a), len(b)):
                continue
            sm = difflib.SequenceMatcher(None, a, b, False)
            if sm.real_quick_ratio() <= best[0] or sm.quick_ratio() <= best[0]:
                continue
            best = max(best, (sm.ratio(), label2))
            if best[0] == 1:
                break
        print(f"{label:<30} {best[0]:.3f} {best[1]}")


def address_map(module, specs):
    mine, cache = functions(module), {}
    for spec in specs:
        mod, old, new = spec.split(":")
        other = cache.setdefault(mod, None) or functions(mod)
        cache[mod] = other
        a, b = other[int(old, 16)][1], mine[int(new, 16)][1]
        pairs = set()
        sm = difflib.SequenceMatcher(None, [t for t, _ in a], [t for t, _ in b], False)
        for i, j, n in sm.get_matching_blocks():
            for k in range(n):
                pairs |= set(zip(a[i + k][1], b[j + k][1]))
        print(spec, " ".join(f"{x}>{y}" for x, y in sorted(pairs) if x != y))


if __name__ == "__main__":
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    if len(sys.argv) == 2:
        closest(sys.argv[1].upper())
    else:
        address_map(sys.argv[1].upper(), sys.argv[2:])
