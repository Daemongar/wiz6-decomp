# Handoff

Where the work stands and how to pick it up. Last updated 2026-12-19.

## State

- `tools/check_all.sh`: **674 functions match (229,516 bytes), 0 differ** (takes a few seconds). 53 of those bytes are hand-patched in the game (see below).
- Done (byte-for-byte):
  - WROOT C code (CS:0000-1462)
  - WINIT (`src/WINIT/`)
  - WBASE (`src/WBASE/base.c`)
  - WMELE (`src/WMELE/mele.c`, CS:4572-92e8, 61 functions)
  - WMAZE (CS:4572-dbd0, 128 functions): `maze.c` (movement, camp menu, save, flee), `view.c` (includes `include/mazeview.c`, shared with WMELE), `event.c` (maze events, doors, puzzles, lock picking)
  - WDOPT (CS:4572-9e8f, 69 functions): `dopt.c` (the out-of-combat Use and Cast menus, spell effects, the automap, spell and item lists), `view.c` (includes `include/mazeview.c`)
  - WPCMK (CS:4572-a168, 75 functions): `pcmk.c` (character creation: roster, race/sex/class, bonus and skill points, starting spells and items)
  - WPOPS (CS:4572-aa65, 62 functions): `pops.c` (a combat round's commands: party action menu, target picking, then the monsters' and allies' choices), `view.c` (includes `include/mazeview.c`)
  - WMEXE (CS:4572-f2c2, 93 functions): carries out the combat round. `exec1.c` (the physical attack `strike`, side effects of hits, sprites, message printing, use_charge; CS:4572-7230), `exec2.c` (spells `cast_spell`, items, breath, hide/run/move, the round loop `run_round`; CS:7230-d4c9), `view.c`
  - WTREA (CS:4572-ba8f, 85 functions): treasure after a fight (game_state 15) or in the maze (21). `trea.c` (chest menu, trap inspection, disarming and effects, sharing the loot; CS:4572-9c96), `view.c`
- Not started: WMNPC, WPCVW, and WROOT's hand-written asm (CS:1462-36DC).
- `src/WPCVW/sub_fa10.c` is an early experiment, not real progress.
- The repo is private on GitHub (Daemongar/wiz6-decomp). Commit and push after each batch. Game files are never committed.

## Suggested next step

WMNPC (46 KB, 145 functions) next, then WPCVW (48 KB, 104 functions). `tools/shared.py MODULE` compares a module with the others: WMNPC has 48 functions identical to ones elsewhere and 23 close to one, WPCVW 34 and 12. In WTREA the shared ones were copied by script (address map from `shared.py`), the rest written from the sketch, and 50 of 59 matched on the first compile. WMNPC's `ovmain` is at CS:6a6d, not at the start: the code before it (combat sprites, message window, menus) is probably one or more separate source files. Overlays that include `mazeview.c` only need `view.c` plus names.txt entries: CS names at the WMAZE address plus the code delta, and the view's BSS names (vdepth ... vk_sider) at the WMAZE address plus the BSS delta (WDOPT: +0x5b8 code, +0x3d2 BSS; WPOPS: +0x118e code, WDOPT's BSS - 0x398; WTREA: +0x1c00 from WDOPT's code, its BSS - 0x190). Get the deltas by comparing the `draw_maze` disassembly. `struct maze` and `struct mevents` are now in `include/maze.h`; the party position is DS:4f9a (facing), 4f9c (map z), 4f9e (y), 4fa0 (x). Event records: `mevents.n[]` is the event type (dispatcher `run_events`, CS:c8eb).

## Workflow per overlay

1. **Dump function boundaries and disassembly.** Overlay code starts at CS:4572; data and BSS start at DS:4FEE. File offset in `build/split/<MOD>/code.bin` = address - 0x4572. The WMELE session dumped one text file per function into a scratch dir. The splitter can produce these again; the rizin/REA tools also work.
   - Check the boundaries: WMELE had a 12-byte function with no stack frame (92dc) hidden inside the "last" one.
2. **Sketch it:** `python3 -I tools/sketch.py <MOD> all > file` gives pseudo-C for the whole overlay in a second (aN = parameter at bp+N, vN = local at bp-N, rN = a call's result, (c) = signed char). With it, 39 of WMEXE's 47 second-file functions matched on the first compile. Constant ternaries show as `if (c) { ax = F; goto }; ax = T`.
3. **Write C in `src/<MOD>/<file>.c`** with `#include "wiz.h"`. Match it:
   `python3 -I tools/cmatch.py <MOD> src/<MOD>/file.c`
   - dosbox-x runs with `cycles=max` and turbo (`tools/dosrun.sh`), so a match takes 1-2 s. Each source file has its own work directory, `build/cmatch/<MOD>-<file>`, and check_all.sh runs several at once.
   - A hung compile is stopped after 30 s (`DOSRUN_TIMEOUT`). To stop one sooner, kill the stuck dosbox with:
     `pkill -f "cmatch/<MO>[D]-<file>\" -c d:"`
     The bracket trick keeps pkill from matching its own shell.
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

## Treasure data (WTREA)

`dat_43c4` is the treasure number (-1 = none; from the maze event or the monster record) and `dat_43c6` the experience won. `db_io` type 7 reads a 0x28-byte record, `struct chest` in `trea.c`: six loot entries (`a`, `b`, kind, percent chance; kind 1 = gold from b to a, 2 = item number a + rnd(b), 4 = experience a * b), a bit set of possible traps at +24, and the chest picture at +27 (0 = no chest). Trap names are messages 0x14b4 + trap number; 0 is no trap.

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
- **while vs for:** `while (c) {...}` tests at the top and jumps back; `for` tests at the bottom. `continue` in `while (1)` jumps straight to the top, in `for (;;)` to the bottom.
- **`p->b -= 5`** is a single byte `add` only when `b` is signed `char`; `unsigned char` loads and widens it. `+= 2` becomes two `inc`s.
- **Boolean vs ternary:** `x = a || b;` and `x = a || b ? 1 : 0;` lay the 0 and 1 arms out in opposite order.
- **Unused locals** still take frame space; pad with them to fix the frame size (WMAZE camp_menu, riddle_ev).
- **Byte `+=`:** `p->b += rnd(6) + 6` loads the byte first, then calls; `p->b = p->b + rnd(6) + 6` calls first.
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
- `struct item`: +0 item number, +2 weight, +4 kind, +6 charges, +7 flags (bit 0 = identified).
- `struct picslot`: picture slot, 0x13a bytes, `dat_36de[]`.
  - +6: width table
  - +39: y offsets
  - +7b: `cels[]`
  - +11c: `off[2][5][2]`
  - +134: `n`
- `struct group` (0x1a0 bytes) and `struct member` (0x2c bytes), in `dat_43a8[7]`. Group 0 is the party, 1-3 (up to 5) the monsters, 6 the allies. Action codes are in `member.f1e` (0 fight, 1 parry, 2 the party runs, 3 spell, 4 item, 5 move in the line, 6 hide, 7 slip away, 8 breath, 10 none), its arguments in `arg[2]`.
- `struct monster`: 0xde bytes, in `dat_43b6[7]`. Record 0 is filled with the party member involved while an action runs.
- `grid[2][5]` (DS:4362) records which group stands at each combat position.
- `sprites[]` / `nsprites` form the combat draw list.
