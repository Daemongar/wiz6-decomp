# Handoff

Where the work stands and how to pick it up. Last updated 2026-12-19.

## State

- `tools/check_all.sh`: **914 C functions match (321,154 bytes), and so does the assembler source (8,826 bytes); 0 differ**. It also builds the whole program, and **all 16 files (WROOT.EXE, 11 overlays, 4 graphics drivers) come out identical to the game's** but for 53 bytes the makers patched by hand, see below (11 seconds in all).
- Done (byte-for-byte):
  - WROOT C code (CS:0000-1462)
  - WROOT assembler code (CS:1462-36DC), `src/WROOT/asm/` (see below)
  - The graphics drivers EGA.DRV, CGA.DRV, HERC.DRV and TANDY.DRV (32,824 bytes), `src/DRV/` (see below)
  - WINIT (`src/WINIT/`)
  - WBASE (`src/WBASE/base.c`)
  - WMELE (`src/WMELE/mele.c`, CS:4572-92e8, 61 functions)
  - WMAZE (CS:4572-dbd0, 128 functions): `maze.c` (movement, camp menu, save, flee), `view.c` (includes `include/mazeview.c`, shared with WMELE), `event.c` (maze events, doors, puzzles, lock picking)
  - WDOPT (CS:4572-9e8f, 69 functions): `dopt.c` (the out-of-combat Use and Cast menus, spell effects, the automap, spell and item lists), `view.c` (includes `include/mazeview.c`)
  - WPCMK (CS:4572-a168, 75 functions): `pcmk.c` (character creation: roster, race/sex/class, bonus and skill points, starting spells and items)
  - WPOPS (CS:4572-aa65, 62 functions): `pops.c` (a combat round's commands: party action menu, target picking, then the monsters' and allies' choices), `view.c` (includes `include/mazeview.c`)
  - WMEXE (CS:4572-f2c2, 93 functions): carries out the combat round. `exec1.c` (the physical attack `strike`, side effects of hits, sprites, message printing, use_charge; CS:4572-7230), `exec2.c` (spells `cast_spell`, items, breath, hide/run/move, the round loop `run_round`; CS:7230-d4c9), `view.c`
  - WTREA (CS:4572-ba8f, 85 functions): treasure after a fight (game_state 15) or in the maze (21). `trea.c` (chest menu, trap inspection, disarming and effects, sharing the loot; CS:4572-9c96), `view.c`
  - WMNPC (CS:4572-f6ca, 140 functions): meeting people in the maze. `npc.c` (pictures, windows, menus, member items, then from CS:6a6d `ovmain`, scripts, spells, trade, theft, the main loop), `talk.c` (the typed conversation parser; CS:bb01-d8d1), `view.c`
  - WPCVW (CS:4572-fadb, 101 functions): looking at a party member (game_state 0x11) and gaining levels after a fight (0x16). `cvw1.c` (sheet, menus, item lists, spell casting and learning; CS:4572-8891), `cvw2.c` (choosing members, using, trading and merging items, class changes, portrait, the main menu; CS:8891-b139), `cvw3.c` (what an item does, equipping, skills, levels; CS:b139-fadb)
- The data files are described in `FORMATS.md`. `tools/data.py` (records, maps, characters, saves) and `tools/media.py` (PNG, WAV) read them; `check` in both proves the layouts against the files. `data.py` takes its layouts from the structs in `include/`, so keep those headers parseable: plain fields, arrays and nested structs.
- **All of the game's own code is done:** WROOT.EXE, the eleven overlays and the four graphics drivers.
- The repo is private on GitHub (Daemongar/wiz6-decomp). Commit and push after each batch. Game files are never committed.

## The graphics drivers

`tools/drvmatch.py` builds `src/DRV/<name>.asm` and compares the whole file (half a second for all four; `-v` lists every difference). `build.py` and `play.sh` build them too.

- **Same tools as the game:** Aztec `as`, then `ln -o X.COM`. `ln` puts `E9 00 00` in front of every `.COM` file, so that jump isn't in the source.
- **Files:** `entry.inc`, `load.inc`, `mshow.inc`, `mouse.inc`, `click.inc` and `mark.inc` are the same in all four; a few `equ` lines at the top of each `.asm` hold the differences. `cga*.inc` is shared by CGA and Hercules, `arrow.inc` by EGA and Hercules. The order of the includes is the order in the game.
- **Interface:** 17 far entries from 103h, then the driver's copy of the block table, which WROOT fills in. The drivers read their parameters from the caller's frame, see `driver.inc`.
- **Mouse cursor:** it covers up to 3 x 3 character cells, marked with 40h in `blk_cells` while something is drawn. Drawing into a marked cell goes through a buffer, so the cursor never has to be hidden.
- **Differences between the cards:** only EGA can draw frames straight on the screen (`direct`); the others do nothing then. Hercules has no cursor for `show_rect`, and carries the EGA's arrow, but the program never uses a mouse with it.
- **Leftovers:** a copy of the way over the cursor's buffer in HERC.DRV and a few lone `ret`s are never reached.

## The whole build

`tools/build.py` compiles everything and links it as the makers did; nothing is told its address.

- **Commands:** `ln -r +c b800 +d 2000 -o WROOT.EXE <files> OVLD.O -lc` writes WROOT.EXE and WROOT.RSM. The two options leave room for the overlays. Each overlay is `ln -o X.OVR <files> OVBGN.O WROOT.RSM -lc`.
- **Order of variables:** file statics come first. Then come the shared variables, in the order in which the objects first mention them, whether they define them or not. Variables a file declares but never uses come last, in reverse order of declaration. So `vars.c` of WROOT lists the variables that only overlays use backwards; its first line says so. Declare a new variable in the right `vars.c`.
- **Headers:** their `extern` lines are under `#ifndef VARS`, because an `extern` before the definition would change that order.
- **File boundaries:** the data of each file starts on an even address. That showed that some files I had split were one: `npc.c` and `cvw3.c` were two each. A boundary after an even number of bytes can't be checked this way.
- **Structs from the link:** `DISK.HDR`, `MASTER.HDR` and the settings are one struct each (`include/hdr.h`), the music is `sounds[14]`, and the pictures of the camp are slots 2 and 4 of `picslots`. names.txt still has names for some members, such as `difficulty`, for Ghidra.
- **Unused:** nine ints after `school_colors`, two after `door_frame`, one next to `bottom_win`, 80 bytes at the end of WPCMK. `click_rects` has two bytes more than 20 rects.
- **Tested with everything moved:** `tools/moved.py` shifts all code and puts the 448 variables of the `vars.c` files in another order, with gaps. `replay.py all` then played 1,695 games (510,000 keys: every event square of the 16 maps, every person, all four graphics cards) and all were the same as in the original. 807 of the 894 functions counted ran; `-v` lists the rest, mostly the automap (WDOPT), spells cast at a chest (WTREA), and buying and selling (WMNPC).
- **`PLAY`:** `build.py --play` (used by `play.sh`) defines it. It replaces the hand patch below with C.

## Comparing two builds (`tools/replay.py`, `tools/feed.asm`, `tools/moved.py`)

- **Why it is exact:** the three random seeds step only in `key_ready` and `rand16`, and one starts from the BIOS clock. `feed.asm` is loaded before the game, sets that seed, and hands out keys after a number of polls instead of after some time. Sound and waits take no polls, so nothing depends on speed.
- **How it gets around:** it changes the start in `NEWGAME.DBS` to the square of any event, and gives the party in `PCFILE.DBS` hit points, spells and items (`Scenes`). Keys are random, by style.
- **Coverage:** breakpoints on the first byte of 894 functions (those that begin with `push bp`), only in the run of the original.
- **What it can miss:** a wrong address in code that ran shows up only if it holds another value. Of errors planted by hand in instructions that ran, one game noticed about half. So more games help, and a build from `moved.py` with another seed moves everything elsewhere.
- **What it found:** `startup` read MSG.HDR into `msg_nblocks` and on into the array behind it, and the header of PCFILE.DBS ran on into `pc_status`. They are one struct each now (`msghdr`, `pchdr`); the program is the same.
- **In dosbox-x:** fixed cycles, because with `max` the game now and then hangs while a sound plays, and at 20000 one key sequence always does; that is the original, and I didn't look for the cause. Its Hercules card shows no vertical sync, which the game needs to find the card, so `feed.asm` skips that test.
- **Bug in the game:** if the card isn't found, `video_init` still loads a driver, with a name that was never set.
- **Tandy:** the screen is the top of main memory there. A resident program of 47 KB pushed the sounds into it, so `feed.asm` keeps only what it uses.

## Suggested next step

Nothing is left to decompile, and a changed build is safe to make (see above). What could follow: changes to the game itself, such as fixing the bugs noted here, or `media.py` for the `.CGA` files, whose layout is now known from the drivers.

All functions and variables the C uses have names, apart from one that is written but never read (`dat_5280`). The struct fields still called `fNN` are ones the C code never reads. `tools/data.py` shows what is in a field across all records.

What worked for WTREA, WMNPC and WPCVW: sketch the whole overlay, put all names in `names.txt` with a script, copy the shared functions by script (address map from `shared.py`), write the rest from the sketch in one go, then run `alldiff.sh`. In WMNPC 95 of the 115 functions outside the view matched on the first compile, in WPCVW 92 of 101. `tools/msg.py` shows the texts behind message numbers, which explains most of the code. Overlays that include `mazeview.c` only need `view.c` plus names.txt entries: CS names at the WMAZE address plus the code delta, and the view's BSS names (vdepth ... vk_sider) at the WMAZE address plus the BSS delta (WDOPT: +0x5b8 code, +0x3d2 BSS; WPOPS: +0x118e code, WDOPT's BSS - 0x398; WTREA: +0x1c00 from WDOPT's code, its BSS - 0x190; WMNPC: +0x583b from WDOPT's code, its BSS + 0x1692). Get the deltas by comparing the `draw_maze` disassembly. `struct maze` and `struct mevents` are now in `include/maze.h`; the party position is DS:4f9a (facing), 4f9c (map z), 4f9e (y), 4fa0 (x). Event records: `mevents.kind[]` is the event type (dispatcher `run_events`, CS:c8eb).

