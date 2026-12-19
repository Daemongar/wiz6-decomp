#!/usr/bin/env python3
"""Identify Aztec library functions (and the data they touch) in the split game modules.

Inputs:  build/split/      (from split.py)
         build/libref/*/   (from libref.py)
Outputs: build/labels/<MODULE>.sym   "CS|DS:offset name  ; how it was found"
         build/labels/report.txt

A library function matches if its bytes appear in a module with relocated
operands masked. Masks come from two sources:
  * bytes that differ between REFA.EXE and REFB.EXE (absolute code/data addresses)
  * rel16 call/jmp operands whose target is outside the function (link order differs)
After a match, each masked operand is resolved through the reference symbol
table to name the corresponding game address (data variables, callees).
"""
import json
import os
import re
import struct
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, ".."))
BUILD = os.path.join(ROOT, "build")
MIN_FIXED = 6        # minimum unmasked bytes for a match to count
MIN_FIXED_MULTI = 12 # ...and to accept a pattern that hits more than once


def load_exe(path):
    d = open(path, "rb").read()
    hdr = struct.unpack_from("<H", d, 8)[0] * 16
    ss = struct.unpack_from("<H", d, 14)[0]
    img = d[hdr:]
    return img[:ss * 16], ss


def load_sym(path, dgroup):
    code, data = {}, {}
    for line in open(path):
        a, n = line.split()
        s, o = (int(x, 16) for x in a.split(":"))
        (code if s == 0 else data if s == dgroup else {})[n] = o
    return code, data


def rel_branches(path, start, end):
    """(operand_offset, target) for rel16 call/jmp in file `path`[start:end], via objdump."""
    out = subprocess.run(
        ["objdump", "-D", "-b", "binary", "-m", "i8086",
         f"--start-address={start}", f"--stop-address={end}", path],
        capture_output=True, check=True).stdout.decode()
    res = []
    for line in out.splitlines():
        m = re.match(r"\s*([0-9a-f]+):\s+((?:[0-9a-f]{2} )+)\s*(\S+)\s+(\S+)?", line)
        if not m:
            continue
        addr, raw = int(m.group(1), 16), m.group(2).split()
        if raw[0] in ("e8", "e9") and len(raw) == 3:
            tgt = (addr + 3 + int(raw[2] + raw[1], 16)) & 0xFFFF
            res.append((addr + 1, tgt))
    return res


def name_at(table, addr):
    """Name for addr in {name: off}: exact (aliases joined by '/'), else nearest below + offset."""
    exact = sorted(n for n, o in table.items() if o == addr)
    if exact:
        return "/".join(exact)
    below = [(o, n) for n, o in table.items() if o < addr]
    if not below:
        return None
    o, n = max(below)
    return f"{n}+{addr - o:x}"


