#!/usr/bin/env python3
"""Print the game's messages (MSG.DBS), for naming what the code does with them.

    msg.py NUMBER|FIRST-LAST ...      numbers in hex, e.g. msg.py 13e8 1b58-1bff

Needs your own copy of the game files: $WIZ6, or the GOG folder under ~/Games.
"""
import os
import struct
import sys

GAME = os.environ.get("WIZ6", os.path.expanduser(
    "~/Games/gog/wizardry-6-bane-of-the-cosmic-forge/HDD/wizardry"))


def load(name):
    return open(os.path.join(GAME, name), "rb").read()


class Messages:
    """MSG.HDR lists blocks of consecutive numbers (first, offset in a 1 KB page, count,
    page). A message is a length byte and, packed with the Huffman tree in MISC.HDR, its
    text: the unpacked length, then the bits of each character, highest bit first."""

    def __init__(self):
        hdr, self.data = load("MSG.HDR"), load("MSG.DBS")
        n = struct.unpack_from("<H", hdr)[0]
        self.blocks = [struct.unpack_from("<HHBB", hdr, 2 + 6 * i) for i in range(n)]
        self.tree = struct.unpack("<512h", load("MISC.HDR"))

    def unpack(self, s):
        out, bits = bytearray(), "".join(f"{b:08b}" for b in s[1:])
        node = 0
        for b in bits:
            if len(out) == s[0]:
                break
            node = self.tree[node * 2 + int(b)]
            if node >= 0:               # a character; negative = the next tree node
                out.append(node)
                node = 0
            else:
                node = -node
        return out.decode("cp437")

    def get(self, number):
        for first, off, count, page in self.blocks:
            if first <= number <= first + count:
                p = page * 1024 + off
                for _ in range(number - first):
                    p += self.data[p] + 1
                return self.unpack(self.data[p + 1:p + 1 + self.data[p]])
        return None


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    msgs = Messages()
    for arg in sys.argv[1:]:
        lo, _, hi = arg.partition("-")
        for n in range(int(lo, 16), int(hi or lo, 16) + 1):
            text = msgs.get(n)
            if text is not None:
                print(f"{n:04x}  {text!r}")


if __name__ == "__main__":
    main()
