#!/usr/bin/env python3
"""Play the same keys in the original game and in another build, and compare everything.

    replay.py [OPTIONS] [quick | all | STYLE | people | events]
    replay.py [OPTIONS] --keys TEXT [--show FILE.png]

Every screen, the random numbers, the files opened and the saved games must be the same. The
build is build/moved/build/game-play, see moved.py. The keys are random, but always the same for
the same start. It prints which functions of the original ran, too.

    quick      a few games of each style, on every graphics card (the default)
    STYLE      menu, walk, options, talk, fight, create, mouse
    people     a game next to each person
    events     a game on each square where something happens, all maps (several minutes)
    all        all of it, with more games of each style

    --build DIR    compare this build; "original" compares the game with itself
    -n N           games of each style       -k N     keys in each game
    -j N           games at a time           -v       list the functions that never ran
    --card NAME    ega, cga, tandy or herc

TEXT is letters and {enter} {esc} {bs} {sp} {up} {down} {left} {right}, {up *3} for three,
{wait 100} polls of the keyboard, {mouse X Y}, {click X Y [BUTTON]} (640 x 200). --show draws the
screen before each key of the build (needs Pillow). Waits matter: keys during an animation are lost.

Needs dosbox-x and your own copy of the game. The runs are copies of the game folder and hold its
pictures: they are deleted afterwards, and nothing from them may be published. Runs that differ
stay for a look, in build/replay.
"""
import os
import sys
if sys.path[0] == os.path.dirname(os.path.abspath(__file__)):
    del sys.path[0]     # tools/dis.py would hide the library's dis, which inspect needs
import argparse
import collections
import hashlib
import inspect  # noqa: F401
import random
import re
import shutil
import struct
import subprocess
import tempfile
import time
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.append(HERE)
import cmatch  # noqa: E402
import data as dbs  # noqa: E402
from split import DEFAULT_GAME  # noqa: E402

GAME = os.environ.get("GAME", DEFAULT_GAME)
ROOT = cmatch.ROOT
WORK = os.path.join(ROOT, "build", "replay")
ORIGINAL = os.path.join(ROOT, "build", "split")
KEYS = {"enter": (1, 13), "esc": (1, 27), "bs": (1, 8), "sp": (1, 32),
        "up": (2, 0x48), "down": (2, 0x50), "left": (2, 0x4b), "right": (2, 0x4d)}
# name: number in SCENARIO.HDR, machine for dosbox-x, its speed. The speed is fixed, so that runs
# don't depend on how busy the computer is. At 20000 the original hangs now and then while a sound
# plays.
CARDS = {"ega": (0, "svga_s3", 60000), "cga": (2, "cga", 60000), "tandy": (3, "tandy", 60000),
         "herc": (4, "hercules", 60000)}
EGA = [(0, 0, 0), (0, 0, 170), (0, 170, 0), (0, 170, 170), (170, 0, 0), (170, 0, 170),
       (170, 85, 0), (170, 170, 170), (85, 85, 85), (85, 85, 255), (85, 255, 85),
       (85, 255, 255), (255, 85, 85), (255, 85, 255), (255, 255, 85), (255, 255, 255)]


# ---- running

def parse(text):
    """-> events (op, arg, x, y), see feed.asm"""
    out = []
    for m in re.finditer(r"\{([^}]*)\}|(\S)", text):
        if m[2]:
            out.append((1, ord(m[2]), 0, 0))
            continue
        w = m[1].split()
        times = int(w.pop()[1:]) if w[-1][0] == "*" else 1
        if w[0] == "wait":
            ev = [(3, min(255, int(w[1]) - i), 0, 0) for i in range(0, int(w[1]), 255)]
        elif w[0] in ("mouse", "click"):
            ev = [(4, 0, int(w[1]), int(w[2]))]
            if w[0] == "click":
                ev.append((5, int(w[3]) if len(w) > 3 else 1, 0, 0))
        else:
            ev = [KEYS[w[0]] + (0, 0)]
        out += ev * times
    return out


