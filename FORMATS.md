# Data file formats

All numbers are little-endian. "Word" is 16 bits. Record layouts are the C structs in
`include/`; their comments say what the fields do. Two tools read the files, from your own
copy of the game:

```sh
python3 -I tools/data.py monsters 5        # records, maps, characters, saves (-h for more)
python3 -I tools/data.py map 0             # a map as text
python3 -I tools/media.py all              # PNG and WAV files in build/media
python3 -I tools/data.py check             # do the layouts fit the files exactly?
python3 -I tools/media.py check
```

Don't commit their output: it is the game's copyrighted data.

| File | Contents |
|---|---|
| `SCENARIO.DBS` | the database: items, maps, monsters, people... |
| `MASTER.HDR`, `DISK.HDR` | its record sizes and counts, and where each table starts |
| `MSG.DBS`, `MSG.HDR`, `MISC.HDR` | all text, its index, and the Huffman tree |
| `SCENARIO.HDR`, `NEWGAME.DBS`, `SAVEGAME.DBS` | settings and event flags, the starting state, a saved game |
| `PCFILE.DBS` | the character roster |
| `MONnn.PIC`, `CREDITS.PIC` | monsters, people, objects and effects; the title sequence |
| `MAZEDATA.*` | the pieces of the maze view |
| `TITLEPAG.*`, `DRAGONSC.*`, `GRAVEYRD.*` | full-screen pictures |
| `WFONTn.*`, `WPORTn.*` | fonts and portraits |
| `SOUNDnn.SND` | sounds |
| `*.DRV` | graphics drivers, loaded at offset 100h like `.COM` files; source in `src/DRV/` |

## Database: SCENARIO.DBS

Ten tables of fixed-size records, one after the other with nothing between. `db_io(type, buf,
index, mode)` in `src/WROOT/msg.c` reads them.

| Type | Records | Size | Struct | Contents |
|---|---|---|---|---|
| 0 | 14 | 0x40 | `long[16]` | experience needed for each level, by class |
| 1 | 500 | 0x4a | `itemrec` | items |
| 2 | 16 | 0x542 | `maze` | maps; 14 and 15 are empty |
| 3 | 16 | 0x6cc | `mevents` | events of each map |
| 4 | 250 | 0xde | `monster` | monsters |
| 5 | 32 | 0x8e | `npc` | people |
| 6 | 400 | 0x20 | `step[8]` | their scripts |
| 7 | 200 | 0x28 | `chest` | treasures, also the wares of people who trade |
| 8 | 64 | 0x13a | `picslot` | how to place and animate the frames of `MONnn.PIC` |
| 9 | 64 | 0x0c | `sound` | sounds |

**MASTER.HDR** (66 bytes, loaded at DS:3300, `masterhdr` in `include/hdr.h`): ten words of record sizes, ten words of record
counts, and at +38 a byte per table that is 1 if its records are Huffman-packed like the
messages. None is in this version.

**DISK.HDR** (700 bytes, DS:3044, `diskhdr`): a word with the disk number, a word no C code uses, then
ten longs with the offset of each table. From +2c on are bytes that map a record number to its
place on this disk, for the floppy versions: 16 for maps and events, 64 for people, 256 for
treasures, 256 for monsters and 64 for pictures. On a hard disk they map each number to itself.

### Maps

A map is 12 regions of 8 x 8 squares. `ox[]` and `oy[]` say where each region lies, so a map can
hold several floors as separate groups of regions. x grows to the east and y to the north;
directions are 0 north, 1 east, 2 south, 3 west.

Square x, y of region z has index `z * 64 + y * 8 + x` in these bit arrays. Fields are packed
from the lowest bit of the first byte up.

