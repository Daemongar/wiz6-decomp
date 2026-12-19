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
| `CS:4572-…`    | overlay code: one `.OVR` resident at a time; `ovmain_` is always at 4572 |
| `DS:0000-06BE` | resident initialized data |
| `DS:06BE-4FEE` | resident BSS |
| `DS:4FEE-…`    | overlay initialized data, then overlay BSS |

DGROUP is paragraph `0FD8` in the EXE image. Each overlay ends with Aztec's `$ovbgn`
entry stub (its header's entry field), followed by whatever library modules `ln` pulled
into it (`strcmp`, `atol`, `$lml`, …).

## Requirements

- Python 3, `objdump` (binutils, i8086 support)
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

`tools/dosrun.sh WORKDIR 'cmd' …` runs DOS commands with the Aztec environment set
(the work dir is `D:`, the compiler is `C:\AZTECC86`).

## Status

- [x] Module splitter
- [x] Library identification (all library code in every module is labelled)
- [ ] Decompiler project (Ghidra / rizin) with overlays as separate address spaces
- [ ] Per-function matching harness (compile C with `cc` 4.10d, compare against original)
- [ ] Data file formats (SCENARIO.DBS, MSG.DBS, *.PIC, *.SND, saves)