def functions():
    """{module: {address: name}} of all functions that start with push bp."""
    out = collections.defaultdict(dict)
    code = {}
    for line in open(os.path.join(ROOT, "names.txt")):
        m = re.match(r"(\w+)\s+CS:([0-9a-f]{4})\s+(\w+)", line)
        if m:
            mod, at = m[1], int(m[2], 16)
            if mod not in code:
                code[mod] = open(os.path.join(ORIGINAL, mod, "code.bin"), "rb").read()
            if code[mod][at - (0 if mod == "WROOT" else cmatch.OVERLAY_ORG)] == 0x55:
                out[mod][at] = m[3]
    return out


def cover_file(funcs):
    return b"".join(mod.encode() + struct.pack(f"<xH{len(f)}H", len(f), *f)
                    for mod, f in funcs.items()) + bytes(8)


def assemble():
    src, com = os.path.join(HERE, "feed.asm"), os.path.join(WORK, "FEED.COM")
    if not os.path.exists(com) or os.path.getmtime(com) < os.path.getmtime(src):
        os.makedirs(WORK, exist_ok=True)
        with tempfile.TemporaryDirectory(dir=WORK) as work:
            with open(src) as fi, open(os.path.join(work, "FEED.ASM"), "w", newline="\r\n") as fo:
                fo.write(fi.read())
            cmatch.dosrun(work, "as FEED.ASM > AS.TXT", "ln -o FEED.COM FEED.O > LN.TXT")
            text = "".join(open(os.path.join(work, f), encoding="latin1").read()
                           for f in ("AS.TXT", "LN.TXT") if os.path.exists(os.path.join(work, f)))
            made = os.path.join(work, "FEED.COM")
            if not os.path.exists(made) or re.search("error|out of range|undefined", text, re.I):
                sys.exit("feed.asm doesn't assemble:\n" + text)
            os.replace(made, com)
    return com


class Run:
    """One game. Its copy of the game folder is deleted by close()."""

    def __init__(self, build, events, files={}, mouse=False, card="ega", timeout=40):
        # the copies are short-lived, so they go to memory if possible
        self.dir = tempfile.mkdtemp(prefix="wiz6-", dir="/dev/shm" if os.path.isdir("/dev/shm") else None)
        try:
            self.play(build, events, files, mouse, card, timeout)
        except BaseException:
            self.close()
            raise

    def play(self, build, events, files, mouse, card, timeout):
        adapter, machine, speed = CARDS[card]
        for f in os.listdir(GAME):
            if not f.lower().endswith(".pdf"):
                shutil.copyfile(os.path.join(GAME, f), self.path(f))
        if build:
            for f in os.listdir(build):
                if f.endswith((".EXE", ".OVR", ".DRV")):
                    shutil.copyfile(os.path.join(build, f), self.path(f))
        shutil.copyfile(assemble(), self.path("FEED.COM"))
        hdr = bytearray(self.read("SCENARIO.HDR"))
        hdr[0x19c:0x19e] = bytes([mouse, adapter])
        keys = struct.pack("<HH", mouse, 2) + b"".join(struct.pack("<BBHH", *e) for e in events)
        if len(keys) > 39990:
            sys.exit("too many keys for one game")
        for f, b in {"SCENARIO.HDR": hdr, "KEYS.BIN": keys + bytes(6), **files}.items():
            with open(self.path(f), "wb") as out:
                out.write(b)
        self.rc = subprocess.run(
            ["timeout", "-k", "1", str(timeout), "dosbox-x", "-silent", "-nogui", "-nomenu",
             "-fastlaunch", "-set", f"machine={machine}", "-set", f"cpu cycles=fixed {speed}",
             "-set", "cpu turbo=true", "-c", f'mount c "{self.dir}"', "-c", "c:",
             "-c", "feed.com", "-c", "exit"],
            env=dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy"),
            stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL).returncode
        self.log, self.ran, mod = [], set(), "?"
        log = self.read("FEED.LOG")
        for i in range(0, len(log) - 15, 16):
            kind, rec = chr(log[i]), log[i + 1:i + 16]
            if kind == "F":
                at = struct.unpack_from("<H", rec)[0]
                self.ran.add((mod if at >= cmatch.OVERLAY_ORG else "WROOT", at))
            elif kind == "K":
                self.log.append((kind, rec[:3], struct.unpack_from("<4H", rec, 3)))
            else:
                name = rec.split(b"\0")[0].decode("latin1")
                self.log.append((kind, name))
                if name.lower().endswith(".ovr"):
                    mod = name[:-4].upper()
        self.keys = [e for e in self.log if e[0] == "K"]

    def path(self, f):
        return os.path.join(self.dir, f)

    def read(self, f):
        return open(self.path(f), "rb").read() if os.path.exists(self.path(f)) else b""

    def results(self):
        """What has to be the same."""
        out = {f: hashlib.md5(self.read(f)).digest() for f in os.listdir(self.dir)
               if f.endswith((".DBS", ".HDR")) or f == "FEED.RAW"}
        return out, self.log, self.rc

    def screens(self):
        with open(self.path("FEED.RAW"), "rb") as f:
            for k in self.keys:
                yield f.read(32000 if k[1][2] == 13 else 32768)

    def close(self):
        shutil.rmtree(self.dir, ignore_errors=True)


