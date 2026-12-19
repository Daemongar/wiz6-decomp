#!/usr/bin/env python3
"""Pseudo-C sketch of game functions, as a starting point for matching C.

    sketch.py MODULE ADDR|all [ADDR ...]

Runs each function's instructions symbolically, folding Aztec's address arithmetic,
argument pushes and register shuffling into expressions, and names globals and
struct fields from names.txt and include/*.h. Control flow stays as gotos.

Notation: aN = parameter at [bp+N]; vN = local at [bp-N] (hex); rN = result of a call;
(c) = sign-extended char (other byte loads are unsigned); "B " marks byte accesses that
no known field covers. Evaluation order is not shown; check dis.py when it matters.
"""
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, ".."))
sys.path.insert(0, HERE)
from cmatch import Names, module_images  # noqa: E402
from dis import function_starts  # noqa: E402
sys.path.pop(0)
del sys.modules["dis"]          # tools/dis.py hides the standard module

# ---------------------------------------------------------------- struct layouts
STRUCTS, GLOBALS = {}, {}
BASE = {"char": 1, "int": 2, "long": 4}


def tsize(t):
    kind = t[0]
    if kind == "arr":
        return t[2] * tsize(t[1])
    if kind == "ptr":
        return 2
    if kind == "struct":
        return STRUCTS[t[1]][0] if t[1] in STRUCTS else 1
    return BASE[t[1]]


def declarator(base, d):
    d = d.strip()
    ptr = d.startswith("*")
    d = d.lstrip("* ")
    m = re.match(r"(\w+)((?:\[[^\]]*\])*)$", d)
    if not m:
        return None, None
    t = ("ptr", base) if ptr else base
    for n in reversed(re.findall(r"\[([^\]]*)\]", m.group(2))):
        t = ("arr", t, int(n, 0) if n else 0)
    return m.group(1), t


def base_type(words):
    m = re.match(r"struct\s+(\w+)", words)
    if m:
        return ("struct", m.group(1))
    b = "long" if "long" in words else "char" if "char" in words else "int"
    return ("num", b, "unsigned" in words)


def parse_fields(body):
    fields, off = [], 0
    while body.strip():
        m = re.match(r"\s*struct\s*(\w*)\s*\{(.*?)\}\s*([^;]*);", body, re.S)
        if m:
            name = m.group(1) or f"_anon{len(STRUCTS)}"
            STRUCTS[name] = parse_fields(m.group(2))
            base, decls = ("struct", name), m.group(3)
        else:
            m = re.match(r"\s*((?:unsigned\s+|struct\s+\w+|char\b|int\b|long\b)+)\s*([^;]*?);", body, re.S)
            base, decls = base_type(m.group(1)), m.group(2)
        body = body[m.end():]
        for d in decls.split(","):
            n, t = declarator(base, d)
            fields.append((off, n, t))
            off += tsize(t)
    return off, fields


def load_headers():
    inc = os.path.join(ROOT, "include")
    for f in sorted(os.listdir(inc), key=lambda x: (x != "wiz.h", x)):
        if not f.endswith(".h"):
            continue
        s = re.sub(r"/\*.*?\*/", "", open(os.path.join(inc, f)).read(), flags=re.S)
        for m in re.finditer(r"^struct (\w+) \{([^\n]*)\};|^struct (\w+) \{(.*?)^\};", s, re.S | re.M):
            STRUCTS[m.group(1) or m.group(3)] = parse_fields(m.group(2) or m.group(4))
        for m in re.finditer(r"^extern ((?:unsigned |struct \w+|char|int|long)+)\s*([^;()]*);", s, re.M):
            for d in m.group(2).split(","):
                n, t = declarator(base_type(m.group(1)), d)
                if n:
                    GLOBALS[n] = t


