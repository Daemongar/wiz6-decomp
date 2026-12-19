#!/usr/bin/env python3
"""Show the game's data: SCENARIO.DBS records, maps, characters and saved games.

    data.py KIND [N | N-M ...]      records of one kind (all of them by default)
    data.py find TEXT               items, monsters and people by name
    data.py map N                   a map drawn as text (0-15)
    data.py chars                   the characters in PCFILE.DBS
    data.py save FILE               a saved game (SAVEGAME.DBS, NEWGAME.DBS)
    data.py check                   check that the layouts fit the files exactly

KIND is one of: exp items maps events monsters people scripts chests pics sounds.
Fields that are zero are left out; -a shows them. Numbers are decimal. Field names and
layouts come from the structs in include/, where the comments explain them.

Needs your own copy of the game files: $WIZ6, or the GOG folder under ~/Games.
"""
import os
import re
import signal
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from msg import Messages, load  # noqa: E402

INCLUDE = os.path.join(HERE, "..", "include")

# db_io type: (kind, struct in include/)
KINDS = [("exp", None), ("items", "itemrec"), ("maps", "maze"), ("events", "mevents"),
         ("monsters", "monster"), ("people", "npc"), ("scripts", None), ("chests", "chest"),
         ("pics", "picslot"), ("sounds", "sound")]


class Struct:
    """A C struct read from a header: fields of (name, type, dims), type being a struct
    code or another Struct. decode gives a dict of numbers, lists and dicts."""

    def __init__(self, name, fields):
        self.name, self.fields = name, fields
        self.size = sum(size_of(t) * count(d) for _, t, d in fields)

    def decode(self, data, at=0):
        out = {}
        for name, typ, dims in self.fields:
            n, size = count(dims), size_of(typ)
            vals = [typ.decode(data, at + i * size) if isinstance(typ, Struct)
                    else struct.unpack_from("<" + typ, data, at + i * size)[0] for i in range(n)]
            out[name] = nest(vals, dims)
            at += n * size
        return out

    def encode(self, rec):
        out = b""
        for name, typ, dims in self.fields:
            for v in flat(rec[name], len(dims)):
                out += typ.encode(v) if isinstance(typ, Struct) else struct.pack("<" + typ, v)
        return out


def size_of(typ):
    return typ.size if isinstance(typ, Struct) else struct.calcsize("<" + typ)


def count(dims):
    n = 1
    for d in dims:
        n *= d
    return n


def nest(vals, dims):
    if not dims:
        return vals[0]
    if len(dims) == 1:
        return vals
    step = count(dims[1:])
    return [nest(vals[i * step:(i + 1) * step], dims[1:]) for i in range(dims[0])]


def flat(val, depth):
    if depth == 0:
        return [val]
    return [x for v in val for x in flat(v, depth - 1)]


CODES = {"char": "b", "unsigned char": "B", "int": "h", "unsigned int": "H", "long": "i"}


def read_structs():
    structs = {}

    def fields(text, pos):
        """The declarations from pos to the closing brace."""
        out = []
        while True:
            pos = re.compile(r"\s*").match(text, pos).end()
            if text[pos] == "}":
                return out, pos + 1
            m = re.compile(r"struct\s+(\w*)\s*\{").match(text, pos)
            if m:
                inner, pos = fields(text, m.end())
                typ = Struct(m[1], inner)
                if m[1]:
                    structs[m[1]] = typ
            else:
                m = re.compile(r"struct\s+(\w+)|(?:unsigned\s+)?(?:char|int|long)").match(text, pos)
                if not m:
                    raise ValueError("can't read: " + text[pos:pos + 60])
                typ = structs[m[1]] if m[1] else CODES[" ".join(m[0].split())]
                pos = m.end()
            end = text.index(";", pos)
            for decl in text[pos:end].split(","):
                m = re.fullmatch(r"\s*(\w+)((?:\[\w+\])*)\s*", decl)
                if not m:
                    raise ValueError("can't read: " + decl)
                out.append((m[1], typ, [int(d, 0) for d in re.findall(r"\[(\w+)\]", m[2])]))
            pos = end + 1

    for header in ("hdr.h", "wiz.h", "combat.h", "maze.h", "npc.h", "save.h"):
        text = open(os.path.join(INCLUDE, header)).read()
        text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
        for m in re.finditer(r"^struct (\w+) \{", text, re.M):
            if "*" in text[m.end():text.index("}", m.end())]:
                continue                # holds pointers: not stored in files
            structs[m[1]] = Struct(m[1], fields(text, m.end())[0])
    return structs