def difference(a, b):
    """Where two runs part."""
    n = 0
    for x, y in zip(a.log, b.log):
        if x != y:
            return f"key {n}: {describe(x)}, but {describe(y)}"
        n += x[0] == "K"
    for n, (x, y) in enumerate(zip(a.screens(), b.screens())):
        if x != y:
            return f"the screen before key {n}"
    if a.rc != b.rc or len(a.log) != len(b.log):
        return f"{len(a.keys)} keys, result {a.rc}, but {len(b.keys)} keys, result {b.rc}" \
            + " (stopped because it took too long)" * (max(abs(a.rc), abs(b.rc)) > 8)
    x, y = a.results()[0], b.results()[0]
    return "the files " + ", ".join(sorted(f for f in x.keys() | y.keys() if x.get(f) != y.get(f)))


def describe(e):
    if e[0] == "K":
        return "random numbers {} {} {}, polls {}".format(*e[2])
    return ("opens " if e[0] == "O" else "creates ") + repr(e[1])


# ---- what to play

START = "{enter *17}"           # from the title through the menu, with all six members, to the castle
WORDS = ("KING,QUEEN,RING,COSMIC FORGE,BANE,DIAMOND RING,CASTLE,PEN,TREASURE,XORPHITUS,REBECCA,BELA,"
         "WIZARD,HELLO,YES,NO,KEY,AMULET,ROCK,SNOOPCHERI,BUY,TRADE,WHAT,MOUNTAIN,SWAMP,RIVER STYX,"
         "DRAGON").split(",")
MENU = {"{enter}": 40, "{down}": 14, "{up}": 8, "{right}": 8, "{left}": 6, "{esc}": 6, "1": 2, "2": 2,
        "3": 1, "Y": 3, "N": 1, "A": 1, "{sp}": 2, "{wait 40}": 1}
WALK = {"{up}": 40, "{enter}": 22, "{left}": 9, "{right}": 9, "{down}": 8, "{esc}": 4, "Y": 2, "1": 2,
        "2": 1, "{wait 60}": 1, "O": 1, "{sp}": 1}


def some(rng, table, n):
    return "".join(rng.choices(list(table), list(table.values()), k=n))