class Ref:
    def __init__(self, d):
        self.dir = d
        self.lib = os.path.basename(d)
        self.a, ssa = load_exe(os.path.join(d, "REFA.EXE"))
        self.b, ssb = load_exe(os.path.join(d, "REFB.EXE"))
        self.code, self.data = load_sym(os.path.join(d, "REFA.SYM"), ssa)
        self.codeb, self.datab = load_sym(os.path.join(d, "REFB.SYM"), ssb)
        cs = next(n for n in self.code if n in self.codeb and n not in ("_Corg_", "main_"))
        self.code_shift = self.codeb[cs] - self.code[cs]
        # data operands are DGROUP offsets: they move by the data padding
        ds = next(n for n in self.data if n in self.datab and n != "_Dorg_")
        self.data_shift = self.datab[ds] - self.data[ds]
        self.seg_shift = ssb - ssa   # segment-value operands (mov bp,dataseg)
        self.sym_mod = {s["name"]: s["module"] for s in json.load(open(os.path.join(d, "symbols.json")))}
        if self.lib == "C":   # startup symbols come from the C library modules
            self.sym_mod.update({n: "sbegin" for n in ("$begin", "_exit_", "$dbgentry") if n not in self.sym_mod})
        self.funcs = self._functions()

    def _functions(self):
        ordered = sorted((o, n) for n, o in self.code.items())
        cend = self.code.get("_Cend_", len(self.a))
        funcs = []
        tmp = tempfile.NamedTemporaryFile(suffix=".bin")
        tmp.write(self.a)
        tmp.flush()
        for i, (o, n) in enumerate(ordered):
            if n in ("_Corg_", "_Cend_", "main_"):
                continue
            end = next((o2 for o2, _ in ordered[i + 1:] if o2 > o), cend)
            if n not in self.sym_mod:      # only this library's own symbols
                continue
            body = self.a[o:end].rstrip(b"\0") or self.a[o:end]   # drop zero padding
            end = o + len(body)
            mask = bytearray(len(body))
            other = self.b[o + self.code_shift:end + self.code_shift]
            for k in range(len(body)):
                if body[k] != other[k]:
                    # find the 16-bit operand containing this byte
                    for w in (k, k - 1):
                        if 0 <= w and w + 1 < len(body):
                            va = body[w] | body[w + 1] << 8
                            vb = other[w] | other[w + 1] << 8
                            if (vb - va) & 0xFFFF in (self.code_shift, self.data_shift, self.seg_shift):
                                mask[w] = mask[w + 1] = 1
                                break
                    else:
                        mask[k] = 1
            for opnd, tgt in rel_branches(tmp.name, o, end):
                if not (o <= tgt < end):
                    mask[opnd - o] = mask[opnd - o + 1] = 2   # 2 = rel16 operand
            funcs.append(dict(name=n, off=o, body=bytes(body), mask=mask,
                              module=self.sym_mod.get(n, "?")))
        return funcs

    def resolve(self, value, kind):
        if kind == "data":
            return name_at(self.data, value) or name_at(self.code, value)
        return name_at(self.code, value)


def pattern(body, mask):
    return re.compile(b"".join(b"." if m else re.escape(bytes([c])) for c, m in zip(body, mask)), re.S)


def operands(ref, f, body, mask, code, h, gaddr):
    """Yield (kind, ref_name, game_seg, game_addr) for each masked operand of a match."""
    k = 0
    while k < len(body):
        if mask[k] and k + 1 < len(body) and mask[k + 1]:
            rv = body[k] | body[k + 1] << 8
            gv = code[h + k] | code[h + k + 1] << 8
            if mask[k] == 2:   # rel16 branch
                rt = (f["off"] + k + 2 + rv) & 0xFFFF
                gt = (gaddr + k + 2 + gv) & 0xFFFF
                yield "call", ref.resolve(rt, "code"), "CS", gt
            else:
                n = ref.resolve(rv, "data")
                yield "abs", n, ("DS" if n and n.split("+")[0].split("/")[0] in ref.data else "CS"), gv
            k += 2
        else:
            k += 1


def candidates(refs, code, corg):
    """All pattern hits: list of dict(ref, f, body, mask, h, gaddr, nhits)."""
    out = []
    for ref in refs:
        for f in ref.funcs:
            body, mask = f["body"], f["mask"]
            fixed = sum(1 for x in mask if not x)
            hits = [h.start() for h in pattern(body, mask).finditer(code)]
            if not hits and len(body) > 1:     # tolerate an alignment pad byte
                body, mask = body[:-1], mask[:-1]
                hits = [h.start() for h in pattern(body, mask).finditer(code)]
            if not hits or fixed < MIN_FIXED or (len(hits) > 1 and fixed < MIN_FIXED_MULTI):
                continue
            for h in hits:
                out.append(dict(ref=ref, f=f, body=body, mask=mask, h=h,
                                gaddr=corg + h, nhits=len(hits)))
    return out