# ---------------------------------------------------------------- expressions
class E:
    """Linear form: const + sum(coef * atom)."""

    def __init__(self, const=0, terms=None):
        self.c, self.t = const, {k: v for k, v in (terms or {}).items() if v}

    def __add__(self, o):
        t = dict(self.t)
        for k, v in o.t.items():
            t[k] = t.get(k, 0) + v
        return E(self.c + o.c, t)

    def scale(self, n):
        return E(self.c * n, {k: v * n for k, v in self.t.items()})

    def isconst(self):
        return not self.t

    def key(self):
        return (self.c & 0xffff, tuple(sorted(self.t.items())))

    def __str__(self):
        c = ((self.c + 0x8000) & 0xffff) - 0x8000
        if not self.t:
            return str(c) if abs(c) < 10 else hex(c)
        out = ""
        for k, v in sorted(self.t.items(), key=lambda kv: kv[1] < 0):
            a = k if abs(v) == 1 else f"{k}*{abs(v) if abs(v) < 10 else hex(abs(v))}"
            out += ("-" if v < 0 else "+" if out else "") + a
        if c:
            out += ("+" if c > 0 else "-") + (str(abs(c)) if abs(c) < 10 else hex(abs(c)))
        return out


def atom(s):
    return E(0, {s: 1})


def par(e):
    s = str(e)
    return s if re.fullmatch(r"[\w.\->\[\]]+|\w+\(.*\)", s) and not re.search(r"[+\-](?!>)", re.sub(r"\[.*?\]", "", s)) else f"({s})"


# ---------------------------------------------------------------- one function
REG16 = ("ax", "bx", "cx", "dx", "si", "di")