STRUCTS = read_structs()
STRUCTS["exp"] = Struct("exp", [("levels", "i", [16])])
STRUCTS["script"] = Struct("script", [("steps", STRUCTS["step"], [8])])


class Scenario:
    """SCENARIO.DBS: ten tables one after the other. MASTER.HDR holds their record sizes
    and then their record counts, DISK.HDR (after its number) where each starts."""

    def __init__(self):
        master, disk = load("MASTER.HDR"), load("DISK.HDR")
        self.sizes = struct.unpack_from("<10H", master)
        self.counts = struct.unpack_from("<10H", master, 20)
        self.packed = master[0x38:]
        self.bases = struct.unpack_from("<10I", disk, 4)
        self.data = load("SCENARIO.DBS")

    def layout(self, table):
        return STRUCTS[KINDS[table][1] or {0: "exp", 6: "script"}[table]]

    def raw(self, table, n):
        at = self.bases[table] + n * self.sizes[table]
        return self.data[at:at + self.sizes[table]]

    def get(self, table, n):
        return self.layout(table).decode(self.raw(table, n))

    def name(self, table, n):
        rec = self.get(table, n)
        if table == 4:
            return text_of(rec["name"][1][0]) or text_of(rec["name"][0][0])
        return text_of(rec["name"]) if "name" in rec else ""


def text_of(chars):
    return bytes(c & 0xff for c in chars).split(b"\0")[0].decode("cp437")


def is_zero(v):
    if isinstance(v, dict):
        return all(is_zero(x) for x in v.values())
    if isinstance(v, list):
        return all(is_zero(x) for x in v)
    return v == 0


def show(v, name="", every=False):
    if isinstance(v, dict):
        if set(v) == {"base", "n", "sides"}:
            return f"{v['base']}+{v['n']}d{v['sides']}"
        return "{" + " ".join(f"{k}={show(x, k, every)}" for k, x in v.items()
                              if every or not is_zero(x)) + "}"
    if isinstance(v, list):
        if name in ("name", "dirs") and v and not isinstance(v[0], list):
            return repr(text_of(v))
        if v and isinstance(v[0], (dict, list)) and name not in ("name", "dirs") and not every:
            return "[" + ", ".join(f"{i}: {show(x, name, every)}" for i, x in enumerate(v)
                                   if not is_zero(x)) + "]"
        return "[" + " ".join(show(x, name, every) for x in v) + "]"
    return str(v)


def print_record(title, rec, every=False):
    print(title)
    line = ""
    for k, v in rec.items():
        if not every and is_zero(v):
            continue
        item = f"{k}={show(v, k, every)}"
        if line and len(line) + len(item) > 96:
            print("   " + line)
            line = ""
        line += " " + item
    print("   " + line if line else "    (empty)")


def bits(data, index, width):
    """Field number index of an array packed width bits each, lowest bit first."""
    at = index * width
    word = data[at >> 3] | (data[(at >> 3) + 1] << 8 if (at >> 3) + 1 < len(data) else 0)
    return word >> (at & 7) & (1 << width) - 1


# mevents.kind, from run_events in WMAZE
EVENTS = {1: "warp", 2: "spinner", 3: "fight", 4: "encounter", 5: "person", 6: "item",
          7: "wall", 8: "text", 9: "trap", 10: "walls", 11: "switch", 12: "puzzle",
          13: "riddle", 16: "message", 21: "door", 22: "random", 23: "feature", 24: "flag",
          25: "fountain"}


# maze.feature, from what the maze view draws for them
FEATURES = {1: "stairs up", 2: "stairs down", 3: "candle", 4: "fountain", 5: "button",
            6: "floor grate", 7: "gate", 8: "chains", 9: "niche", 10: "small chest in a niche",
            11: "chest in a niche", 12: "bones in a niche", 13: "water", 14: "no floor",
            15: "no ceiling"}


