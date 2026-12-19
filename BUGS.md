# Bugs in the original game

The sources here reproduce the game exactly, so its bugs are in them too. This is what has turned up so
far; none of it is changed here. A list for fixing, not for judging: it was 1990, with 16-bit integers
and no prototypes.

## In play

| What happens | Why | Where |
|---|---|---|
| Giving a person 32,768 gold or more is refused, or gives another amount. | `atol` isn't declared, so C takes its result for a 16-bit `int`. | `give`, `src/WMNPC/npc.c` |
| Going back to change a member's order in combat can mark the wrong monster as a target, or write a 1 far outside the table (DS:5943). | The table of targets is rebuilt with `tgroup` instead of `tgroup - 1`, and `tgroup` is 0xff for a member without a target. | `party_actions`, `src/WPOPS/pops.c` |

## On some computers

| What happens | Why | Where |
|---|---|---|
| A Hercules card isn't found on a fast computer. | The test counts to 5,000 while it waits for the vertical sync; that takes less than one frame. | `try_herc`, `src/WROOT/asm/video.inc` |
| If the graphics card isn't found, the game opens a file with a random name before it gives up. | `video_init` goes on to load a driver although the name was never set. | `load_driver`, `src/WROOT/asm/video.inc` |
| A middle class of computer speed is never used. | A jump is missing after a `cmp`, so `cpu_class` is 0 or 2, never 1. | `count_tick`, `src/WROOT/asm/sound.inc` |
| At some speeds the game hangs while a sound plays. | Not known. In dosbox-x it happens with `cycles=max` now and then, and at 20,000 with one sequence of keys every time. | |

## Harmless

- The loop that measures the computer's speed waits for a counter that nothing counts (`patch_spk+1`
  instead of `levels`). It ends only because the timer interrupt changes AX behind its back.
  `src/WROOT/asm/sound.inc`
- `MSG.HDR` and the header of `PCFILE.DBS` were probably read into one variable and on into the next. Here
  each is one struct, which compiles to the same program.

## Changed after compiling

Two places in the game's files were edited by hand, after the compiler:

- **`cast_spell`** (WMEXE): the fix for a bug. The C read past the end of `groups` for a spell without a
  target. `src/` has the C from before the fix, marked `patched:`; `build.py --play` uses the fix.
- **The question from the manual** (`protection`, WBASE): the correct answer is overwritten with what the
  player typed, so every answer is right. That is in the sources as `#asm`, because the files from GOG
  have it.

See also "Hidden copy protection" in [NOTES.md](NOTES.md).