class Sketch:
    def __init__(self, module):
        self.module = module
        self.names = Names(module)
        self.code, self.data = module_images(module)
        self.starts = sorted(set(function_starts(module))
                             | {o for s, o in self.names.by_name.values() if s == "CS"})
        self.cs, self.ds = {}, {}
        for n, (seg, off) in self.names.by_name.items():
            (self.cs if seg == "CS" else self.ds).setdefault(off, n)
        self.gtypes = {}          # address -> (name, type)
        for n, t in GLOBALS.items():
            loc = self.names.lookup(n)
            if loc and loc[0] == "DS":
                self.gtypes[loc[1]] = (n, t)
        known = sorted(set(self.gtypes) | set(self.ds))
        self.gend = {a: next((k for k in known if k > a), 0x10000) for a in self.gtypes}
        self.ptrtype = {}         # atom text -> struct it points to

    # ---- naming memory
    def field(self, t, off, terms):
        """(text, type) of offset off + terms inside type t."""
        out = ""
        for _ in range(12):
            if t[0] == "struct" and t[1] in STRUCTS:
                size, fields = STRUCTS[t[1]]
                best = [f for f in fields if f[0] <= off and (off < f[0] + max(tsize(f[2]), 1))]
                if not best:
                    break
                o, n, ft = best[-1]
                out, off, t = out + "." + n, off - o, ft
            elif t[0] == "arr":
                es = tsize(t[1])
                idx = E(0, {k: v // es for k, v in terms.items() if v % es == 0 and abs(v) >= es})
                rest = {k: v for k, v in terms.items() if k not in idx.t}
                q = off // es
                if t[2] and not idx.t:
                    q = min(q, t[2] - 1)
                idx.c = q
                out += f"[{idx}]"
                off, terms, t = off - q * es, rest, t[1]
            else:
                break
        return (out, t) if off == 0 and not terms else (None, None)

    def lvalue(self, e, size):
        c = e.c & 0xffff
        if "bp" in e.t:
            off = ((e.c + 0x8000) & 0xffff) - 0x8000
            rest = E(0, {k: v for k, v in e.t.items() if k != "bp"})
            n = f"a{off:x}" if off > 0 else f"v{-off:x}"
            return (f"{n}[{rest}]" if rest.t else n), None
        if not e.t:
            if c in self.gtypes and self.gtypes[c][1][0] in ("num", "ptr"):
                return self.gtypes[c][0], self.gtypes[c][1]
        # pointer atoms with a known type
        for k, v in e.t.items():
            if v == 1 and k in self.ptrtype:
                rest = {a: b for a, b in e.t.items() if a != k}
                off = ((e.c + 0x8000) & 0xffff) - 0x8000
                f, t = self.field(("arr", self.ptrtype[k], 0), off, rest)
                if f:
                    f = "->" + f[4:] if f.startswith("[0].") else f
                    return k + f, t
        # global arrays and structs
        best = None
        for a, (n, t) in self.gtypes.items():
            if a <= c and t[0] in ("arr", "struct") and c - a < (tsize(t) or (0xa20 if n == "party" else self.gend[a] - a)):
                f, ft = self.field(t, c - a, dict(e.t))
                if f and (best is None or a > best[0]):
                    best = (a, n + f, ft)
        if best:
            return best[1], best[2]
        base = self.ds.get(c) or f"dat_{c:04x}"
        rest = E(0, e.t)
        if not e.t:
            return ("B " if size == 1 and c not in self.ds else "") + base, None
        if any(v == 1 for v in e.t.values()) and c < 0x200 and not (len(e.t) == 1 and c >= 0x40):
            return ("B " if size == 1 else "") + f"*({e})", None
        return ("B " if size == 1 else "") + f"{base}[{rest}]", None

    def address(self, e):
        """Text for an address used as a value."""
        if "bp" in e.t:
            return "&" + self.lvalue(e, 2)[0]
        c = e.c & 0xffff
        if c >= 0x5800:
            return str(e)
        if e.t and not any(k in self.ptrtype for k in e.t) and c < 0x40e:
            return str(e)
        if e.t and any(k in self.ptrtype for k in e.t) or c >= 0x3300 or (c in self.gtypes):
            n, t = self.lvalue(e, 2)
            if t or e.t:
                return "&" + n
            if c in self.ds or c in self.gtypes:
                return "&" + n
        return str(e)

    # ---- decoding
    def instrs(self, a, end):
        tmp = os.path.join(ROOT, "build", f"_sk{os.getpid()}.bin")
        open(tmp, "wb").write(self.code)
        out = subprocess.run(["objdump", "-D", "-b", "binary", "-m", "i8086", "-M", "intel",
                              f"--start-address={a}", f"--stop-address={end}", tmp],
                             capture_output=True, text=True).stdout
        os.unlink(tmp)
        rows = []
        for line in out.splitlines():
            m = re.match(r"\s*([0-9a-f]+):\s+(?:[0-9a-f]{2} )+\s*(.*)", line)
            if m and m.group(2):
                t = " ".join(m.group(2).split())
                op, _, args = t.partition(" ")
                if op in ("rep", "repnz"):
                    op, args = " ".join(t.split()[:2]), ""
                rows.append([int(m.group(1), 16), op, [x.strip() for x in args.split(",")] if args else []])
        return rows

    def decode(self, a, end):
        """Instructions, skipping switch tables in the code.
        tables: jump address -> {case: target}; the key None is the default."""
        rows, pos, tables = [], a, {}
        for t0, t1, jmp, cases in sorted(self.find_tables(a, end), key=lambda x: x[0]):
            if t0 >= pos:
                rows += self.instrs(pos, t0)
                pos = t1
            tables[jmp] = cases
        return rows + self.instrs(pos, end), tables

    def find_tables(self, a, end):
        """The two kinds of switch table: dense (cmp ax,N; jae; xchg bx,ax; shl bx,1;
        jmp cs:[bx+T]) and sparse (repnz scasw over N-1 values, then N targets)."""
        c, out = self.code, []
        w = lambda i: c[i] | c[i + 1] << 8
        for i in range(a, end - 5):
            if c[i:i + 3] == b"\x2e\xff\xa7" and c[i - 8] == 0x3d and c[i - 5] == 0x73:
                t, n = w(i + 3), w(i - 7)
                if a <= t < end:
                    out.append((t, t + 2 * n, i, {k: w(t + 2 * k) for k in range(n)}))
            if c[i:i + 3] == b"\xfc\xf2\xaf" and c[i - 6] == 0xbf and c[i - 3] == 0xb9:
                t, n = w(i - 5), w(i - 2)
                j = next(k for k in range(i, i + 20) if c[k:k + 2] == b"\xff\xe1")
                cases = {w(t + 2 * k): w(t + 2 * (n - 1 + k)) for k in range(n - 1)}
                cases[None] = w(t + 2 * (2 * n - 2))
                out.append((t, t + 4 * n - 2, j, cases))
        return out

    # ---- execution
    def run(self, a):
        end = next((s for s in self.starts if s > a), len(self.code))
        rows, tables = self.decode(a, end)
        self.rows = rows
        self.ptrtype = {}
        index = {r[0]: i for i, r in enumerate(rows)}
        targets = {}
        for r in rows:
            if r[1].startswith("j") and r[2] and re.fullmatch(r"0x[0-9a-f]+", r[2][0]):
                targets.setdefault(int(r[2][0], 16), []).append(r[0])
        for j, t in tables.items():
            for x in t.values():
                targets.setdefault(x, []).append(j)
        st = {r: atom(r) for r in REG16}
        st["bp"] = atom("bp")
        stack, out, calls = [], [], 0
        pending, cmp_ = {}, ("?", "?")
        name = self.cs.get(a, f"sub_{a:04x}")
        dead = False

        livein = liveness(rows, index, tables)

        def live(i, reg):
            """Is reg read before being written from instruction i on?"""
            return i < len(rows) and reg in livein[i]

        def emit(s):
            out.append("\t" + s)

        def mem(x):
            m = re.fullmatch(r"(WORD|BYTE) PTR (?:[a-z]s:)?(?:\[(.*)\]|(0x[0-9a-f]+))", x) or \
                re.fullmatch(r"()(?:[a-z]s:)?(?:\[(.*)\]|(0x[0-9a-f]+))", x)
            size = 1 if m.group(1) == "BYTE" else 2
            if m.group(3):
                return E(int(m.group(3), 16)), size
            e = E()
            for sg, p in re.findall(r"([+-]?)([^+-]+)", m.group(2)):
                v = st[p] if p in st else E(int(p, 16))
                e = e + (v.scale(-1) if sg == "-" else v)
            return e, size

        def ismem(x):
            return "[" in x or "ds:" in x or " PTR" in x

        def load(e, size):
            n, t = self.lvalue(e, size)
            if t and t[0] == "ptr" and t[1][0] == "struct":
                self.ptrtype[n] = t[1]
            return atom(n)

        def get(x, size=2):
            if ismem(x):
                e, s = mem(x)
                return load(e, 1 if size == 1 else s)
            if x in st:
                return st[x]
            lo = {"al": "ax", "bl": "bx", "cl": "cx", "dl": "dx"}.get(x)
            if lo:
                return st[lo]
            if re.fullmatch(r"0x[0-9a-f]+", x):
                return E(int(x, 16))
            return atom(x)

        def val(e):
            return self.address(e) if not e.isconst() or (0x3300 <= e.c < 0x5800) else str(e)

        def setmem(x, e, size, op="="):
            m, s = mem(x)
            n, t = self.lvalue(m, 1 if size == 1 else s)
            if op == "=" and "bp" in m.t and len(m.t) == 1:
                k = [p for p in e.t if p in self.ptrtype and e.t[p] == 1]
                self.ptrtype.pop(n, None)
                if k:
                    rest = {p: v for p, v in e.t.items() if p != k[0]}
                    f, ft = self.field(("arr", self.ptrtype[k[0]], 0), e.c, rest)
                    if ft and ft[0] == "struct":
                        self.ptrtype[n] = ft
                elif (e.c & 0xffff) in self.gtypes and e.t:
                    f, ft = self.field(self.gtypes[e.c & 0xffff][1], 0, dict(e.t))
                    if ft and ft[0] == "struct":
                        self.ptrtype[n] = ft
            emit(f"{n} {op} {val(e)};")
            for r in REG16:                       # registers holding the old value
                if any(re.search(rf"(?<![\w.>]){re.escape(n)}(?![\w\[])", k) for k in st[r].t):
                    st[r] = E(st[r].c, {re.sub(rf"(?<![\w.>]){re.escape(n)}(?![\w\[])", f"old({n})", k): v
                                        for k, v in st[r].t.items()})

        def flush(tgt, src):
            """Before leaving for label tgt: pin registers it reads, if several paths meet."""
            if tgt not in index:
                return []
            i = index[tgt]
            prev = rows[i - 1] if i else None
            fall = prev is not None and prev[1] not in ("jmp", "ret")
            npred = len(targets.get(tgt, [])) + (1 if fall else 0)
            if npred <= 1:
                pending[tgt] = {r: st[r] for r in st}
                return []
            s = []
            k = i
            while k < len(rows) and (rows[k][1] == "pop" or rows[k][1:] == ["mov", ["sp", "bp"]]):
                k += 1
            if k < len(rows) and rows[k][1] == "ret":
                j = index.get(src, i) - 1 if src else i - 1
                if j >= 0 and (rows[j][1] == "call" or rows[j][2][:1] in (["ax"], ["al"])):
                    s.append(f"ax = {val(st['ax'])};")
            for r in REG16:
                if live(i, r):
                    if str(st[r]) != r:
                        s.append(f"{r} = {val(st[r])};")
            pending[tgt] = None
            return s

        for i, (ad, op, args) in enumerate(rows):
            if ad in targets:
                if not dead:
                    for s in flush(ad, None):
                        emit(s)
                p = pending.get(ad)
                st = {**{r: atom(r) for r in REG16}, "bp": atom("bp")} if not p else dict(p)
                out.append(f"L{ad:04x}:")
                dead = False
            if op in ("push", "pop") and i < 6 and args[0] in ("bp", "si", "di"):
                continue
            if op == "mov" and args[0] in ("sp", "bp") and args[1] in ("sp", "bp"):
                continue
            if args and args[-1] == "es" or op == "push" and args == ["es"]:
                continue
            if op == "push":
                stack.append(get(args[0]))
            elif op == "pop":
                if args[0] in ("bp",):
                    continue
                v = stack.pop() if stack else atom("pop")
                if args[0] in ("si", "di") and any(r[1] == "ret" for r in rows[i:i + 4]):
                    continue
                st[args[0]] = v
            elif op in ("mov", "lea") and len(args) == 2:
                d, s = args
                if op == "lea":
                    e, _ = mem(s)
                    st[d] = e
                elif ismem(d):
                    setmem(d, get(s), 1 if s in ("al", "bl", "cl", "dl") else 2)
                elif d in ("al", "bl", "cl", "dl"):
                    st[{"al": "ax", "bl": "bx", "cl": "cx", "dl": "dx"}[d]] = get(s, 1)
                elif d in ("es", "ds", "ss"):
                    pass
                else:
                    st[d] = get(s) if s not in ("ds", "ss", "es") else atom(s)
            elif op == "sub" and args == ["ah", "ah"]:
                pass
            elif op == "cbw":
                st["ax"] = atom("(c)" + str(st["ax"]))
            elif op == "cwd":
                pass
            elif op in ("inc", "dec"):
                k = 1 if op == "inc" else -1
                if ismem(args[0]):
                    n = self.lvalue(*mem(args[0]))[0]
                    setmem(args[0], E(1), mem(args[0])[1], "+=" if k > 0 else "-=")
                    cmp_ = (n, "0")
                else:
                    r = {"al": "ax"}.get(args[0], args[0])
                    if r in ("si", "di") and st[r].t == {r: 1}:
                        emit(f"{r}{'++' if k > 0 else '--'};")
                    else:
                        st[r] = st[r] + E(k)
                    cmp_ = (str(st[r]), "0")
            elif op in ("add", "sub") and args[0] == "sp":
                n = int(args[1], 16)
                if n < 0x8000 and op == "add":
                    del stack[len(stack) - min(len(stack), n // 2):]
                elif i < 5:
                    out.append(f"\t/* frame {0x10000 - n:#x} */")
            elif op in ("add", "sub"):
                k = 1 if op == "add" else -1
                if op == "sub" and args[0] == args[1]:
                    st[{"al": "ax"}.get(args[0], args[0])] = E()
                elif ismem(args[0]):
                    setmem(args[0], get(args[1]), mem(args[0])[1], op == "add" and "+=" or "-=")
                else:
                    r = {"al": "ax", "cl": "cx", "dl": "dx", "bl": "bx"}.get(args[0], args[0])
                    if r in st:
                        st[r] = st[r] + get(args[1], 1 if args[0] == "al" else 2).scale(k)
                        cmp_ = (str(st[r]), "0")
            elif op == "shl" and args[0] in st:
                n = 1 if args[1] == "1" or args[1] == "0x1" else st["cx"].c if st["cx"].isconst() else None
                st[args[0]] = st[args[0]].scale(1 << n) if n is not None else atom(f"({st[args[0]]} << {st['cx']})")
            elif op in ("sar", "shr") and args[0] in st:
                n = "1" if args[1] == "1" else str(st["cx"])
                st[args[0]] = atom(f"({st[args[0]]} >> {n})")
            elif op == "neg" and args[0] in st:
                st[args[0]] = st[args[0]].scale(-1)
            elif op in ("and", "or", "xor") and args[0] in st:
                sym = {"and": "&", "or": "|", "xor": "^"}[op]
                st[args[0]] = E() if op == "xor" and args[0] == args[1] else atom(f"({st[args[0]]} {sym} {get(args[1])})")
            elif op in ("and", "or", "xor") and ismem(args[0]):
                setmem(args[0], get(args[1]), mem(args[0])[1], {"and": "&=", "or": "|=", "xor": "^="}[op])
            elif op in ("imul", "mul"):
                a1, b1 = st["ax"], get(args[0])
                st["ax"] = b1.scale(a1.c) if a1.isconst() else a1.scale(b1.c) if b1.isconst() else atom(f"{par(a1)}*{par(b1)}")
                st["dx"] = atom("dx")
            elif op in ("idiv", "div"):
                a1, b1 = par(st["ax"]), par(get(args[0]))
                st["ax"], st["dx"] = atom(f"({a1}/{b1})"), atom(f"({a1}%{b1})")
            elif op == "xchg" and args in (["al", "ah"], ["ah", "al"]):
                nxt = rows[i + 1] if i + 1 < len(rows) else None
                if nxt and nxt[1] == "sub" and nxt[2] == ["al", "al"]:
                    st["ax"] = st["ax"].scale(256)
                    rows[i + 1][1:] = ["nop", []]
                else:
                    st["ax"] = atom(f"swap({st['ax']})")
            elif op == "xchg" and "bx" in args and "ax" in args:
                st["bx"], st["ax"] = st["ax"], st["bx"]
            elif op == "cmp" or op == "test":
                size = 1 if args[0] in ("al", "bl", "cl", "dl") or "BYTE" in args[0] else 2
                l, r = get(args[0], size), get(args[1], size)
                if op == "test":
                    cmp_ = (str(l), "0") if args[0] == args[1] else (f"({l} & {r})", "0")
                else:
                    cmp_ = (val(l), val(r) if not r.isconst() or r.c < 0x3300 or r.c > 0x8000 else str(r))
            elif op == "call":
                t = int(args[0], 16) if args[0].startswith("0x") else None
                n = self.cs.get(t, f"sub_{t:04x}") if t is not None else args[0]
                if n in ("$ldv", "$lmd", "$uldv"):     # dx:ax by bx:cx
                    st["ax"] = atom(f"((long){par(st['ax'])}{'%' if n == '$lmd' else '/'}{par(st['cx'])})")
                    st["dx"] = atom("hi")
                    st["bx"] = st["cx"] = atom("?")
                    continue
                nargs, nx = 0, rows[i + 1] if i + 1 < len(rows) else None
                if nx and nx[1] == "add" and nx[2][0] == "sp" and int(nx[2][1], 16) < 0x100:
                    nargs = int(nx[2][1], 16) // 2
                else:
                    j = i + 1
                    while j < len(rows) and rows[j][1] == "pop" and rows[j][2] == ["cx"] and nargs < 2:
                        nargs, j = nargs + 1, j + 1
                av = [stack[-1 - k] if k < len(stack) else atom("?") for k in range(nargs)]
                calls += 1
                used = live(i + 1, "ax")
                emit((f"r{calls} = " if used else "") + f"{n}({', '.join(val(x) for x in av)});")
                st["ax"] = atom(f"r{calls}")
                for r in ("bx", "cx", "dx"):
                    st[r] = atom(r)
            elif op == "jmp":
                if args and re.fullmatch(r"0x[0-9a-f]+", args[0]):
                    t = int(args[0], 16)
                    for s in flush(t, ad):
                        emit(s)
                    emit(f"goto L{t:04x};")
                elif ad in tables:
                    if args[0] == "cx":
                        v = st["ax"]
                    else:
                        v = E(st["bx"].c // 2, {k: x // 2 for k, x in st["bx"].t.items()})
                    emit(f"switch ({v})")
                    emit("   " + " ".join(f"{'default' if k is None else k if k < 10 else hex(k)}:L{x:04x}"
                                          for k, x in tables[ad].items()))
                else:
                    emit("jmp " + ",".join(args))
                dead = True
            elif op.startswith("j") and args:
                t = int(args[0], 16)
                sym = {"je": "==", "jne": "!=", "jl": "<", "jle": "<=", "jg": ">", "jge": ">=",
                       "jb": "<u", "jbe": "<=u", "ja": ">u", "jae": ">=u"}.get(op, op)
                pre = " ".join(flush(t, ad))
                emit(f"if ({cmp_[0]} {sym} {cmp_[1]}) " + (f"{{ {pre} goto L{t:04x}; }}" if pre else f"goto L{t:04x};"))
            elif op == "ret":
                emit(f"return {val(st['ax'])};" if str(st["ax"]) not in ("ax",) else "return;")
                dead = True
            elif op == "rep movs":
                emit(f"copy({val(st['di'])}, {val(st['si'])}, {st['cx'].scale(2)});")
            elif op == "movs":
                emit(f"movsw({val(st['di'])}, {val(st['si'])});")
            elif op in ("nop", "cld", "repnz scas") or op in ("push", "pop") and args[0] == "es":
                pass
            else:
                emit(f"asm {op} {','.join(args)};")
        return f"{name}  /* {self.module} CS:{a:04x}-{end:04x}, {end - a} bytes */\n" + tidy(out) + "\n"


def liveness(rows, index, tables):
    """Registers live before each instruction (backward dataflow over 16-bit registers)."""
    low = {"al": "ax", "ah": "ax", "bl": "bx", "bh": "bx", "cl": "cx", "ch": "cx", "dl": "dx", "dh": "dx"}

    def regs(text):
        return {low.get(x, x) for x in re.findall(r"\b([abcd][xlh]|si|di)\b", text)}

    use, kill, succ = [], [], []
    for i, (ad, op, args) in enumerate(rows):
        u, k, nx = regs(" ".join(args)), set(), [i + 1]
        if op in ("mov", "lea"):
            d = regs(args[0]) if re.fullmatch(r"\w\w", args[0]) else set()
            u, k = regs(args[1]) | (regs(args[0]) - d), d
        elif op == "pop":
            u, k = set(), regs(args[0])
        elif op == "push" and i < 6 and args[0] in ("si", "di"):
            u = set()
        elif op in ("sub", "xor") and len(args) == 2 and args[0] == args[1]:
            u, k = ({"ax"}, set()) if args[0] == "ah" else (set(), regs(args[0]))
        elif op == "cwd":
            u, k = {"ax"}, {"dx"}
        elif op == "cbw":
            u = {"ax"}
        elif op in ("imul", "mul"):
            u, k = u | {"ax"}, {"dx"}
        elif op in ("idiv", "div"):
            u |= {"ax"}
        elif op == "call":
            u, k = u, {"ax", "bx", "cx", "dx"}
        elif op == "ret":
            nx = []
        elif op.startswith("rep") or op == "movs":
            u |= {"si", "di"} | ({"cx"} if op != "movs" else set())
        elif op.startswith("j"):
            t = index.get(int(args[0], 16)) if args and re.fullmatch(r"0x[0-9a-f]+", args[0]) else None
            if op == "jmp":
                nx = [t] if t is not None else [index[x] for x in tables.get(ad, {}).values() if x in index]
            elif t is not None:
                nx.append(t)
        use.append(u)
        kill.append(k)
        succ.append(nx)
    n = len(rows)
    livein, changed = [set() for _ in range(n + 1)], True
    while changed:
        changed = False
        for i in range(n - 1, -1, -1):
            new = use[i] | (set().union(*(livein[j] for j in succ[i])) - kill[i] if succ[i] else set())
            if new != livein[i]:
                livein[i], changed = new, True
    return livein


def tidy(out):
    """Invert `if (c) goto X; goto Y; X:` and drop labels nobody uses."""
    inv = {"==": "!=", "!=": "==", "<": ">=", ">=": "<", ">": "<=", "<=": ">",
           "<u": ">=u", ">=u": "<u", ">u": "<=u", "<=u": ">u"}
    i = 0
    while i + 2 < len(out):
        m = re.fullmatch(r"\tif \((.*) (==|!=|<=?u?|>=?u?) (.*)\) goto (L\w+);", out[i])
        if m and re.fullmatch(r"\tgoto L\w+;", out[i + 1]) and out[i + 2] == m.group(4) + ":":
            out[i] = f"\tif ({m.group(1)} {inv[m.group(2)]} {m.group(3)}) {out[i + 1].strip()}"
            del out[i + 1]
        i += 1
    used = set(re.findall(r"\bL[0-9a-f]{4}\b", "\n".join(x for x in out if not x.endswith(":") or "\t" in x)))
    out = [x for x in out if x.startswith("\t") or x[:-1] in used]
    return re.sub(r" ([<>]=?)u ", r" \1 ", "\n".join(out))


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    load_headers()
    sk = Sketch(sys.argv[1].upper())
    addrs = [s for s in sk.starts if s >= 0x4572] if sys.argv[2] == "all" else [int(x, 16) for x in sys.argv[2:]]
    for a in addrs:
        print(sk.run(a))


if __name__ == "__main__":
    main()
