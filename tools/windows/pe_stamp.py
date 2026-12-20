#!/usr/bin/env python3
"""Gives a Windows program the PDB GUID a player's PC gives it, so the two are byte-identical.

    tools/windows/pe_stamp.py <program.exe>

lld (MinGW) writes the program's debug directory with the GUID of its PDB, which it takes from a
hash of the PDB. The PDB holds the folders the program was linked in, which differ between our
build and a player's build kit, so the GUID would too. This replaces it with the first 16 bytes of
the SHA-256 of the program with the GUID zeroed (everything else in the program is the same on
both), and writes the same GUID into the PDB next to the program (<name>.pdb), so debuggers and
crash reports still match the two.

The build runs it after linking sf3 and sf3_retail (CMakeLists.txt); spectralforce3 --prepare does
the same on Windows (src/spectralforce3.cpp, StampProgram). The two must stay the same.
"""
import hashlib
import os
import struct
import sys


def u16(b, o):
    return struct.unpack_from("<H", b, o)[0]


def u32(b, o):
    return struct.unpack_from("<I", b, o)[0]


def codeview_guid_offset(exe):
    """The file offset of the GUID in the program's CodeView (RSDS) debug record."""
    pe = u32(exe, 0x3C)
    if exe[pe:pe + 4] != b"PE\0\0":
        sys.exit("pe_stamp: not a PE file")
    coff = pe + 4
    sections, opt_size = u16(exe, coff + 2), u16(exe, coff + 16)
    opt = coff + 20
    if u16(exe, opt) != 0x20B:
        sys.exit("pe_stamp: not a 64-bit program")
    debug_rva, debug_size = u32(exe, opt + 112 + 6 * 8), u32(exe, opt + 112 + 6 * 8 + 4)

    def offset(rva):
        for i in range(sections):
            s = opt + opt_size + 40 * i
            va, raw_size, raw = u32(exe, s + 12), u32(exe, s + 16), u32(exe, s + 20)
            if va <= rva < va + raw_size:
                return raw + rva - va
        sys.exit("pe_stamp: the debug directory is in no section")

    if not debug_size:
        sys.exit("pe_stamp: the program has no debug directory")
    table = offset(debug_rva)
    for i in range(debug_size // 28):
        entry = table + 28 * i
        if u32(exe, entry + 12) == 2:  # IMAGE_DEBUG_TYPE_CODEVIEW
            record = u32(exe, entry + 24)
            if exe[record:record + 4] == b"RSDS":
                return record + 4
    sys.exit("pe_stamp: the program has no CodeView record")


def pdb_guid_offset(pdb):
    """The file offset of the GUID in the PDB's info stream (stream 1)."""
    if not pdb.startswith(b"Microsoft C/C++ MSF 7.00\r\n\x1aDS\0\0\0"):
        sys.exit("pe_stamp: the PDB is not an MSF 7.00 file")
    block, dir_bytes, map_addr = u32(pdb, 32), u32(pdb, 44), u32(pdb, 52)
    dir_blocks = (dir_bytes + block - 1) // block
    dir_block_list = [u32(pdb, map_addr * block + 4 * i) for i in range(dir_blocks)]
    directory = b"".join(pdb[b * block:(b + 1) * block] for b in dir_block_list)
    streams = u32(directory, 0)
    sizes = [u32(directory, 4 + 4 * i) for i in range(streams)]
    sizes = [0 if s == 0xFFFFFFFF else s for s in sizes]  # a nil stream has no blocks
    first_block = 4 + 4 * streams + 4 * ((sizes[0] + block - 1) // block)  # stream 1's blocks
    return u32(directory, first_block) * block + 12  # Version, Signature, Age, then the GUID


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    path = sys.argv[1]
    exe = bytearray(open(path, "rb").read())
    at = codeview_guid_offset(exe)
    old = bytes(exe[at:at + 16])
    exe[at:at + 16] = bytes(16)
    guid = hashlib.sha256(exe).digest()[:16]
    exe[at:at + 16] = guid
    pdb_path = os.path.splitext(path)[0] + ".pdb"
    if os.path.exists(pdb_path):
        pdb = bytearray(open(pdb_path, "rb").read())
        p = pdb_guid_offset(pdb)
        if pdb[p:p + 16] not in (old, guid):
            sys.exit("pe_stamp: %s is not the PDB of %s" % (pdb_path, path))
        pdb[p:p + 16] = guid
        with open(pdb_path, "wb") as f:
            f.write(pdb)
    with open(path, "wb") as f:
        f.write(exe)


if __name__ == "__main__":
    main()