def pick(rng, n):
    """Choices in menus. Most start on EXIT, so move first."""
    out = ""
    for _ in range(n // 3):
        r = rng.random()
        if r < .8:
            out += "{wait 12}" + some(rng, {"{down}": 4, "{up}": 3, "{left}": 2, "{right}": 3},
                                      rng.choice([0, 1, 1, 1, 2, 2, 3, 4])) + "{enter}"
        else:
            out += rng.choice(["{esc}", "{enter}{enter}", rng.choice("123456YN")])
    return out


def menu(rng):
    return some(rng, MENU, 12)


def walk(rng):
    return some(rng, WALK, 12)


def mixed(rng):
    return menu(rng) if rng.random() < .45 else walk(rng)


def options(rng):
    """One of the party options: search, review, spell, use, open, order, rest, disk."""
    down, right = rng.choice([(1, 0)] * 5 + [(2, 0)] * 3 + [(0, 1)] * 3
                             + [(1, 1), (0, 2), (1, 2), (2, 1), (0, 0)])
    return ("{wait 255}{esc}{wait 100}{esc}{esc}{wait 255}{enter}{wait 60}" + "{down}" * down
            + "{right}" * right + "{enter}{wait 60}"
            + rng.choice(["{down}", "{down *2}", "{down}{right}", "{up}", "{left}", "{down *2}{right}"])
            + "{enter}{wait 40}" + pick(rng, rng.randrange(15, 60))
            + (walk(rng) if rng.random() < .25 else ""))


def talk(rng):
    if rng.random() < .2:
        return rng.choice(WORDS).replace(" ", "{sp}") + "{enter}"
    return pick(rng, 8) + ("{wait 100}{enter *5}" if rng.random() < .1 else "")


def fight(rng):
    return rng.choice([pick(rng, 12), "{enter *12}", "{enter *12}", menu(rng), "{enter *8}Y{enter *3}",
                       walk(rng)])


def create(rng):
    name = "".join(rng.choices("ABCDEFGHIJ", k=5)) + "{enter}"
    return (rng.choice(["{left *2}{up}", "{left *2}{up}", "{left *2}", "{left}{up}", "{left}", "{up}"])
            + "{enter}" + rng.choice(["", name, name]) + some(rng, MENU, rng.randrange(40, 120))
            + rng.choice(["", "{esc *2}"]))


def mouse(rng):
    r = rng.random()
    if r < .75:
        y = rng.randrange(rng.choice([0, 144]), 200)
        return f"{{click {rng.randrange(640)} {y} {rng.choice([1] * 5 + [2])}}}"
    if r < .88:
        return f"{{mouse {rng.randrange(640)} {rng.randrange(200)}}}"
    return some(rng, rng.choice([MENU, WALK]), 4)


# style: what to do, what comes first, on which kinds of events (see EVENTS in data.py) it starts
STYLES = {
    "menu": (menu, START, None),
    "walk": (walk, START, None),
    "options": (options, START + "{up}{enter *14}", {0, 1, 2, 3, 4, 5, 16, 25}),
    "talk": (talk, START + "{enter *6}", {5}),
    "fight": (fight, START, {3, 4}),
    "create": (create, "{enter *2}{down *2}{enter}", None),
    "mouse": (mouse, START, {1, 2, 3, 4, 5, 16, 25}),
}


class Scenes:
    """New games that start somewhere else, with a stronger party."""

    def __init__(self):
        self.sc = dbs.Scenario()
        self.new = dbs.load("NEWGAME.DBS")
        self.state = dbs.split_save(self.new)[2]
        self.events = [self.sc.get(3, m) for m in range(16)]
        self.maps = [self.sc.get(2, m) for m in range(16)]
        self.items = [self.sc.get(1, i) for i in range(self.sc.counts[1])]

    def places(self, kinds):
        """(map, event)"""
        return [(m, i) for m, ev in enumerate(self.events) for i, k in enumerate(ev["kind"])
                if k and k in kinds]

    def start_at(self, m, i, facing):
        ev, layout = self.events[m], dbs.STRUCTS["savestate"]
        lx, ly, z = ev["x"][i], ev["y"][i], ev["z"][i]
        st = layout.decode(self.state)
        here = dict(x=self.maps[m]["ox"][z] + lx, y=self.maps[m]["oy"][z] + ly, lx=lx, ly=ly,
                    region=z, facing=facing)
        st.update(here, map=m, last_map=m, **{"old_" + k: v for k, v in here.items()})
        return self.new[:-len(self.state)] + layout.encode(st)

    def party(self, rng, fighters):
        pcs, layout = bytearray(dbs.load("PCFILE.DBS")), dbs.STRUCTS["pc"]
        hdr, _, chars = dbs.characters()
        for n, raw in enumerate(chars):
            if not raw[0]:
                continue
            pc = layout.decode(raw)
            pc.update(hp=900, maxhp=900, sp=900, maxsp=900, gold=20000, stats=[18] * 8,
                      exp=rng.choice([0, 3000, 50000]), skill=[60] * 30, spells=[-1] * 16,
                      mana=[{"cur": 99, "max": 99}] * 6, maxload=9000)
            if fighters:
                pc.update(level=15, attacks=5, swings=5, hit_pen=0, init=20, skill=[95] * 30)
            # fill the first list to ten items, and put eight in the bag
            for k in [k for k in range(10) if not pc["items"][k]["id"]] + list(range(10, 18)):
                num = rng.randrange(1, len(self.items))
                rec = self.items[num]
                pc["items"][k] = dict(id=num, weight=rec["weight"], kind=rec["kind"],
                                      glyph=rec["glyph"], charges=3, flags=rec["flags"] & 12)
            pc.update(nitems=10, nbag=8)
            at = hdr["base"] + n * layout.size
            pcs[at:at + layout.size] = layout.encode(pc)
        return bytes(pcs)

    def game(self, style, seed, nkeys, place=None):
        """-> (text, arguments for Run)"""
        act, text, kinds = STYLES.get(style, (mixed, START, None))
        rng = random.Random(f"{style} {seed}")
        files = {}
        if style == "options" and seed % 3:
            files["PCFILE.DBS"] = self.party(rng, False)    # in the castle, where it is quiet
        elif kinds or place:
            m, i = place or rng.choice(self.places(kinds))
            files["NEWGAME.DBS"] = self.start_at(m, i, rng.randrange(4))
            files["PCFILE.DBS"] = self.party(rng, style == "fight")
        n = 0
        while n < nkeys:
            more = act(rng)
            n += sum(e[0] != 3 for e in parse(more))
            text += more
        return text, dict(files=files, mouse=style == "mouse")


def plan(what, args, scenes):
    """-> [(name, card, text, arguments)]"""
    out = []

    def add(style, count, keys, cards=("ega",)):
        for seed in range(args.n or count):
            for card in [args.card] if args.card else cards:
                out.append((f"{style} {seed}", card) + scenes.game(style, seed, args.k or keys))

    def at(name, kinds, keys):
        for m, i in scenes.places(kinds):
            out.append((f"{name}: map {m} event {i}", args.card or "ega")
                       + scenes.game("talk" if kinds == {5} else "mixed", m * 1000 + i,
                                     args.k or keys, (m, i)))

    if what in STYLES:
        add(what, 12, 500)
    elif what in ("quick", "all"):
        for style in STYLES:
            add(style, 5 if what == "quick" else 24, 250 if what == "quick" else 500)
        for style in ("walk", "mouse"):
            add(style, 1 if what == "quick" else 6, 200, ("cga", "tandy", "herc"))
    if what in ("people", "all"):
        at("people", {5}, 400)
    if what in ("events", "all"):
        at("events", set(range(1, 26)) - {5}, 250)
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("what", nargs="?", default="quick",
                    choices=["quick", "all", "people", "events"] + list(STYLES))
    ap.add_argument("--build", default=os.path.join(ROOT, "build", "moved", "build", "game-play"))
    ap.add_argument("--keys")
    ap.add_argument("--show")
    ap.add_argument("--card", choices=list(CARDS))
    ap.add_argument("-n", type=int)
    ap.add_argument("-k", type=int)
    ap.add_argument("-j", type=int, default=max(2, (os.cpu_count() or 4) * 2 // 3))
    ap.add_argument("-v", action="store_true")
    args = ap.parse_args()
    build = None if args.build == "original" else os.path.abspath(args.build)
    if build and not os.path.exists(os.path.join(build, "WROOT.EXE")):
        sys.exit(f"no game in {args.build}; tools/moved.py builds one")
    assemble()
    if args.keys and args.show:
        run = Run(build, parse(args.keys), card=args.card or "ega", mouse="{click" in args.keys)
        draw(run, args.show)
        run.close()
        return

    funcs, scenes = functions(), Scenes()
    cover = cover_file(funcs)
    games = [("keys", args.card or "ega", args.keys, dict(mouse="{click" in args.keys))] \
        if args.keys else plan(args.what, args, scenes)
    began, ran, keys, bad = time.time(), set(), 0, 0

    def both(game):
        name, card, text, kw = game
        events = parse(text)
        runs = []
        try:
            runs.append(Run(None, events, card=card, **dict(kw, files={
                **kw.get("files", {}), "COVER.BIN": cover})))
            runs.append(Run(build, events, card=card, **kw))
            a, b = runs
            if a.results() == b.results() and a.rc == 0 and len(a.keys) > 1:
                return None, a.ran, len(a.keys)
            keep = os.path.join(WORK, re.sub(r"\W+", "-", name) + "-" + card)
            shutil.rmtree(keep, ignore_errors=True)
            for r, sub in (a, "original"), (b, "build"):
                shutil.copytree(r.dir, os.path.join(keep, sub))
            why = difference(a, b) if a.results() != b.results() else \
                f"both stopped after {len(a.keys)} keys (result {a.rc})"
            return f"{name} ({card}): {why}\n    kept in {os.path.relpath(keep, ROOT)}", a.ran, len(a.keys)
        finally:
            for r in runs:
                r.close()

    with ThreadPoolExecutor(args.j) as pool:
        for problem, seen, n in pool.map(both, games):
            ran |= seen
            keys += n
            if problem:
                bad += 1
                print(problem, flush=True)
    for mod, f in funcs.items():
        missing = [name for at, name in sorted(f.items()) if (mod, at) not in ran]
        if args.v and missing:
            print(f"{mod}: {len(missing)} of {len(f)} never ran: " + " ".join(missing))
    print(f"== replay: {len(games) - bad} of {len(games)} games the same, {keys} keys, "
          f"{len(ran)} of {sum(map(len, funcs.values()))} functions ran, {time.time() - began:.0f} s")
    sys.exit(1 if bad else 0)


def draw(run, path):
    """All screens on one sheet (EGA only)."""
    from PIL import Image
    shots = list(run.screens())[-60:]
    sheet = Image.new("RGB", (4 * 326, (len(shots) + 3) // 4 * 206), (255, 0, 255))
    for n, raw in enumerate(shots):
        if len(raw) != 32000:
            sys.exit("--show only knows EGA")
        im = Image.new("P", (320, 200))
        im.putpalette([c for rgb in EGA for c in rgb])
        planes = [Image.frombytes("1", (320, 200), raw[p * 8000:(p + 1) * 8000]).tobytes("raw", "L")
                  for p in range(4)]
        im.putdata([(a & 1) | (b & 2) | (c & 4) | (d & 8) for a, b, c, d in zip(*planes)])
        sheet.paste(im.convert("RGB"), (n % 4 * 326, n // 4 * 206))
    sheet.save(path)
    print(f"{len(run.keys)} keys, the last {len(shots)} screens in {path} (the game's pictures: don't publish)")


if __name__ == "__main__":
    main()
