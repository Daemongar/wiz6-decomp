#!/usr/bin/env python3
"""Turn the game's pictures into PNG files and its sounds into WAV files.

    media.py all|pics|screens|fonts|maze|sounds [OUTDIR]      default build/media
    media.py check             check that every file decodes to exactly its own size

pics     MONnn.PIC and CREDITS.PIC, all frames of a file on one sheet, in order
screens  TITLEPAG, DRAGONSC and GRAVEYRD
fonts    WFONT0-4 and the portraits in WPORT1-3
maze     the bitmaps the maze view is built from, in order

The EGA files are used; the .T16 ones hold the same pictures. FORMATS.md describes the
formats. Needs your own copy of the game files: $WIZ6, or the GOG folder under ~/Games.
The output is the game's copyrighted art: keep it out of git (build/ is ignored).
"""
import os
import struct
import sys
import wave
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from data import Scenario  # noqa: E402
from msg import GAME, load  # noqa: E402

# The palette registers WROOT sets (CS:1e43), as CGA colour numbers, and those colours.
REGISTERS = [0, 15, 9, 13, 12, 14, 10, 11, 8, 7, 1, 5, 4, 6, 2, 3]
CGA = [(0, 0, 0), (0, 0, 170), (0, 170, 0), (0, 170, 170), (170, 0, 0), (170, 0, 170),
       (170, 85, 0), (170, 170, 170), (85, 85, 85), (85, 85, 255), (85, 255, 85),
       (85, 255, 255), (255, 85, 85), (255, 85, 255), (255, 255, 85), (255, 255, 255)]
PALETTE = [CGA[i] for i in REGISTERS]
SCREENS = ("TITLEPAG", "DRAGONSC", "GRAVEYRD")
CLEAR = 16                      # a seventeenth colour for see-through pixels


class Image:
    def __init__(self, w, h, fill=0):
        self.w, self.h = w, h
        self.rows = [bytearray([fill]) * w for _ in range(h)]

    def paste(self, other, x, y):
        for i, row in enumerate(other.rows):
            self.rows[y + i][x:x + other.w] = row

    def save(self, path):
        def chunk(tag, data):
            return (struct.pack(">I", len(data)) + tag + data
                    + struct.pack(">I", zlib.crc32(tag + data)))

        with open(path, "wb") as f:
            f.write(b"\x89PNG\r\n\x1a\n"
                    + chunk(b"IHDR", struct.pack(">IIBBBBB", self.w, self.h, 8, 3, 0, 0, 0))
                    + chunk(b"PLTE", bytes(c for rgb in PALETTE + [(0, 0, 0)] for c in rgb))
                    + chunk(b"tRNS", bytes([255] * 16 + [0]))
                    + chunk(b"IDAT", zlib.compress(b"".join(b"\0" + r for r in self.rows), 9))
                    + chunk(b"IEND", b""))


def planes(data, at, stride, plane, w, h):
    """An image of w bytes by h lines, from four bit planes `plane` bytes apart."""
    img = Image(w * 8, h)
    for y in range(h):
        for x in range(w):
            b = [data[at + p * plane + y * stride + x] for p in range(4)]
            for i in range(8):
                img.rows[y][x * 8 + i] = sum((b[p] >> (7 - i) & 1) << p for p in range(4))
    return img