| Array | Bits | Meaning |
|---|---|---|
| `north`, `east` | 2 | the wall on that side: 0 none, 1 opening, 2 wall, 3 door. South and west walls belong to the next square. |
| `feature` | 4 | 1 stairs up, 2 stairs down, 3 candle, 4 fountain, 5 button, 6 floor grate, 7 gate, 8 chains, 9 niche, 10-12 niche with a small chest, a chest or bones, 13 water, 14 no floor, 15 no ceiling |
| `facing` | 2 | the side the feature is on |
| `pit` | 1 | on most maps falling here kills; on some it is water or a slide |
| `noceil` | 1 | drawn without a ceiling |

The feature names come from what `draw_square` in `include/mazeview.c` draws for each number.
Outside the regions is solid rock, except on maps 10 and 12, which are open.

`mons` lists the monsters by encounter group, four rows of common, less common and rare.
`groups` and `group_pct` choose between two groups for each region.

**Events** (`struct mevents`) are 144 entries, sorted by region, with `first[]` giving the first
of each region. An event is live while its `flag` bit is clear in the map's ten bytes of flags.
`kind` selects the routine in `run_events` (`src/WMAZE/event.c`), and each routine reads `msg`,
`delay`, `bits` and `arg` in its own way.

## Text: MSG.DBS, MSG.HDR, MISC.HDR

`MSG.HDR` is a word with the number of blocks, then six bytes per block: first message number
(word), offset in the page (word), last message minus first (byte), page (byte). Pages are 1 KB
of `MSG.DBS`. Within a block the messages follow each other, each with a length byte that
doesn't count itself.

A message is the length of its text, then the packed text. `MISC.HDR` is the Huffman tree: 256
nodes of two signed words, for a 0 and a 1 bit. A value of 0 or more is a character, a negative
one is minus the number of the next node. Bits are taken from the highest down, starting each
character at node 0.

## Saved games

The structs are in `include/save.h`, and `scenhdr` in `include/hdr.h`.

- **SCENARIO.HDR** (0x19e bytes, `scenhdr`): event flags (ten bytes per map), the directories
  of the game's files, sound mode and display adapter.
- **NEWGAME.DBS** and **SAVEGAME.DBS** have the same layout: a `scenhdr`; for each of the 16
  maps its `maze` and `mevents` records, as the party left them; a `savestate` (0x42 bytes) with
  the party's position, clock and active spells; then a `pc` (0x1b0 bytes) for each party member.
  NEWGAME.DBS has no members. Loading keeps the directories and settings of the running game.
- **PCFILE.DBS**: a `pchdr` with the record size, the number of slots and the offset of the
  first one; a status byte per slot (0 free, 1 in the roster, 2 in the party); then the `pc`
  records.

## Graphics

Each file comes for EGA (`.EGA`), Tandy (`.T16`) and CGA (`.CGA`). WROOT loads one of the
drivers `EGA.DRV`, `TANDY.DRV`, `CGA.DRV` or `HERC.DRV` and calls it through a table of 17
entries that starts at file offset 3, four bytes each. The WROOT functions in front of them:

| WROOT | EGA.DRV | Does |
|---|---|---|
| `unpack_pic(fd, offset, length, slot)` | 1c25 | unpack a `.PIC` into a slot |
| `put_frames(slot, x, y, left, right, flip, direct, frames)` | 1c94 | draw a list of frames on top of each other, cut off at left and right; flip 1 mirrors, 2 turns upside down; direct 1 draws on the screen instead of the hidden page (EGA only, the other drivers draw nothing then) |
| `load_screen(fd)` | 05f0 | load a full-screen picture (-1: show the last one again) |
| `load_pieces(fd)` | 0631 | load `MAZEDATA` |
| `fill_rect(rect, byte)` | 0735 | fill a rectangle of the hidden page |
| `show_rect(rect)` | 07b3 | copy a rectangle from the hidden page to the screen |
| `draw_piece(piece, or, mirror)` | 0a93 | draw a piece of the maze view; `mirror` is the piece whose place and width to use when drawing it mirrored, or -1 |

