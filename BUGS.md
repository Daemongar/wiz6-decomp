# Bugs in the original game

The sources here reproduce the game exactly, so its bugs are in them too. This is what has turned up so
far; none of it is changed here. A list for fixing, not for judging: it was 1990, with 16-bit integers
and no prototypes. The bugs in play are fixed in the native version,
[wiz6-native](https://github.com/Daemongar/wiz6-native).

## In play

| What happens | Why | Where |
|---|---|---|
| Giving a person 32,768 gold or more is refused, or gives another amount. | `atol` isn't declared, so C takes its result for a 16-bit `int`. | `give`, `src/WMNPC/npc.c` |
| The weight that a character can carry never goes up, however much strength or vitality they gain. | `maxload` is only set when the character is made; nothing that raises an attribute works it out again. | `roll_vitals`, `src/WPCMK/pcmk.c`; `raise_stats`, `src/WPCVW/cvw3.c` |
| Cursed items don't stick, so the spell Remove Curse does nothing. | Trading, dropping and the spell look at bit 2 of an item's `flags`, but nothing ever sets it, and `equip_menu` takes everything off without looking. 19 items have `curse` set in their record. The loop of the spell would also skip the item after each one it removes. | `equip_menu`, `src/WPCVW/cvw3.c`; `cast_effect`, `cvw1.c` |
| The highest level that a character has reached is forgotten when they change profession again before they are back at it. | `old_level` is set to the present level, even if it is higher already. | `change_class`, `src/WPCVW/cvw2.c` |
| When all skills are at 100, going up a level never ends. | The skill screen repeats until all points are spent, and none can be. | `skills_screen`, `src/WPCVW/cvw3.c` |
| When everybody's hands and bags are full, treasure with an item that can't be left behind never ends. | The loop goes on while there is such an item, and `take_item` finds no room for it. | `share_loot`, `src/WTREA/trea.c` |
| In a big fight the first member suddenly loses health and stamina and gets many conditions (the "mass status condition bug"), or the game beeps forever. | `add_sprite` makes room in its list before it checks whether the 12 places are taken. A 13th thing to draw is copied over `groups[0]`, which is right behind `sprites` in memory (DS:43A8), and from there it gets into the party's record. If it belongs at the end of the list, the check finds it, and beeps. Read from the code and the addresses; no fight with 13 was seen here. | `add_sprite`, `src/WMEXE/exec1.c`, also in WMELE and WPOPS |
| Going back to change a member's order in combat can mark the wrong monster as a target, or write a 1 far outside the table (DS:5943). | The table of targets is rebuilt with `tgroup` instead of `tgroup - 1`, and `tgroup` is 0xff for a member without a target. | `party_actions`, `src/WPOPS/pops.c` |
| Stamina above 327 is shown as a wrong percentage, 900 of 900 as 27%. | `sp * 100` runs over the 16 bits of an `int`; other gauges use `long`. | `draw_sheet`, `src/WPCVW/cvw1.c`; `raise_vitals`, `cvw3.c` |
| "Block" can be offered in combat to a member with nothing in the second hand, depending on what is in memory. | `items[equip[1]]` is read without a look at whether `equip[1]` is 0xff (nothing). | `party_actions`, `src/WPOPS/pops.c` |
| A member without a target looks at the status of one somewhere in memory. | `groups[tgroup]` is read with `tgroup` 0xff, as in `cast_spell` before it was patched. | `act`, `src/WMEXE/exec2.c` |
| Giving an item that can't be given up may end the trade. | Two `return`s have no value, so the result is what is left in AX; 1 ends the trade. | `give`, `src/WMNPC/npc.c` |
| The message when a monster blinks in or out gets a random last argument. | `say_action` takes four arguments, and these calls have three. | `run_round`, `src/WMEXE/exec2.c` |
| The mouse pointer leaves traces at the left edge after it was at the right one. | The part of the pointer that doesn't fit on the screen goes to the next lines. | the drivers |

## On some computers

| What happens | Why | Where |
|---|---|---|
| A Hercules card isn't found on a fast computer. | The test counts to 5,000 while it waits for the vertical sync; that takes less than one frame. | `try_herc`, `src/WROOT/asm/video.inc` |
| If the graphics card isn't found, the game opens a file with a random name before it gives up. | `video_init` goes on to load a driver although the name was never set. | `load_driver`, `src/WROOT/asm/video.inc` |
| A middle class of computer speed is never used. | A jump is missing after a `cmp`, so `cpu_class` is 0 or 2, never 1. | `count_tick`, `src/WROOT/asm/sound.inc` |
| Forcing something open and picking a lock are too fast: the bars are a blur, and a member who strains loses stamina so fast that they soon faint. | The loops don't wait, so each reading takes as long as drawing it: 15 ms in DOSBox with 3000 cycles, 5 with 10,000, 2 with 30,000. In one of 50 readings the member loses a point of stamina. | `pick_lock` (by strength) and `force_lock` (by skill), `src/WMAZE/event.c` |
| The karma of a new character rolls too fast to be read. | The same. | `roll_karma`, `src/WPCMK/pcmk.c` |
| At some speeds the game hangs while a sound plays. | Not known. In dosbox-x it happens with `cycles=max` now and then, and at 20,000 with one sequence of keys every time. | |

## Harmless

- `pick_char` (`src/WPCMK/pcmk.c`) returns nothing if there is no character, but the menu doesn't offer it then.
- A record from the database can be decoded a byte or two past the end of its buffer (`db_io`,
  `src/WROOT/msg.c`), and the tables of a picture and of the events are read one entry past their ends
  (`ncels[9]`; `find_event` with -1).
- The loop that measures the computer's speed waits for a counter that nothing counts (`patch_spk+1`
  instead of `levels`). It ends only because the timer interrupt changes AX behind its back.
  `src/WROOT/asm/sound.inc`
- `MSG.HDR` and the header of `PCFILE.DBS` were probably read into one variable and on into the next. Here
  each is one struct, which compiles to the same program.

## Changed after compiling

Two places in the game's files were edited by hand, after the compiler:

- **`cast_spell`** (WMEXE): the fix for the "level 7 spell bug", which makes monsters immune to Nuclear Blast,
  Deadly Air, Mind Flay and Word of Death. Those have no single target, so `tgroup` is 0xff, but the C compares
  the caster's level with that of `groups[tgroup]->m[0]` anyway. What it takes for a pointer there is the upper
  half of the second member's experience. Depending on that number the "level" can be so high that everything
  resists: with 1,638,405 points every cast is "UNAFFECTED!", with 1,048,581 they work. The fix leaves the
  comparison out. It isn't from Sir-Tech but by a player, Portable Gorilla, in 2010; the WMEXE.OVR used here is
  exactly the file of that patch. `src/` has the C from before it, marked `patched:`; `build.py --play` uses
  the fix.
- **The question from the manual** (`protection`, WBASE): the correct answer is overwritten with what the
  player typed, so every answer is right. That is in the sources as `#asm`, because the files from GOG
  have it.

See also "Hidden copy protection" in [NOTES.md](NOTES.md).