def nibbles(data, at, w, h):
    """The same from a .T16 file: w pixels a line, two to a byte, left one high."""
    img = Image(w, h)
    for y in range(h):
        line = data[at + y * w // 2:at + (y + 1) * w // 2]
        img.rows[y][:] = bytes(v for b in line for v in (b >> 4, b & 15))
    return img


def sheet(images, width=640, gap=2):
    """All images in reading order on one see-through sheet."""
    places, x, y, line = [], 0, 0, 0
    for img in images:
        if x and x + img.w > width:
            x, y, line = 0, y + line + gap, 0
        places.append((x, y))
        x += img.w + gap
        line = max(line, img.h)
    out = Image(max([x + i.w for (x, _), i in zip(places, images)] + [1]), max(y + line, 1), CLEAR)
    for (x, y), img in zip(places, images):
        out.paste(img, x, y)
    return out


def unrle(data):
    """(unpacked bytes, packed size). A count byte up to 7f: that many bytes follow; from
    80 on: the next byte, 256 - count times; 0 ends the file. The game reads 4 KB at a
    time; a run never crosses into the next block, and a block's last byte isn't used as
    a count."""
    out, i = bytearray(), 0
    while True:
        if i % 4096 == 4095:
            i += 1
        if data[i] == 0:
            break
        n = data[i]
        if n < 0x80:
            out += data[i + 1:i + 1 + n]
            i += 1 + n
        else:
            out += data[i + 1:i + 2] * (256 - n)
            i += 2
    return bytes(out), i + 1


def frames(pic):
    """Frames of an unpacked .PIC: 24-byte headers, then 8x8 tiles of 32 bytes."""
    out, end = [], struct.unpack_from("<H", pic)[0]
    used = end
    for at in range(0, end, 24):
        off, w, h = struct.unpack_from("<HBB", pic, at)
        img = Image(w * 8, h * 8, CLEAR)
        for i in range(w * h):
            if pic[at + 4 + (i >> 3)] >> (i & 7) & 1:
                tile = planes(pic, off, 1, 8, 1, 8)
                for row in tile.rows:           # colour 15 is see-through
                    row[:] = row.replace(b"\x0f", bytes([CLEAR]))
                img.paste(tile, i % w * 8, i // w * 8)
                off += 32
                used = max(used, off)
        out.append(img)
    return out, used


def maze_parts(data):
    """(bitmaps, pieces) of MAZEDATA. A bitmap is (image, its bytes' end)."""
    nbit, npiece = struct.unpack_from("<HH", data)
    base = 4 + 5 * (nbit + npiece)
    bitmaps = []
    for i in range(nbit):
        para, off, w, h = struct.unpack_from("<HBBB", data, 4 + 5 * i)
        at = base + para * 16 + off
        bitmaps.append((planes(data, at, w, w * h, w, h), at, at + w * h * 4))
    pieces = [struct.unpack_from("<BbBBB", data, 4 + 5 * (nbit + i)) for i in range(npiece)]
    return bitmaps, pieces


def unpack_sound(data):
    """Samples of a .SND: eight bits, unsigned. Huffman-packed like the messages, with the
    tree at the start of the file; a tree size of 0 means the samples follow as they are."""
    size = struct.unpack_from("<H", data)[0]
    if size == 0:
        return data[2:], len(data)
    tree = struct.unpack_from(f"<{size // 2}h", data, 2)
    length = struct.unpack_from("<H", data, 2 + size)[0]
    out, node, pos = bytearray(), 0, 4 + size
    while len(out) < length:
        for bit in range(7, -1, -1):
            node = tree[-node * 2 + (data[pos] >> bit & 1)]
            if node >= 0:
                out.append(node)
                node = 0
                if len(out) == length:
                    break
        pos += 1
    return bytes(out), pos


def sound_rate(slow):
    """The player steps 255 - slow of 256 parts of a sample at each tick of a timer that
    counts down from 72."""
    return round(1193182 / 72 * (255 - slow) / 256)


def pic_names():
    return [n for n in sorted(os.listdir(GAME)) if n.endswith(".PIC")]


def sound_files(sc):
    for n in range(sc.counts[9]):
        rec = sc.get(9, n)
        name = f"SOUND{n:02}.SND"
        if rec["len"] and os.path.exists(os.path.join(GAME, name)):
            yield n, rec, name


def make(what, out):
    made = []

    def save(img, name):
        img.save(os.path.join(out, name + ".png"))
        made.append(name)

    if what == "pics":
        for name in pic_names():
            save(sheet(frames(unrle(load(name))[0])[0]), name[:-4])
    elif what == "screens":
        for name in SCREENS:
            save(planes(load(name + ".EGA"), 0, 40, 8192, 40, 200), name)
    elif what == "fonts":
        font = load("WFONT0.EGA")       # one plane, coloured when drawn
        mono = bytes(b for i in range(128) for b in font[i * 8:i * 8 + 8] * 4)
        for name, data in [("WFONT0", mono)] + [(f"WFONT{i}", load(f"WFONT{i}.EGA"))
                                                 for i in range(1, 5)]:
            save(sheet([planes(data, i * 32, 1, 8, 1, 8) for i in range(128)], 160), name)
        for n in range(1, 4):           # a portrait is 3 x 3 characters
            data, faces = load(f"WPORT{n}.EGA"), []
            for p in range(128 // 9):
                face = Image(24, 24)
                for i in range(9):
                    face.paste(planes(data, (p * 9 + i) * 32, 1, 8, 1, 8), i % 3 * 8, i // 3 * 8)
                faces.append(face)
            save(sheet(faces, 182), f"WPORT{n}")
    elif what == "maze":
        save(sheet([img for img, _, _ in maze_parts(load("MAZEDATA.EGA"))[0]]), "MAZEDATA")
    elif what == "sounds":
        for n, rec, name in sound_files(Scenario()):
            with wave.open(os.path.join(out, name[:-4] + ".wav"), "wb") as w:
                w.setnchannels(1)
                w.setsampwidth(1)
                w.setframerate(sound_rate(rec["slow"]))
                w.writeframes(unpack_sound(load(name))[0])
            made.append(name)
    print(f"{what}: {len(made)} files in {out}")


def check():
    """Each line names the files it looked at; a wrong size means a wrong format."""
    bad = []

    def test(what, ok):
        print(("ok    " if ok else "WRONG ") + what)
        if not ok:
            bad.append(what)

    wrong = []
    sc = Scenario()
    for name in pic_names():
        data = load(name)
        pic, packed = unrle(data)
        imgs, used = frames(pic)
        ok = packed == len(data) and not any(pic[used:])    # CREDITS ends in zeros
        if name != "CREDITS.PIC":       # the database knows the packed size
            ok = ok and sc.get(8, int(name[3:5]))["buf"] == len(data)
        if not ok:
            wrong.append(name)
    test(f"{len(pic_names())} .PIC files unpack to the last byte, and their frames use it all"
         + (": not " + " ".join(wrong) if wrong else ""), not wrong)
    data = load("MAZEDATA.EGA")
    bitmaps, pieces = maze_parts(data)
    spans = sorted((a, b) for _, a, b in bitmaps)
    test(f"MAZEDATA.EGA: {len(bitmaps)} bitmaps fill the file, {len(pieces)} pieces use them",
         spans[0][0] == 4 + 5 * (len(bitmaps) + len(pieces)) and spans[-1][1] == len(data)
         and all(a[1] == b[0] for a, b in zip(spans, spans[1:]))
         and all(p[0] < len(bitmaps) for p in pieces))
    tandy = load("MAZEDATA.T16")
    test("MAZEDATA.T16 holds the same pictures", data[:spans[0][0]] == tandy[:spans[0][0]]
         and all(img.rows == nibbles(tandy, at, img.w, img.h).rows for img, at, _ in bitmaps))
    for name in SCREENS:
        ega = load(name + ".EGA")
        test(f"{name}.EGA and .T16 hold the same picture", len(ega) == 32768
             and planes(ega, 0, 40, 8192, 40, 200).rows
             == nibbles(load(name + ".T16"), 0, 320, 200).rows)
    wrong, total = [], 0
    for n, rec, name in sound_files(sc):
        total += 1
        data = load(name)
        _, used = unpack_sound(data)
        if rec["len"] != len(data) or len(data) - used > 1:
            wrong.append(name)
    test(f"{total} .SND files unpack to the last byte"
         + (": not " + " ".join(wrong) if wrong else ""), not wrong)
    return not bad


def main():
    kinds = ["pics", "screens", "fonts", "maze", "sounds"]
    what = sys.argv[1] if len(sys.argv) > 1 else ""
    if what == "check":
        sys.exit(0 if check() else 1)
    if what not in kinds + ["all"]:
        sys.exit(__doc__)
    out = sys.argv[2] if len(sys.argv) > 2 else os.path.join(HERE, "..", "build", "media")
    out = os.path.normpath(out)
    os.makedirs(out, exist_ok=True)
    for k in kinds if what == "all" else [what]:
        make(k, out)


if __name__ == "__main__":
    main()
