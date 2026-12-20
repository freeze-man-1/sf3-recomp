#!/usr/bin/env python3
"""portaddr.py - find where code at an address in one XEX image sits in another build.

  portaddr.py <from.pe> <to.pe> <addr> [<addr>...]

Images are xexdump output (loaded layout, base 0x82000000). Instructions are compared with
relative branch displacements and immediates of lis/addi/loads/stores masked, over a window
around each address that grows until it matches exactly one place.
"""
import struct, sys

BASE = 0x82000000


def masked(data):
    n = len(data) // 4
    words = struct.unpack(f">{n}I", data[:n * 4])
    out = bytearray()
    for w in words:
        op = w >> 26
        if op == 18:            # b / bl: keep opcode, AA, LK
            w &= 0xFC000003
        elif op == 16:          # bc: keep BO/BI, AA, LK
            w &= 0xFFFF0003
        elif op in (14, 15) or 32 <= op <= 55 or op in (58, 62):  # addi, addis, loads/stores
            if ((w >> 16) & 31) != 1:   # keep stack-relative offsets
                w &= 0xFFFF0000
        out += struct.pack(">I", w)
    return bytes(out)


def find(src, dst, addr):
    off = addr - BASE
    for before, after in ((8, 16), (16, 32), (32, 64), (64, 128)):
        start = off - before * 4
        pattern = src[start:off + after * 4]
        hits, pos = [], dst.find(pattern)
        while pos != -1 and len(hits) < 3:
            if pos % 4 == 0:
                hits.append(pos)
            pos = dst.find(pattern, pos + 1)
        if len(hits) == 1:
            return hits[0] + before * 4 + BASE, before + after
        if not hits:
            return None, before + after
    return "ambiguous", before + after


def main():
    src = masked(open(sys.argv[1], "rb").read())
    dst = masked(open(sys.argv[2], "rb").read())
    for a in sys.argv[3:]:
        addr = int(a, 16)
        res, window = find(src, dst, addr)
        res = f"0x{res:08X}" if isinstance(res, int) else res
        print(f"0x{addr:08X} -> {res}  (window {window} instructions)")


if __name__ == "__main__":
    main()
