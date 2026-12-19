# wiz6-decomp

Decompilation workbench for *Wizardry VI: Bane of the Cosmic Forge* (DOS, 1990).

No game files are stored here. Point the tools at your own copy of the game.

## Toolchain (verified)

The game was built with **Manx Aztec C86 v4.10d**, small memory model, using Aztec `ln`
overlays. The linked runtime library (`$begin`, `Croot`, `format`, `malloc`, `ovloader`, …)
is byte-identical to the v4.10d `C.LIB`, `OVLD.O` and `OVBGN.O` once relocated addresses
are accounted for.

## Memory layout

| Range | Contents |
|---|---|
| `CS:0000-36DC` | resident game code (WROOT.EXE) |
| `CS:36DC-4572` | resident Aztec library (`ovloader_` … `rsvstk_`) |
| `CS:4572-…`    | overlay code: one `.OVR` resident at a time; `ovmain_` is at 4572 except in WMEXE (7230) and WMNPC (6a6d) |
| `DS:0000-06BE` | resident initialized data |
| `DS:06BE-4FEE` | resident BSS |
| `DS:4FEE-…`    | overlay initialized data, then overlay BSS |

DGROUP is paragraph `0FD8` in the EXE image. Each overlay ends with Aztec's `$ovbgn`
entry stub (its header's entry field), followed by whatever library modules `ln` pulled
into it (`strcmp`, `atol`, `$lml`, …).

## Requirements

- Python 3, `objdump` (binutils, i8086 support)
- Ghidra 12.1 (for the decompiler project)
- `dosbox-x` (the DOS toolchain runs in it without a window)
- Aztec C86 4.10d installed at
  `~/Games/gog/wizardry-6-bane-of-the-cosmic-forge/compilers/AztecC86`
  (override with `AZTEC=/path/to/AztecC86`)
- Game files at `~/Games/gog/wizardry-6-bane-of-the-cosmic-forge/HDD/wizardry`
  (override with `GAME=/path`)

## Usage

```sh
tools/run_all.sh
```

which runs:

1. `tools/split.py`: splits WROOT.EXE and every `.OVR` into `build/split/<MODULE>/{code,data}.bin`
   plus `build/split/modules.json` (load addresses, sizes, BSS, entry points).
2. `tools/libref.py`: builds reference EXEs that contain every public symbol of `C.LIB`
   (and `OVLD.O`, `OVLDPATH.O`, `OVBGN.O`). Each is linked twice, the second time shifted
   by padding, so relocated operands can be found by diffing the two (`build/libref/`).
3. `tools/libmatch.py`: finds those functions in every module with relocated operands
   masked, rejects matches whose calls disagree with known labels, and names the data
   and callees they touch. Writes `build/labels/<MODULE>.sym` and `build/labels/report.txt`.

### Ghidra

```sh
tools/ghidra_import.sh            # after run_all.sh; about 2 minutes for all modules
```

This builds `ghidra/Wiz6.gpr` (open it in the Ghidra GUI) with one program per module.
Each overlay program also contains the root code, so calls into the root resolve, and
mirrors runtime memory: `CODE` at `1000:0000`, `DGROUP` at `1FD8:0000`, with `DS`/`SS`
set to DGROUP for the decompiler. Library functions are labelled by their C names
(Aztec's trailing `_` is dropped) with the prototypes from `tools/ghidra/aztec_lib.h`.
Every `push bp; mov bp,sp` prologue is seeded as a function, and all functions use
`__cdecl16near`.

#### Names

```sh
tools/sync_names.sh               # close the project in Ghidra first
```

`names.txt` (in git) and the Ghidra programs are kept in step. Name things in either
place: in Ghidra (any program) or by editing `names.txt`, then sync. A name for root code
or data (CS below 4572, DS below 4FEE) is shared by all 12 programs; overlay names stay in
their overlay. The merge is three-way against the last sync (`ghidra/.names_base.json`):
a change on one side wins, and changes on both sides that disagree are reported as
conflicts, with `names.txt` kept. Removing a name on either side removes it everywhere.
Programs re-imported since the last sync get their names back rather than losing them,
and `ghidra_import.sh` runs a sync itself at the end. `cmatch.py` reads `names.txt`
too, so source can use these names in place of `sub_XXXX`/`dat_XXXX`.

A reference decompilation of every function is written to `build/ghidra/decomp/<MODULE>.c`.
Modules already in the project are skipped so your GUI annotations survive. Use
`FORCE=1 tools/ghidra_import.sh MODULE` to re-import one (this discards its edits).
Ghidra is taken from `~/.local/ghidra_12.1.4_PUBLIC` (override with `GHIDRA=`).

### Sketches

`python3 -I tools/sketch.py MODULE ADDR|all` prints pseudo-C for one function or a whole
overlay, folded from Aztec's code patterns with the known struct fields filled in. It is the
quickest starting point for writing the C.

### Shared functions

Overlays carry copies of the same functions. `python3 -I tools/shared.py MODULE` lists the
closest function elsewhere for each of a module's functions (1.000 = same instructions).
`tools/shared.py WTREA WDOPT:46ae:4bb5` prints how the addresses in one pair differ, so the
finished C can be copied with a search and replace.

### Messages

`python3 -I tools/msg.py 5dc-5e7` prints messages from your copy's MSG.DBS by hex number, which
helps to name things: code refers to all its text by number. Don't commit its output.

### Game data

`python3 -I tools/data.py` shows items, monsters, maps, characters and saved games, and
`python3 -I tools/media.py all` writes the pictures and sounds to `build/media`. Both have a
`check` command. [FORMATS.md](FORMATS.md) describes the files. Don't commit the output.

### Building the whole game

```sh
tools/build.py            # compile and link everything, compare the files with the game's
tools/play.sh             # build it and play it in dosbox-x
```

`build.py` (7 seconds) compiles `src/`, links WROOT.EXE, the eleven overlays and the four graphics
drivers with Aztec's linker, and compares all sixteen files byte for byte. They are identical, except for 53 bytes in
WMEXE.OVR that the makers patched by hand. `tables.c` and `vars.c` of each module define its
tables and shared variables.

To change the game, edit `src/` and run `play.sh`. It runs in its own copy of the game in
`build/play`, where its saved games stay too, and includes the hand-made patch as C
(`#ifdef PLAY`). Addresses may move, but there is little room: code of the main program and an
overlay together must stay below 64 KB, and WPCVW, the largest, has 456 bytes left. `build.py`
stops if an overlay gets too big.

### Testing a changed game

```sh
tools/replay.py --build build/game-play     # the same keys in the original and in your build
tools/moved.py && tools/replay.py           # the same for a build with everything moved
tools/replay.py --build build/game-play --keys '{enter *17}{up}' --show /tmp/screens.png
```

`replay.py` starts both games in dosbox-x without a window, types the same keys and clicks the same
places, and compares every screen, the random numbers, the files opened and the saved games. It
needs nothing but the keys, because the game's random numbers depend only on how often it looked
for a key. It is for changes that should change nothing, such as moving code around; after a
change to the rules, the first difference shows where the two games part. `quick` (the default)
takes about 20 seconds, `all` starts a game on every square where something happens and takes
about ten minutes. `--show` draws the screens, which is also the fastest way to look at a change.

`moved.py` builds a copy of the sources with all code shifted, the variables in another order and
gaps between them. It plays exactly like the original, so nothing in the sources depends on an
address. Data that must stay together, such as what one `read` fills, has to be in one struct.

### Matching decompilation

Source lives in `src/<MODULE>/*.c`, written in K&R C for Aztec C86 4.10d. Check it with

```sh
tools/cmatch.py WINIT src/WINIT/load.c     # one file: MATCH, or a side-by-side diff
tools/asmmatch.py                          # WROOT's assembler source
tools/drvmatch.py                          # the graphics drivers, src/DRV
tools/check_all.sh                         # every file and the whole build, with a summary

# one function from the middle of a file (keeps the declarations, drops the other bodies)
tools/only.py src/WBASE/base.c gauge /tmp/t.c && tools/cmatch.py WBASE /tmp/t.c --only gauge
```

Shared structs and externs go in `include/wiz.h`; the harness copies `include/*.h`
into the compile directory. Aztec keeps only 8 significant characters in external
names, so names such as `put_glyph`/`put_glyph2` collide.

`cmatch.py` compiles the file in dosbox-x, then links it at its real address between
generated layout objects that define every external symbol at its real game address.
Calls, jumps and global data addresses are compared as resolved bytes, not masked.
References to the file's own data (string literals) are linked at DS:F000, and the
harness checks that the text they point to matches the game's.

Rules:
- Name a function `sub_XXXX` (its CS offset) or give it a name in `names.txt`.
  Refer to other code as `sub_XXXX` and to data as `dat_XXXX` (its DS offset), or by a
  `names.txt` name. Library functions use their normal names (`open`, `strcpy`, …).
- A file's functions must be consecutive in the game, in file order.
- Declare game globals `extern`. Locals are allocated downwards in declaration order.
- Where the game's machine code was edited by hand after compiling, no C can match. Mark it
  `/* patched: 0xFROM-0xTO why */`; differences there are reported as hand-patched, and the
  size must still be equal. Use it only as a last resort. The one known case
  is in WMEXE `cast_spell`.
- Compiler flags go in a `/* cflags: ... */` comment. So far everything matches with no flags.

The part of WROOT that was written in assembler is in `src/WROOT/asm/`, for Aztec's `as`.
`asmmatch.py` assembles and links it at CS:1462, compares every byte with the game and checks
its public names against `names.txt`. The graphics drivers are in `src/DRV/`; `drvmatch.py` does
the same for them.

`tools/dosrun.sh WORKDIR 'cmd' …` runs DOS commands with the Aztec environment set
(the work dir is `D:`, the compiler is `C:\AZTECC86`).

## Status

- [x] Module splitter
- [x] Library identification (all library code in every module is labelled)
- [x] Ghidra project: 1,070 functions, all decompile; all 158 switch jump tables recovered
- [x] Matching harness (`tools/cmatch.py`)
- [x] WROOT C code (CS:0000-1462, 38 functions) matches byte-for-byte
- [x] WROOT hand-written assembler code (CS:1462-36DC, 8,826 bytes: sound, windows, text, keyboard, random numbers) matches
- [x] The graphics drivers EGA.DRV, CGA.DRV, HERC.DRV and TANDY.DRV (assembler, 32,824 bytes) match
- [x] The whole game builds from source, identical to the original (`tools/build.py`)
- [x] A build with everything moved plays exactly like the original (`tools/moved.py`, `tools/replay.py`)
- [x] WINIT overlay C code (CS:4572-575d, 16 functions) matches
- [x] WBASE overlay C code (CS:4572-7e9f, 46 functions) matches
- [x] WMELE overlay C code (CS:4572-92e8, 61 functions: combat setup, monster groups, animation, maze view) matches
- [x] WMAZE overlay C code (CS:4572-dbd0, 128 functions: movement, camp, events, doors, lock picking, maze view) matches
- [x] WDOPT overlay C code (CS:4572-9e8f, 69 functions: Use and Cast menus, spell effects, automap) matches
- [x] WPCMK overlay C code (CS:4572-a168, 75 functions: character creation and roster) matches
- [x] WPOPS overlay: combat round commands (62 functions, CS:4572-aa65)
- [x] WMEXE overlay: carries out the combat round: attacks, spells, items, breath (93 functions, CS:4572-f2c2)
- [x] WTREA overlay: treasure: chests and their traps, sharing gold, experience and items (85 functions, CS:4572-ba8f)
- [x] WMNPC overlay: meeting people: their scripts, trade, theft, spells and typed conversation (140 functions, CS:4572-f6ca)
- [x] WPCVW overlay: the character sheet: items, equipment, spells, trading, class changes, gaining levels (101 functions, CS:4572-fadb)
- [x] Name sync between `names.txt` and all Ghidra programs (`tools/sync_names.sh`)
- [x] Name the functions, globals and struct fields the C code uses
- [x] Data file formats: described in [FORMATS.md](FORMATS.md), with tools to read them