def process(m, refs, known):
    """Match one module. `known` maps CS addr -> library name for resident code
    (used to validate the overlays' calls into the root)."""
    code = open(os.path.join(BUILD, "split", m["name"], "code.bin"), "rb").read()
    corg = m["code_org"]
    cands = candidates(refs, code, corg)
    strong = {c["gaddr"]: c["f"]["name"] for c in cands if c["nhits"] == 1}
    strong.update(known)

    accepted, rejected = [], []
    for c in cands:
        bad = None
        if c["nhits"] == 1:
            for kind, rn, seg, ga in operands(c["ref"], c["f"], c["body"], c["mask"], code, c["h"], c["gaddr"]):
                if kind == "call" and rn and "+" not in rn and ga in strong and strong[ga] != rn:
                    bad = f"calls {strong[ga]} where library calls {rn}"
                    break
        (rejected if bad else accepted).append((c, bad))

    labels = {}
    def add(seg, off, name, how, weak=False):
        cur = labels.get((seg, off))
        if cur is None or (cur[2] and not weak):
            labels[(seg, off)] = (name, how, weak)

    for c, _ in accepted:
        f = c["f"]
        mod = f["module"].split("\\")[-1]
        src = f"{mod.upper()}.O" if "\\" in f["module"] else f"{c['ref'].lib}.LIB({mod})"
        how = src + (" AMBIGUOUS" if c["nhits"] > 1 else "")
        add("CS", c["gaddr"], f["name"], how, weak=c["nhits"] > 1)
        if c["nhits"] > 1:
            continue
        for kind, rn, seg, ga in operands(c["ref"], f, c["body"], c["mask"], code, c["h"], c["gaddr"]):
            if rn and "+" not in rn:
                add(seg, ga, rn, f"ref from {f['name']}", weak=True)
    return code, accepted, rejected, labels


def main():
    split = json.load(open(os.path.join(BUILD, "split", "modules.json")))
    refs = [Ref(os.path.join(BUILD, "libref", d)) for d in sorted(os.listdir(os.path.join(BUILD, "libref")))
            if os.path.exists(os.path.join(BUILD, "libref", d, "REFA.EXE"))]
    outdir = os.path.join(BUILD, "labels")
    os.makedirs(outdir, exist_ok=True)
    report = []
    root_known = {}

    for m in split["modules"]:   # WROOT is first
        known = root_known if m["kind"] == "overlay" else {}
        code, accepted, rejected, labels = process(m, refs, known)
        if m["kind"] == "root":
            root_known = {off: n for (seg, off), (n, how, weak) in labels.items() if seg == "CS" and not weak}

        with open(os.path.join(outdir, f"{m['name']}.sym"), "w") as fh:
            for (seg, off), (n, how, weak) in sorted(labels.items()):
                fh.write(f"{seg}:{off:04x} {n:20s} ; {how}\n")
        uniq = [c for c, _ in accepted if c["nhits"] == 1]
        lib_bytes = sum(len(c["body"]) for c in uniq)
        code_used = m.get("code_used", m["code_size"])
        report.append(f"{m['name']:6}: {len(uniq):3d} library functions "
                      f"({lib_bytes:5d} of {code_used:5d} code bytes), "
                      f"{sum(1 for k in labels if k[0] == 'DS'):3d} data labels, "
                      f"{sum(1 for c, _ in accepted if c['nhits'] > 1)} ambiguous")
        if uniq:
            lo = min(c["gaddr"] for c in uniq)
            hi = max(c["gaddr"] + len(c["body"]) for c in uniq)
            report.append(f"        library code spans CS:{lo:04x}-{hi:04x}")
        for c, why in rejected:
            report.append(f"        rejected {c['f']['name']} at CS:{c['gaddr']:04x}: {why}")

    open(os.path.join(outdir, "report.txt"), "w").write("\n".join(report) + "\n")
    print("\n".join(report))


if __name__ == "__main__":
    main()
