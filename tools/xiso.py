#!/usr/bin/env python3
"""xiso.py - list or extract files from an Xbox 360 disc image (XDVDFS / XGD2/XGD3).

  xiso.py list <image.iso>
  xiso.py extract <image.iso> <path-in-image> <out-file>
  xiso.py extractall <image.iso> <out-dir>
"""
import os, struct, sys

SECTOR = 2048
MAGIC = b"MICROSOFT*XBOX*MEDIA"
PARTITIONS = (0, 0xFD90000, 0x89D80000, 0x2080000, 0x18300000)  # plain, XGD2, XGD1, XGD3, ...


def find_base(f):
    for base in PARTITIONS:
        f.seek(base + 32 * SECTOR)
        if f.read(20) == MAGIC:
            return base
    raise SystemExit("no XDVDFS header found")


def walk(f, base, sector, size, prefix=""):
    f.seek(base + sector * SECTOR)
    data = f.read(size)
    out = []
    stack = [0]
    seen = set()
    while stack:
        off = stack.pop()
        if off in seen or off + 14 > len(data):
            continue
        seen.add(off)
        left, right, start, length, attr, nlen = struct.unpack_from("<HHIIBB", data, off)
        if left == 0xFFFF:
            continue
        name = data[off + 14:off + 14 + nlen].decode("latin-1")
        path = prefix + name
        if attr & 0x10:
            out.append((path + "/", start, length, True))
            if length:
                out += walk(f, base, start, length, path + "/")
        else:
            out.append((path, start, length, False))
        if left:
            stack.append(left * 4)
        if right:
            stack.append(right * 4)
    return out


def entries(f):
    base = find_base(f)
    f.seek(base + 32 * SECTOR + 20)
    root, rsize = struct.unpack("<II", f.read(8))
    return base, sorted(walk(f, base, root, rsize))


def copy(f, base, start, length, dst):
    os.makedirs(os.path.dirname(dst) or ".", exist_ok=True)
    f.seek(base + start * SECTOR)
    with open(dst, "wb") as o:
        while length:
            chunk = f.read(min(length, 1 << 22))
            o.write(chunk)
            length -= len(chunk)


def main():
    cmd, iso = sys.argv[1], sys.argv[2]
    with open(iso, "rb") as f:
        base, ents = entries(f)
        if cmd == "list":
            for path, start, length, is_dir in ents:
                print(f"{length:12d}  {path}")
        elif cmd == "extract":
            want = sys.argv[3].lower()
            for path, start, length, is_dir in ents:
                if path.lower() == want:
                    copy(f, base, start, length, sys.argv[4])
                    return
            raise SystemExit("not found: " + sys.argv[3])
        elif cmd == "extractall":
            for path, start, length, is_dir in ents:
                dst = os.path.join(sys.argv[3], path)
                if is_dir:
                    os.makedirs(dst, exist_ok=True)
                else:
                    copy(f, base, start, length, dst)


if __name__ == "__main__":
    main()