**Colours.** At the start WROOT sets the 16 palette registers (CS:1e43, Tandy CS:1e54), so the
numbers in the files are not the usual ones. In order they are black, white, light blue, light
magenta, light red, yellow, light green, light cyan, dark grey, light grey, blue, magenta, red,
brown, green, cyan.

**Pixels.** In `.EGA` files four bit planes follow one another, the lowest bit of the colour
first; the leftmost pixel is the highest bit of a byte. In `.T16` files the lines follow one
another with two pixels to a byte, the left one in the high half. Both hold the same pictures,
except for character 103 of `WFONT4`.

### Pictures: .PIC

The file is packed with run lengths: a count byte up to 7f is followed by that many bytes to
copy; from 80 on the next byte is repeated 256 - count times; 0 ends the file. The loader reads
4 KB at a time, so no run crosses from one 4 KB block into the next, and if a run ends one
byte before the end of a block, that last byte is skipped.

Unpacked, it starts with a 24-byte header per frame: offset of its tiles (word), width and
height in tiles, and 20 bytes with a bit for each tile, row by row, lowest bit first. A 0 bit is
an empty tile and takes no space. The first frame's offset is therefore the size of all headers.
Tiles are 8 x 8 pixels, 32 bytes, always in the four-plane EGA form. Colour 15 is see-through.

Frames are numbered from 1. Where they go is in the `picslot` record with the number in the
file name.

### The maze view: MAZEDATA

| Bytes | Contents |
|---|---|
| word, word | number of bitmaps (153) and of pieces (366) |
| 5 per bitmap | position (word, in units of 16 bytes, and a byte to add) from the end of these tables, width in bytes (8 pixels), height in lines |
| 5 per piece | bitmap, column on the screen (signed), line, first column of the bitmap to draw, number of columns (0: nothing) |
| the rest | the bitmaps, four planes each |

A piece is drawn over the full height of its bitmap. `draw_maze` in `include/mazeview.c` picks
the pieces.

The `.CGA` file has the same tables, with two bits per pixel for the bitmaps: lines one after the
other, two bytes for each byte of width. `.T16` has four.

On CGA and Hercules each of the 16 colours of a `.PIC` becomes one of four (`cga_dots` in
`src/DRV/cgapics.inc`): black 0; white and yellow 3; light blue, light green, light cyan, light
grey and green 1; the others 2. Colour 15 stays see-through.

### Screens, fonts and portraits

- **Screens** are 320 x 200. In `.EGA` each plane takes 8192 bytes (8000 used), in `.T16` the
  lines are 160 bytes. `.CGA` is the layout of CGA memory: even lines at 0, odd lines at 8192.
- **Fonts** have 128 characters of 8 x 8, 32 bytes each. `WFONT0.EGA` has a single plane (8 bytes
  per character) and gets its colour when drawn. In `.CGA` files characters take 16 bytes, two for
  each line.
- **Portraits**: a `WPORTn` file has 14 of 3 x 3 characters, numbered row by row.

## Sounds: .SND

The file starts with the size of a Huffman tree in bytes. The tree follows, in the form of
`MISC.HDR`, then the number of samples (word) and the packed samples. If the size is 0, unpacked
samples follow instead. Samples are 8 bits, unsigned.

The `sound` record has the file's length (0: play sound number `data` instead), the speed `slow`,
the volume, and `mode`: 1 waits until the sound ends, 2 doesn't interrupt another one. The player
at CS:1462 moves on by 255 - `slow` of 256 parts of a sample at each tick of a 16,572 Hz timer. So
the sample rate is `16572 * (255 - slow) / 256`: 10,940 Hz for the common value 86.

## Not known yet

- The fields still called `fNN` in the structs.
- Nothing in the `.CGA` files, but `media.py` can't draw them yet. Their layout above comes from the
  code of CGA.DRV; fonts, portraits and `MAZEDATA.CGA` drawn that way look right.