def print_map(sc, n):
    """Each square is four characters by two lines; north is up. Where regions overlap, the
    first one is drawn."""
    m, ev = sc.get(2, n), sc.get(3, n)
    events = [i for i in range(0x90) if ev["kind"][i]]
    marked = {(ev["z"][i], ev["x"][i], ev["y"][i]) for i in events}
    used = [z for z in range(12) if any(
        bits(m["north"], z * 64 + c, 2) or bits(m["east"], z * 64 + c, 2)
        or bits(m["feature"], z * 64 + c, 4) for c in range(64))]
    if not used:
        print(f"map {n} is empty")
        return
    cells = {}
    for z in range(12):
        for c in range(64):
            if z in used:
                cells.setdefault((m["ox"][z] + c % 8, m["oy"][z] + c // 8), (z, c))
    # regions that touch are one area
    areas, left = [], set(used)
    while left:
        area = {left.pop()}
        while True:
            more = {z for z in left if any(
                abs(m["ox"][z] - m["ox"][a]) <= 8 and abs(m["oy"][z] - m["oy"][a]) <= 8
                for a in area)}
            if not more:
                break
            area |= more
            left -= more
        areas.append(sorted(area))
    rock = 0 if n in (10, 12) else 2    # what lies outside the regions

    def wall(field, x, y):
        if (x, y) not in cells:
            return rock if (x, y + 1) in cells and field == "north" \
                or (x + 1, y) in cells and field == "east" else 0
        z, c = cells[x, y]
        return bits(m[field], z * 64 + c, 2)

    for area in sorted(areas):
        print(f"map {n}, regions " + ", ".join(
            f"{z} at {m['ox'][z]},{m['oy'][z]}" for z in area))
        x0, x1 = min(m["ox"][z] for z in area), max(m["ox"][z] for z in area) + 8
        y0, y1 = min(m["oy"][z] for z in area), max(m["oy"][z] for z in area) + 8
        for y in range(y1 - 1, y0 - 2, -1):
            top = side = ""
            for x in range(x0 - 1, x1):
                z, c = cells.get((x, y), (None, 0))
                edge = ("+" if any((wall("north", x, y), wall("north", x + 1, y),
                                    wall("east", x, y), wall("east", x, y + 1))) else " ")
                top += ("   ", " . ", "---", "-D-")[wall("north", x, y)] + edge
                cell = "   "
                if z is not None:
                    i = z * 64 + c
                    f = bits(m["feature"], i, 4)
                    cell = ((f"{f:x}" + "^>v<"[bits(m["facing"], i, 2)] if f else "  ")
                            + ("*" if (z, c % 8, c // 8) in marked
                               else "~" if bits(m["pit"], i, 1) else " "))
                side += cell + " .|D"[wall("east", x, y)]
            print((top[3:].rstrip() + "\n" if top.strip() else "\n") + side[3:].rstrip())
        print()
    print("Walls are - and |, D a door, . a doorway; * an event, ~ a pit or water. A hex digit "
          "is a\nfeature, with the side it is on (^ north):")
    found = sorted({bits(m["feature"], z * 64 + c, 4) for z, c in cells.values()} - {0})
    print("  " + ", ".join(f"{f:x} {FEATURES[f]}" for f in found) + "\n")
    for i in events:
        kind = ev["kind"][i]
        print(f"event {i:3}: region {ev['z'][i]} square {ev['x'][i]},{ev['y'][i]}  "
              f"{EVENTS.get(kind, kind):9} msg={ev['msg'][i]} delay={ev['delay'][i]} "
              f"bits={ev['bits'][i] & 0xffff:016b} flag={ev['flag'][i]} arg={ev['arg'][i]}")


def print_pc(sc, rec, title, every):
    print_record(title, {k: v for k, v in rec.items() if k != "items"}, every)
    for it in rec["items"]:
        if it["id"]:
            print(f"    item {it['id']} {sc.name(1, it['id'])}: " + show(it)[1:-1])


def characters():
    data = load("PCFILE.DBS")
    hdr = STRUCTS["pchdr"].decode(data)
    size = STRUCTS["pc"].size
    return hdr, data[8:8 + hdr["count"]], [data[hdr["base"] + i * size:hdr["base"] + (i + 1) * size]
                                           for i in range(hdr["count"])]


def split_save(data, maps=16):
    """(header, [(map, events)], state, characters), all as bytes."""
    at, parts = 0, []

    def take(name):
        nonlocal at
        size = STRUCTS[name].size
        at += size
        return data[at - size:at]

    hdr = take("scenhdr")
    parts = [(take("maze"), take("mevents")) for _ in range(maps)]
    state = take("savestate")
    n = STRUCTS["savestate"].decode(state)["nparty"]
    return hdr, parts, state, [take("pc") for _ in range(n)], data[at:]


def print_save(sc, path, every):
    data = open(path, "rb").read()
    hdr, maps, state, party, rest = split_save(data, sc.counts[2])
    if rest or len(state) < STRUCTS["savestate"].size:
        print(f"warning: {path} isn't the expected size")
    print_record("state", STRUCTS["savestate"].decode(state), every)
    for i, (m, e) in enumerate(maps):
        diffs = [sum(a != b for a, b in zip(x, sc.raw(t, i))) for t, x in ((2, m), (3, e))]
        if any(diffs) and any(m):
            print(f"map {i}: differs from SCENARIO.DBS in {diffs[0]} map and "
                  f"{diffs[1]} event bytes")
    for i, pc in enumerate(party):
        print_pc(sc, STRUCTS["pc"].decode(pc), f"party {i}", every)


def check(sc):
    bad = []

    def test(what, ok):
        print(("ok    " if ok else "WRONG ") + what)
        if not ok:
            bad.append(what)

    def again(layout, data):
        return len(data) == layout.size and layout.encode(layout.decode(data)) == data

    for t, (kind, _) in enumerate(KINDS):
        end = sc.bases[t + 1] if t < 9 else len(sc.data)
        size, n, lay = sc.sizes[t], sc.counts[t], sc.layout(t)
        test(f"{kind}: {n} records of {size} bytes fill {sc.bases[t]:#x}-{end:#x}, "
             f"and each comes back unchanged through its struct",
             size == lay.size and sc.bases[t] + n * size == end and not sc.packed[t]
             and all(again(lay, sc.raw(t, i)) for i in range(n)))
    hdr, _, chars = characters()
    test(f"PCFILE.DBS: {len(chars)} characters fill the file",
         hdr["recsize"] == STRUCTS["pc"].size
         and hdr["base"] + sum(map(len, chars)) == len(load("PCFILE.DBS"))
         and all(again(STRUCTS["pc"], c) for c in chars))
    top, maps, state, party, rest = split_save(load("NEWGAME.DBS"), sc.counts[2])
    test("NEWGAME.DBS: header, maps and state fill the file", not rest and not party
         and again(STRUCTS["savestate"], state) and again(STRUCTS["scenhdr"], top))
    test("SCENARIO.HDR is one save header", again(STRUCTS["scenhdr"], load("SCENARIO.HDR")))
    return not bad


def numbers(args, limit):
    for a in args or [f"0-{limit - 1}"]:
        lo, _, hi = a.partition("-")
        if not lo.isdigit() or hi and not hi.isdigit():
            sys.exit(f"not a number: {a}")
        if int(hi or lo) >= limit:
            sys.exit(f"{a}: the numbers go from 0 to {limit - 1}")
        yield from range(int(lo), int(hi or lo) + 1)


def main():
    args = [a for a in sys.argv[1:] if a != "-a"]
    every = "-a" in sys.argv
    if not args or args[0] in ("-h", "--help"):
        sys.exit(__doc__)
    sc, cmd = Scenario(), args[0]
    kinds = [k for k, _ in KINDS]
    if cmd == "check":
        sys.exit(0 if check(sc) else 1)
    elif cmd == "find" and len(args) == 2:
        for t in (1, 4, 5):
            for i in range(sc.counts[t]):
                if args[1].upper() in sc.name(t, i).upper():
                    print(f"{kinds[t]} {i}: {sc.name(t, i)}")
    elif cmd == "map" and len(args) > 1:
        for n in numbers(args[1:], sc.counts[2]):
            print_map(sc, n)
    elif cmd == "chars":
        _, status, chars = characters()
        for i, c in enumerate(chars):
            if status[i]:
                print_pc(sc, STRUCTS["pc"].decode(c), f"character {i}", every)
    elif cmd == "save" and len(args) == 2:
        print_save(sc, args[1], every)
    elif cmd in kinds:
        t = kinds.index(cmd)
        msgs = Messages()
        for n in numbers(args[1:], sc.counts[t]):
            name = msgs.get(0x78 + n) if t == 0 else sc.name(t, n)
            print_record(f"{cmd} {n}" + (f": {name}" if name else ""), sc.get(t, n), every)
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    signal.signal(signal.SIGPIPE, signal.SIG_DFL)
    main()
