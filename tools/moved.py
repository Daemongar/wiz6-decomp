#!/usr/bin/env python3
"""Build a game in which everything is somewhere else, to test that nothing depends on addresses.

    moved.py [SEED]

Works on a copy of the sources in build/moved: code is pushed along by different amounts, all
variables are in another order (SEED picks one) with gaps between them, and tables have junk
after them. The game is then in build/moved/build/game-play; replay.py compares it with the
original. Variables that have to stay together belong in one struct.
"""
import os
import random
import re
import shutil
import subprocess
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
DEST = os.path.join(ROOT, "build", "moved")
TYPE = r"(?:struct\s+\w+|(?:unsigned\s+)?(?:int|char|long))"


def read(*path):
    with open(os.path.join(DEST, *path), encoding="latin1") as f:
        return f.read()


def write(text, *path):
    with open(os.path.join(DEST, *path), "w", encoding="latin1") as f:
        f.write(text)


def blank(text):
    """Without the comments, every character still in its place."""
    return re.sub(r"/\*.*?\*/", lambda m: re.sub(r"[^\n]", " ", m[0]), text, flags=re.S)


def variables(text):
    out = []
    for line in blank(text).split("\n"):
        m = re.match(TYPE + r"\s+([^(){}=]*);\s*$", line)
        if m:
            out += [re.match(r"[\s*(]*(\w+)", x)[1] for x in m[1].split(",")]
    return out


def first_file(mod, names, rng):
    """A file to link first. The linker places variables in the order in which it first sees
    them, so a table of their addresses sets the order."""
    tag = mod[1:3].lower()
    gaps = [f"zg{tag}{i}" for i in range(len(names) + 1)]
    order = [gaps[0]] + [x for pair in zip(names, gaps[1:]) for x in pair]
    pad = rng.randrange(3, 40)
    return ("".join(f"extern char {n}[];\n" for n in names)
            + "".join(f"int {g}[{rng.choice([1, 2, 3, 5])}];\n" for g in gaps)
            + f"char zp{tag}[{2 * pad + 1}] = \"moved\";\n"
            + f"char *zt{tag}[] = {{\n" + ",\n".join("\t" + x for x in order) + "\n};\n"
            + f"zf{tag}()\n{{\n" + f"\t{gaps[0]}[0]++;\n" * rng.randrange(1, 8) + "}\n")


def junk_after_tables(text, rng, count):
    src, ends = blank(text), []
    for m in re.finditer(r"^(?:static\s+)?" + TYPE + r"\s+[^(){};=]*=", src, re.M):
        ends.append(re.compile(r";[ \t]*\n").search(src, m.end()).end())
    for at in reversed(ends):
        # past the comment that follows on the same line, if there is one
        at = at if text[at - 1] == "\n" and text[:at].count("/*") == text[:at].count("*/") \
            else text.index("*/", at) + 3
        count[0] += 1
        text = text[:at] + f'static char zd{count[0]}[{rng.choice([3, 5, 7, 10])}] = "g\\377";\n' \
            + text[at:]
    return text


def make(seed):
    rng = random.Random(seed)
    for d in ("src", "include", "tools"):
        shutil.rmtree(os.path.join(DEST, d), ignore_errors=True)
        shutil.copytree(os.path.join(ROOT, d), os.path.join(DEST, d),
                        ignore=shutil.ignore_patterns("__pycache__"))
    shutil.copy(os.path.join(ROOT, "names.txt"), DEST)
    os.makedirs(os.path.join(DEST, "build"), exist_ok=True)
    for d in ("labels", "split", "libref"):
        link = os.path.join(DEST, "build", d)
        if not os.path.lexists(link) and os.path.exists(os.path.join(ROOT, "build", d)):
            os.symlink(os.path.join(ROOT, "build", d), link)
    total, count = 0, [0]
    for mod in sorted(os.listdir(os.path.join(DEST, "src"))):
        files = os.listdir(os.path.join(DEST, "src", mod))
        if mod == "DRV":
            for f in files:
                if f.endswith(".asm"):
                    inc = "\tinclude\tENTRY.INC\n"
                    write(read("src", mod, f).replace(
                        inc, inc + f"\tdb\t{rng.randrange(1, 60)} dup (90h)\n"), "src", mod, f)
            continue
        names = []
        if "vars.c" in files:
            text = read("src", mod, "vars.c")
            names = variables(text) + (variables(read("include", "viewvars.c"))
                                       if "viewvars.c" in text else [])
        rng.shuffle(names)
        total += len(names)
        for f in files:
            if f.endswith(".c"):
                write(junk_after_tables(read("src", mod, f), rng, count), "src", mod, f)
        write(first_file(mod, names, rng), "src", mod, "zfirst.c")
    asm = read("src", "WROOT", "asm", "wroot.asm")
    write(re.sub(r"(assume\s+cs:codeseg\s*\n)", rf"\1\tdb\t{rng.randrange(1, 60)} dup (90h)\n",
                 asm, count=1), "src", "WROOT", "asm", "wroot.asm")
    build = read("tools", "build.py")
    write(re.sub(r'^(    "W\w+": \[)', r'\1"zfirst", ', build, flags=re.M), "tools", "build.py")
    print(f"seed {seed}: {total} variables in another order, junk after {count[0]} tables")


if __name__ == "__main__":
    make(int(sys.argv[1]) if len(sys.argv) > 1 else 1)
    env = dict(os.environ, JOBS=os.environ.get("JOBS", "12"))
    sys.exit(subprocess.run([sys.executable, "-I", os.path.join(DEST, "tools", "build.py"), "--play"],
                            env=env).returncode)
