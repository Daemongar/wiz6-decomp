# Wizardry VI: Bane of the Cosmic Forge, decompiled

The complete source code of the DOS game (Sir-Tech, 1990), reconstructed from the program. Built with the
compiler the makers used, it gives **the same files as the game, byte for byte**: WROOT.EXE, the eleven
overlays and the four graphics drivers. All 914 C functions and all of the assembler code are done, with
names and comments.

It is a faithful copy, bugs and all, meant as a base to build on: to study how the game works, to
make mods, or to port it. The known bugs are in [BUGS.md](BUGS.md) and are not fixed here.

**No game files are here.** You need your own copy of the game, and to build the DOS version, the Aztec C
compiler.

| | |
|---|---|
| `src/` | the game: one directory for the main program (`WROOT`), one for each overlay, `DRV` for the drivers |
| `include/` | the shared structures, among them the records of all data files |
| `tools/` | building, comparing, testing, and reading the game's data |
| [FORMATS.md](FORMATS.md) | the data files: maps, monsters, items, texts, pictures, sounds, saved games |
| [NOTES.md](NOTES.md) | how the game and its parts work, and what the compiler does with C |
| [BUGS.md](BUGS.md) | bugs in the original |
| `names.txt` | names and addresses of everything in the original program |
| `game.sha256` | checksums of the game files this matches |

## Where to look

The main program stays in memory and loads one overlay at a time; `main` in `src/WROOT/main.c` picks it
by `game_state`. The overlays share the variables in `src/WROOT/vars.c`.

| Directory | What it does |
|---|---|
| `WROOT` | main loop, windows, text, messages, sound, files, random numbers, keyboard |
| `WINIT` | start, title screens |
| `WBASE` | main menu: choosing the party, starting and loading a game, settings |
| `WPCMK` | making characters |
| `WMAZE` | walking, the maze view, events, doors, camp, saving |
| `WDOPT` | using items and casting spells outside combat, the automap |
| `WMELE` | start of a fight: who is there, and the pictures |
| `WPOPS` | a round's commands, and what the monsters decide |
| `WMEXE` | carrying out the round: attacks, spells, breath |
| `WTREA` | chests, traps and sharing the loot |
| `WMNPC` | people: scripts, trade, theft, and the typed conversation |
| `WPCVW` | the character sheet, equipment, class changes, gaining levels |
| `DRV` | EGA, CGA, Hercules and Tandy graphics |

Overlays carry their own copies of many functions (the maze view is in seven of them), as the original does.

## Getting started

You need Linux or something like it, with

- Python 3 (Pillow only for pictures), `objdump` (binutils), `dosbox-x`
- the game. This matches the files in GOG's version, in `HDD/wizardry`; `game.sha256` has the checksums
- Aztec C86 4.10d, to build (not needed for reading, or for the data tools)

```sh
export GAME=/path/to/HDD/wizardry AZTEC=/path/to/AztecC86
tools/run_all.sh          # check the game files and take them apart (once)
tools/build.py            # build everything and compare it with the game: 16 of 16 files match
tools/play.sh             # build it and play it
tools/data.py map 0       # look at the game's data
```

Without `GAME` and `AZTEC` the tools look in `~/Games/gog/wizardry-6-bane-of-the-cosmic-forge`, under
`HDD/wizardry` and `compilers/AztecC86`.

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

## The tools in detail

`tools/run_all.sh` runs:

1. `tools/split.py`: splits WROOT.EXE and every `.OVR` into `build/split/<MODULE>/{code,data}.bin`
   plus `build/split/modules.json` (load addresses, sizes, BSS, entry points).
2. `tools/libref.py`: builds reference EXEs that contain every public symbol of `C.LIB`
   (and `OVLD.O`, `OVLDPATH.O`, `OVBGN.O`). Each is linked twice, the second time shifted
   by padding, so relocated operands can be found by diffing the two (`build/libref/`).
3. `tools/libmatch.py`: finds those functions in every module with relocated operands
   masked, rejects matches whose calls disagree with known labels, and names the data
   and callees they touch. Writes `build/labels/<MODULE>.sym` and `build/labels/report.txt`.

### Ghidra

Only needed to look at the original program itself; tested with Ghidra 12.1.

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
WMEXE.OVR that come from a patch by a player (see [BUGS.md](BUGS.md)). `tables.c` and `vars.c` of each module define its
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

## Rights

The game and its data belong to their owners; this is a reconstruction of their program, made to understand,
preserve and repair it, and has nothing to do with them. Nothing here works without your own copy of the
game. Please don't add game files, or text, pictures or maps taken from them, to this repo.
