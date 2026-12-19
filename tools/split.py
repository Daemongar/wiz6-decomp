#!/usr/bin/env python3
"""Split Wizardry 6 (WROOT.EXE + *.OVR, Aztec C86 small model) into modules.

For each module this writes, under build/split/<MODULE>/:
  code.bin  - the module's code bytes, which load at code offset `code_org`
  data.bin  - its initialized data, which loads at DGROUP offset `data_org`
and build/split/modules.json describing every module.

Memory layout (Aztec C86 small model with ln overlays):
  CS:0000 .. root_code_end   resident code (game code + Aztec library)
  CS:4572 .. (per overlay)   overlay code, one overlay resident at a time
  DS:0000 .. root_data_end   resident initialized data
  DS:root_data_end .. 4FEE   resident BSS (zeroed by $begin)
  DS:4FEE .. (per overlay)   overlay initialized data, then overlay BSS

Usage: split.py [GAME_DIR] [OUT_DIR]
"""
import json
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
DEFAULT_GAME = os.path.expanduser(
    "~/Games/gog/wizardry-6-bane-of-the-cosmic-forge/HDD/wizardry")
DEFAULT_OUT = os.path.join(HERE, "..", "build", "split")

OV_MAGIC = 0xF2
OVR_HEADER = struct.Struct("<hHHHHHH")  # magic corg csize dorg dsize bss entry


def parse_mz(path):
    d = open(path, "rb").read()
    (sig, cblp, cp, nrel, hdrpar, minalloc, maxalloc, ss, sp, csum, ip, cs,
     reloff, ovno) = struct.unpack_from("<2s13H", d, 0)
    assert sig == b"MZ", "not an MZ executable"
    size = cp * 512 - (512 - cblp if cblp else 0)
    image = d[hdrpar * 16:size]
    relocs = [struct.unpack_from("<HH", d, reloff + 4 * i) for i in range(nrel)]
    return dict(image=image, ss=ss, sp=sp, cs=cs, ip=ip, relocs=relocs,
                minalloc=minalloc, extra=len(d) - size)


def trim_zero_tail(b):
    return len(b.rstrip(b"\0"))


def main():
    game = sys.argv[1] if len(sys.argv) > 1 else DEFAULT_GAME
    out = os.path.abspath(sys.argv[2] if len(sys.argv) > 2 else DEFAULT_OUT)
    os.makedirs(out, exist_ok=True)

    mz = parse_mz(os.path.join(game, "WROOT.EXE"))
    img = mz["image"]
    dgroup = mz["ss"] * 16              # DGROUP paragraph (also the one relocation target)
    code_seg = img[:dgroup]
    data_seg = img[dgroup:]

    # Overlay code origin, read from any overlay header; the root's code must
    # end at or before it, and everything from there to DGROUP must be zero.
    ovr_names = sorted(f for f in os.listdir(game) if f.upper().endswith(".OVR"))
    hdrs = {}
    for f in ovr_names:
        raw = open(os.path.join(game, f), "rb").read()
        magic, corg, csize, dorg, dsize, bss, entry = OVR_HEADER.unpack_from(raw)
        assert magic == OV_MAGIC, f"{f}: bad overlay magic {magic:#x}"
        body = raw[OVR_HEADER.size:]
        assert len(body) == csize + dsize, f"{f}: size mismatch"
        hdrs[f] = (raw, corg, csize, dorg, dsize, bss, entry)
    corgs = {h[1] for h in hdrs.values()}
    dorgs = {h[3] for h in hdrs.values()}
    assert len(corgs) == 1 and len(dorgs) == 1, "overlays disagree on origins"
    ov_corg, ov_dorg = corgs.pop(), dorgs.pop()

    root_code_end = trim_zero_tail(code_seg[:ov_corg])
    assert not any(code_seg[ov_corg:]), "non-zero bytes in overlay area"

    modules = []
    rdir = os.path.join(out, "WROOT")
    os.makedirs(rdir, exist_ok=True)
    open(os.path.join(rdir, "code.bin"), "wb").write(code_seg[:ov_corg])
    open(os.path.join(rdir, "data.bin"), "wb").write(data_seg)
    modules.append(dict(
        name="WROOT", kind="root", file="WROOT.EXE",
        code_org=0, code_size=ov_corg, code_used=root_code_end,
        data_org=0, data_size=len(data_seg), bss_end=ov_dorg,
        entry=mz["ip"], dgroup_para=mz["ss"], stack_top=mz["sp"],
        mz_relocs=[f"{s:04x}:{o:04x}" for s, o in mz["relocs"]],
    ))

    for f, (raw, corg, csize, dorg, dsize, bss, entry) in hdrs.items():
        name = f.rsplit(".", 1)[0].upper()
        mdir = os.path.join(out, name)
        os.makedirs(mdir, exist_ok=True)
        body = raw[OVR_HEADER.size:]
        open(os.path.join(mdir, "code.bin"), "wb").write(body[:csize])
        open(os.path.join(mdir, "data.bin"), "wb").write(body[csize:])
        modules.append(dict(
            name=name, kind="overlay", file=f,
            code_org=corg, code_size=csize, data_org=dorg, data_size=dsize,
            bss_size=bss, entry=entry))

    meta = dict(game_dir=os.path.abspath(game), overlay_code_org=ov_corg,
                overlay_data_org=ov_dorg, modules=modules)
    json.dump(meta, open(os.path.join(out, "modules.json"), "w"), indent=2)

    print(f"DGROUP para {mz['ss']:#06x}; overlays load at CS:{ov_corg:04x} / DS:{ov_dorg:04x}")
    print(f"{'module':8} {'code':>15} {'data':>15} {'bss':>6} entry")
    for m in modules:
        ce, de = m["code_org"] + m["code_size"], m["data_org"] + m["data_size"]
        bss = m.get("bss_size", m.get("bss_end", 0) - de)
        print(f"{m['name']:8} {m['code_org']:04x}-{ce:05x} {m['data_org']:04x}-{de:05x} "
              f"{bss:6x} {m['entry']:04x}")


if __name__ == "__main__":
    main()