## Workflow per overlay

1. **Dump function boundaries and disassembly.** Overlay code starts at CS:4572; data and BSS start at DS:4FEE. File offset in `build/split/<MOD>/code.bin` = address - 0x4572. The WMELE session dumped one text file per function into a scratch dir. The splitter can produce these again; the rizin/REA tools also work.
   - Check the boundaries: WMELE had a 12-byte function with no stack frame (92dc) hidden inside the "last" one.
2. **Sketch it:** `python3 -I tools/sketch.py <MOD> all > file` gives pseudo-C for the whole overlay in a second (aN = parameter at bp+N, vN = local at bp-N, rN = a call's result, (c) = signed char). With it, 39 of WMEXE's 47 second-file functions matched on the first compile. Constant ternaries show as `if (c) { ax = F; goto }; ax = T`.
3. **Write C in `src/<MOD>/<file>.c`** with `#include "wiz.h"`. Match it:
   `python3 -I tools/cmatch.py <MOD> src/<MOD>/file.c`
   - dosbox-x runs with `cycles=max` and turbo (`tools/dosrun.sh`), so a match takes 1-2 s. Each source file has its own work directory, `build/cmatch/<MOD>-<file>`, and check_all.sh runs several at once.
   - A hung compile is stopped after 30 s (`DOSRUN_TIMEOUT`).
   - **A hang usually means an undeclared identifier.** The Aztec compiler waits at an error prompt instead of exiting.
4. **Single-function iteration.** `tools/onediff.sh MOD SRC FUNCTION` prints only the instructions that differ, aligned even when the size is wrong. `tools/alldiff.sh MOD SRC` does that for every function of a file in parallel: write a whole module, run it, and fix what it lists. For quick A/B tests of a variant, copy the file, apply a string replacement and cmatch it.
5. **Decode switch jump tables from code.bin.**
   - Dense switches use `cmp ax,N; jae` followed by a CS table of N words.
   - Sparse switches use `repnz scasw` over a values table.
   - Code order follows source case order, which can differ from the table order (WMELE 898a's source order is 3,1,4,0,2,5).
6. **Names go in `names.txt`.**
   - Root names are for CS<4572 and DS<4FEE. Use the module prefix for overlay CS and overlay BSS (e.g. `WMELE  DS:51a6`).
   - External names are significant to only 8 characters, so don't add clashes.
   - Then run `tools/sync_names.sh` with the Ghidra GUI closed.
7. **Finish each module:** run `tools/check_all.sh`, update the README status, commit and push.

## The assembler code (WROOT)

`src/WROOT/asm/wroot.asm` includes the `.inc` files in the order of the game. `tools/asmmatch.py` assembles it with Aztec's `as`, links it at CS:1462, compares every byte and checks the public names against `names.txt` (`-v` or a file name shows differences). It takes under a second, and `check_all.sh` runs it too. `as` chooses exactly the game's encodings, so the original was written for it.

- **`as` quirks:** a forward `jmp` is 3 bytes unless written `jmp short`. `jmp $+3` and `word ptr cs:label+1` on a code label don't work, so an instruction that the program changes has `name label byte` in front of it. objdump prints the operands of `xchg` the other way round.
- **Windows:** `win_list` is sorted by `layer`, and `blk_cells` has the number of the window that owns each screen cell, with bit 7 set when it has to be drawn again.
- **Random numbers:** Wichmann and Hill's generator, 0 to 29997. `rnd` in `util.c` takes the remainder.
- **Sound devices:** 0 PC speaker, 1 and 4 AdLib (a volume register as converter), 2 and 3 a chip that looks like an AY-3-8910 with a converter on a port, at 220h unless set otherwise. What 2 and 3 are is a guess from the registers.
- **Bug in the game, harmless:** the loop that measures the machine waits for a timer tick in `patch_spk+1`, but `tick_isr` counts in `levels`. It ends only because `tick_isr` doesn't save AX. Checked in dosbox-x by looking at memory.
- **Bug in the game:** a jump is missing after a `cmp`, so `cpu_class` is only ever 0 (fast) or 2 (slow), never 1. Slow machines play sounds while the program waits, fast ones from the timer interrupt.
- **Never called:** `wait_n` and `win_top`.

## Characters and items (WPCVW)

- **Two source files:** the second half (from CS:b139) has its own copies of `set_cell`, `msg_at`, `msg_puts` and `glyph4_at` (here `cell_set`, `text_at`, `text_puts`, `icon4_at`), and its strings start on a new word at DS:5192. So the original had a separate file there.
- **Item record** (`struct itemrec`, `db_io` type 1): described now except +49 and flag bits 1, 0x10 and 0x20. `use` 1-6 are the special uses in `use_item`, `gift` the one-time effect when first put on (`equip_menu`: 1-8 a stat, 9 swings, 10 attacks, 11 heal, 12 a year younger, 13 hit points).
- **Item flags** (`struct item` `flags`): 1 equipped, 2 cursed, 4 fits the second hand, 8 two hands, 0x40 can't be dropped. The record's own flags use other bits (8 and 4 for the two hands, 2 for can't be dropped).
- **Levels:** experience tables are `db_io` type 0, 16 longs per class; from level 16 on each level costs the same. After a class change `old_level` keeps the old level, and until it is reached again levels give 1 hit point and no to-hit.
- **Merging:** nine recipes at DS:0546 (two items, result).

## Hidden copy protection

`fight_ptr` points at `fight_mon` only after the question from the manual has been answered (`protection` in WBASE; `get_line` also sets it once three characters are typed). Until then it points at `cracked`. If the question is cut out of the program, the first encounter writes its monster number to `cracked`, and from then on `strike` in WMEXE rolls 0 for every attack, which always misses.

## Treasure data (WTREA)

`loot_rec` is the treasure number (-1 = none; from the maze event or the monster record) and `fight_exp` the experience won. `db_io` type 7 reads a 0x28-byte record, `struct chest` in `wiz.h`: six loot entries (`a`, `b`, kind, percent chance; kind 1 = gold from b to a, 2 = item number a + rnd(b), 4 = experience a * b), a bit set of possible traps at +24, and the chest picture at +27 (0 = no chest). Trap names are messages 0x14b4 + trap number; 0 is no trap.

## People in the maze (WMNPC)

Structures are in `include/npc.h`. `ovmain` is at CS:6a6d, not at the start of the overlay.

- **Record** (`struct npc`, `db_io` type 5, number `npc_num` = DS:433a): name, eight events, 20 script numbers, message numbers for greeting, goodbye, rumors and topics, price percentages, two wanted items, gold, scripts run before each menu, the monster it fights as, picture, level, treasure record of its wares, sound.
- **Scripts** (`db_io` type 6, eight steps of `int a; unsigned char b, op`): `run_script` has a comment for each of the 45 ops. Return 1 means the meeting is over. Event bits are kept per map (`event_bits`, for good in `scen_hdr`) and per npc (`npc_flags`, for good in `npc_saved`).
- **Events** (`npc_event`): an action of the party (gave an item or gold, sold, bought, fought, parted, was caught stealing) is looked up in the record and runs a script.
- **Conversation** (`talk.c`): `expand` replaces synonyms, `parse_word` crosses out words it knows and fills `struct talk`, `clarify` asks back when something is missing, `respond` answers. The vocabulary is in messages 1b58-1c20. Topics are five messages each (word, who, what, how, where): the npc's own first, then the common ones from 1f40. A topic's first character minus a space is a link to an earlier topic with the same answers.
- **Bug in the game:** `give` does not declare `atol`, so gold is cut to 16 bits: giving 32,768 or more is refused or gives another amount.

## Codegen rules (Aztec C86 4.10d, default flags)

The longer list is in the README and the memory notes. These are the ones that matter most:

- **Locals:** allocated downward in declaration order; unused locals still take space (e.g. `char unused[0x322]`, or old struct temps).
- **Register variables:**
  - First `register` → SI, second → DI.
  - A `push di` with no DI use means a second register variable that is never used.
  - SI/DI are also used by the compiler itself for `[bx+si]` indexing and `rep movsw`.
  - A parameter loaded into SI at entry is a `register` parameter.
- **Loops:**
  - `for` jumps to a test at the bottom, unless the initial condition is constant-true.
  - `while` tests at the top.
  - `do/while` has no initial jump.
- **Ternaries:**
  - Both arms constant → `mov ax,F; cmp; j!c; mov ax,T`.
  - One constant arm → it is preloaded.
  - `&&`/`||` give the jump form.
  - Byte arms need `(unsigned char)` casts.
- **Assignment and comparison:**
  - `if ((x = f()) == K)` reuses the register; a separate `x = f(); if (x == K)` sometimes differs. Try both.
  - `x += f() + 1` differs from `x = f() + x + 1`.
  - `0 - x` gives `mov ax,0; sub`; `-x` gives `neg`.
- **Constants:**
  - A literal constant already in a register is reused. `sizeof(struct x)` is not.
- **Index expression order:**
  - Array index sub-expressions are evaluated in source order. If the game computes them in another order, write pointer arithmetic (`name[0][0] + (a*16 + b*32)`).
  - Constant offsets fold into the displacement (`a[i + 4]` gives `[bx+base+4]`). This is why the view arrays use `[d][off + 1]`.
- **Types:**
  - Struct-by-value parameters work.
  - Long K&R parameter lists are common; WMELE draw_square has 35 ints.
  - `unsigned char` vs `char` shows up as `sub ah,ah` vs `cbw`.
  - `char` params are read as bytes.
- **`(long)a * k / n`** compiles to `imul` followed by `$ldv`. `x * 100L / y` gives the same `imul` form.
- **Constant ternaries:** the false arm is preloaded and the jump is taken when the condition is false. `a >= b ? 0 : 1` gives `mov ax,1; cmp; jl; mov ax,0`.
- **for with constant init and constant bound** (`for (j = 0; j < 6; ...)`) has no initial jump; with a variable bound it jumps to the test.
- **A loop that stops matching though its C didn't change:** the compiler reads memory it never set, so its output for such a `for` loop can depend on what was there. `sheet_frame` in WPCMK changed when only a comment in `wiz.h` grew, and one more character in a comment brought it back. A loop in WMNPC depended on the length of the work directory's path; `dosrun.sh` now mounts every directory under the same name, so that can't happen any more. Change the length of a comment before looking for a mistake in the C.
- **while vs for:** `while (c) {...}` tests at the top and jumps back; `for` tests at the bottom. `continue` in `while (1)` jumps straight to the top, in `for (;;)` to the bottom.
- **`p->b -= 5`** is a single byte `add` only when `b` is signed `char`; `unsigned char` loads and widens it. `+= 2` becomes two `inc`s.
- **Boolean vs ternary:** `x = a || b;` and `x = a || b ? 1 : 0;` lay the 0 and 1 arms out in opposite order.
- **Unused locals** still take frame space; pad with them to fix the frame size (WMAZE camp_menu, riddle_ev).
- **Byte `+=`:** `p->b += rnd(6) + 6` loads the byte first, then calls; `p->b = p->b + rnd(6) + 6` calls first.
- **Dense switches** fill missing values with the end address, so a table entry that points to the end may have no `case` in the source.
- **`v == 9 ? 8 : v`** keeps v in ax (`push ax; cmp; pop ax`); `v != 9 ? v : 8` loads it twice.
- **Undeclared library functions** return int: `long amt = atol(s)` then shows a `cwd` after the call.
- **`ax` remembered across an if:** `if (k == 0) x = k;` stores `ax`, `x = 0` stores a constant. `(a - b) * 5` and `a * 5 - b * 5` are not merged, so write what the game computes.
- **Empty then-branch:** a `jne X ... X: jmp end` chain comes from `if (a || b) ; else if (...)`.
- **The compiler remembers `ax`/`bx`** across a statement boundary: `x = f(); if (x <= 0)` can compile to a bare `cmp ax,0`.
- **Struct return** (`struct dice mkdice()`) uses a hidden static in the file's BSS. Add `/* udata: 0xADDR */` to the source so cmatch maps that static to the game's address.
- **After `p->x += ...`** the compiler still knows bx = p, and the next statement uses direct memory operands (`cmp ax,[bx+8]`); after `p->x = ...` it reloads bx and goes through cx.
- **Names are significant to 8 characters:** `teleport` and `teleport_ev` collide, and so do any two names with the same first 8 characters.

## A hand patch in the game

`cast_spell` in WMEXE (CS:941b-9452) appears to have been edited in the binary after compiling: the caster-target level difference is skipped when the target group is 0xff. Evidence: a byte is stored as a word without widening (safe only because ah happens to be 0), and an int is compared as a byte. Neither occurs anywhere else in the modules done so far, and none of 675 source variants produced them. The C there is the likely original, chosen because it has exactly the same length. It is marked `/* patched: 0xFROM-0xTO ... */` (see the notes at the top of `tools/cmatch.py`).

Try hard before using that mark: `act` first looked patched too, but `m->sp += rnd(msg) + 1` instead of `m->sp = rnd(msg) + m->sp + 1` gave the exact code.

## Key shared structures

All are in `include/wiz.h`, `include/combat.h` (groups, members, monsters, sprites) or `include/maze.h`.

- `struct pc`: party member, 0x1b0 bytes, `party[]` at DS:43e8. `skill[]` starts at +0x134. `items[22]` +40, `slots[2]` +f0, `equip[8]` +110, `stats[8]` +12c (str int pie vit dex spd per kar), `skill[30]` +134, `resist[14]` +152, `ac[8]` +160, `spells[]` +188 (known-spell bits), `race` +19d, `sex` +19e, `klass` +19f.
- `struct item`: +0 item number, +2 weight, +4 kind, +6 charges, +7 flags (see Characters and items).
- `struct picslot`: picture slot, 0x13a bytes, `picslots[]`.
  - +6: width table
  - +39: y offsets
  - +7b: `cels[]`
  - +11c: `off[2][5][2]`
  - +134: `n`
- `struct group` (0x1a0 bytes) and `struct member` (0x2c bytes), in `groups[7]`. Group 0 is the party, 1-3 (up to 5) the monsters, 6 the allies. Action codes are in `member.action` (0 fight, 1 parry, 2 the party runs, 3 spell, 4 item, 5 move in the line, 6 hide, 7 slip away, 8 breath, 10 none), its arguments in `arg[2]`.
- `struct monster`: 0xde bytes, in `mon_recs[7]`. Record 0 is filled with the party member involved while an action runs.
- `grid[2][5]` (DS:4362) records which group stands at each combat position.
- `sprites[]` / `nsprites` form the combat draw list.
