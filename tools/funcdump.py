#!/usr/bin/env python3
"""funcdump.py: disassemble retail functions with calls, strings and known names filled in.

Usage: python3 tools/funcdump.py <address> [<address> ...] [--devkit]
  --devkit  also print the matching devkit function, when funclist.py found one

Needs analysis/retail.pe, analysis/default.pe, analysis/retail_functions.tsv (funclist.py)
and labels/retail_labels.tsv. Uses capstone (~/xbox-recomp/.venv).
"""
import csv
import os
import struct
import sys

import capstone

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
from funclist import B, Image  # noqa: E402


def load_tsv(path):
    with open(path, newline="") as f:
        return {int(r["address"], 16): r for r in csv.DictReader(f, delimiter="\t")}


def dump(img, a, size, names, title):
    md = capstone.Cs(capstone.CS_ARCH_PPC, capstone.CS_MODE_32 | capstone.CS_MODE_BIG_ENDIAN)
    print(f"== {title} {a:08X} ({size} bytes){'  ' + names[a] if a in names else ''}")
    hi = {}
    for i in range(size // 4):
        x = a + 4 * i
        w = struct.unpack_from(">I", img.d, x - B)[0]
        r = list(md.disasm(img.d[x - B:x - B + 4], x))
        text = f"{r[0].mnemonic:8s} {r[0].op_str}" if r else f".long 0x{w:08x}"
        note = ""
        op, rd, ra, imm = w >> 26, (w >> 21) & 31, (w >> 16) & 31, w & 0xFFFF
        if op == 15 and ra == 0:
            hi[rd] = imm << 16
        elif op in (14, 24) and ra in hi:
            v = (hi[ra] + (imm - 0x10000 if op == 14 and imm & 0x8000 else imm)) & 0xFFFFFFFF
            s = img.string(v)
            note = f"; {v:08X} " + (repr(s) if s else names.get(v, ""))
        if op == 18:
            off = w & 0x3FFFFFC
            if off & 0x2000000:
                off -= 0x4000000
            t = (x + off) & 0xFFFFFFFF
            if t in names:
                note = f"; {names[t]}"
        print(f"  {x:08X}  {text:40s}{note}")


def main():
    args = [x for x in sys.argv[1:] if not x.startswith("--")]
    if not args:
        print(__doc__)
        return 1
    ret = Image(os.path.join(ROOT, "analysis", "retail.pe"))
    funcs = load_tsv(os.path.join(ROOT, "analysis", "retail_functions.tsv"))
    labels = load_tsv(os.path.join(ROOT, "labels", "retail_labels.tsv"))
    names = {a: f"{r['name']} [{r['status']}]" for a, r in labels.items()}
    dev = Image(os.path.join(ROOT, "analysis", "default.pe")) if "--devkit" in sys.argv else None
    for x in args:
        a = int(x.removeprefix("0x"), 16)
        f = funcs.get(a)
        if not f:
            print(f"{a:08X}: not a function start")
            continue
        dump(ret, a, int(f["size"]), names, "retail")
        if dev and f["devkit_address"]:
            d = int(f["devkit_address"], 16)
            # the devkit size: up to the next devkit function start in the list of matches
            size = int(f["size"]) + 64
            print(f"   (devkit match, similarity {f['devkit_similarity']}; size approximate)")
            dump(dev, d, size, {}, "devkit")
    return 0


if __name__ == "__main__":
    sys.exit(main())
