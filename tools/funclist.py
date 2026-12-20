#!/usr/bin/env python3
"""funclist.py: list every function of the retail build with the evidence for naming it.

Writes two files:
  analysis/retail_functions.tsv  every function, with strings, calls and its devkit match
                                 (game-derived, gitignored: never commit it)
  labels/retail_labels.tsv       the names, one row per labelled function (safe to commit)

Usage: python3 tools/funclist.py
Needs analysis/retail.pe and analysis/default.pe (xexdump), generated/retail and
generated/default (codegen), and labels/retail_labels.tsv if it already exists: its
rows are kept, so names added by hand or imported (tools/import_labels.py) survive.
"""
import collections
import csv
import hashlib
import json
import os
import re
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
B = 0x82000000
LABEL_FIELDS = ["address", "name", "status", "evidence", "source"]


def path(*p):
    return os.path.join(ROOT, *p)


class Image:
    """A memory image written by xexdump: file offset = address - 0x82000000."""

    def __init__(self, pe):
        self.d = open(pe, "rb").read()
        e = struct.unpack_from("<I", self.d, 0x3C)[0]
        n = struct.unpack_from("<H", self.d, e + 6)[0]
        opt = struct.unpack_from("<H", self.d, e + 20)[0]
        self.sections = []
        for i in range(n):
            o = e + 24 + opt + 40 * i
            name = self.d[o:o + 8].rstrip(b"\0").decode()
            vs, va = struct.unpack_from("<II", self.d, o + 8)
            self.sections.append((name, B + va, B + va + vs))

    def section(self, a):
        for name, lo, hi in self.sections:
            if lo <= a < hi:
                return name
        return None

    def words(self, a, n):
        return struct.unpack_from(">%dI" % n, self.d, a - B)

    def pdata(self):
        """Function starts and lengths from .pdata (begin, packed length in words)."""
        lo, hi = next((lo, hi) for name, lo, hi in self.sections if name == ".pdata")
        out = {}
        for o in range(lo - B, hi - B, 8):
            begin, packed = struct.unpack_from(">II", self.d, o)
            if begin == 0:
                break
            out[begin] = ((packed >> 8) & 0x3FFFFF) * 4
        return out

    def string(self, a):
        """A C string or big-endian UTF-16 string at a, or None."""
        if self.section(a) not in (".rdata", ".data"):
            return None
        o = a - B
        raw = self.d[o:o + 200]
        z = raw.find(b"\0")
        s = raw[:z if z >= 0 else 200]
        if len(s) >= 4 and all(32 <= c < 127 or c in (9, 10, 13) for c in s):
            return s.decode()
        # UTF-16BE: printable ASCII in the low byte, 0 in the high byte
        chars = []
        for i in range(0, 200, 2):
            hi_, lo_ = raw[i:i + 2] if i + 2 <= len(raw) else (0, 0)
            if hi_ == 0 and lo_ == 0:
                break
            if hi_ != 0 or not 32 <= lo_ < 127:
                return None
            chars.append(chr(lo_))
        return "L\"" + "".join(chars) + "\"" if len(chars) >= 4 else None


def functions(img, partition):
    """Starts from codegen's partition (all code it translated), sizes from .pdata when known."""
    starts = sorted(int(a, 16) for a in json.load(open(partition))["assignments"])
    pdata = img.pdata()
    out = {}
    for i, a in enumerate(starts):
        nxt = starts[i + 1] if i + 1 < len(starts) else a + 4
        out[a] = pdata.get(a) or nxt - a
    return out


def scan(img, a, size):
    """Strings referenced (lis + addi/ori pairs) and bl targets of one function."""
    hi = {}
    strings, calls = [], []
    for i, w in enumerate(img.words(a, size // 4)):
        op = w >> 26
        rd, ra, imm = (w >> 21) & 31, (w >> 16) & 31, w & 0xFFFF
        if op == 15 and ra == 0:  # lis rd, imm
            hi[rd] = imm << 16
            continue
        if op in (14, 24) and ra in hi:  # addi / ori rd, ra, imm
            v = hi[ra] + (imm - 0x10000 if op == 14 and imm & 0x8000 else imm)
            s = img.string(v & 0xFFFFFFFF)
            if s and s not in strings:
                strings.append(s)
        if op == 18 and (w & 1) and not (w & 2):  # bl
            off = w & 0x3FFFFFC
            if off & 0x2000000:
                off -= 0x4000000
            calls.append((a + 4 * i + off) & 0xFFFFFFFF)
        if op not in (14, 15, 24) and rd in hi:
            hi.pop(rd, None)
    return strings, calls


def mask(w):
    op = w >> 26
    if op == 18:
        return w & 0xFC000003
    if op == 16:
        return w & 0xFFFF0003
    if op in (10, 11, 14, 15, 24, 25) or 32 <= op <= 55 or op in (58, 62):
        return w & 0xFFFF0000
    return w


def code_key(img, a, size):
    return hashlib.sha1(struct.pack(">%dI" % (size // 4),
                                    *map(mask, img.words(a, size // 4)))).digest()


def similarity(img_a, a, sa, img_b, b, sb):
    ca = collections.Counter(map(mask, img_a.words(a, sa // 4)))
    cb = collections.Counter(map(mask, img_b.words(b, sb // 4)))
    return sum((ca & cb).values()) / max(sa // 4, sb // 4, 1)


def imports(init_cpp):
    return {int(a, 16): name for a, name in
            re.findall(r"\{ 0x([0-9A-F]{8}), __imp__(\w+) \}", open(init_cpp).read())}


# Names confirmed by this project's own work (hooks, codegen settings). Address: (name, evidence).
KNOWN = {
    0x8220DF50: ("setjmp", "manifest setjmp_address; codegen and the game run with it"),
    0x8220DA10: ("longjmp", "manifest longjmp_address; codegen and the game run with it"),
    # The public XMP API: wrappers that pass the title client (2) to the internal functions below.
    0x824F6420: ("XMPCreateTitlePlaylist", "XDK API, documented arguments; passes client 2 to 824F5E00 (XMP messages 0x7002E, 0x7000D)"),
    0x824F6440: ("XMPDeleteTitlePlaylist", "XDK API; passes client 2 to 824F5FB0 (XMP message 0x70013)"),
    0x824F6450: ("XMPStop", "XDK API; passes client 2 to 824F6338 (XMP message 0x70004)"),
    0x824F6460: ("XMPSetPlaybackBehavior", "XDK API; passes client 2 to 824F60A0 (XMP message 0x70008)"),
    0x824F6478: ("XMPGetStatus", "XDK API; passes client 2 to 824F6138 (XMP message 0x70009)"),
    0x824F6488: ("XMPSetVolume", "XDK API; passes client 2 to 824F61A0 (XMP message 0x7000C)"),
    0x824F5D40: ("XMPPlayTitlePlaylist", "XDK API, sends XMP message 0x70002 with client 2; hooked, verified in game"),
    0x824F5DE8: ("XMPPause", "XDK API, sends XMP message 0x70005 with client 2; hooked"),
}
PROBABLE = {
    # Internal XMP functions that take the client first (names made up; see labels/retail_labels.tsv).
    0x824F5E00: ("XMPInternal_CreateTitlePlaylist", "takes the XMP client first; sends XMP messages 0x7002E and 0x7000D"),
    0x824F5FB0: ("XMPInternal_DeleteTitlePlaylist", "takes the XMP client first; sends XMP message 0x70013"),
    0x824F60A0: ("XMPInternal_SetPlaybackBehavior", "takes the XMP client first; sends XMP message 0x70008"),
    0x824F6138: ("XMPInternal_GetStatus", "takes the XMP client first; sends XMP message 0x70009"),
    0x824F61A0: ("XMPInternal_SetVolume", "takes the XMP client first; sends XMP message 0x7000C"),
    0x824F6228: ("XMPInternal_SetPlaybackController", "takes the XMP client first; sends XMP message 0x7001A"),
    0x824F62D0: ("XMPInternal_GetPlaybackController", "takes the XMP client first; sends XMP message 0x7001B"),
    0x824F6338: ("XMPInternal_Stop", "takes the XMP client first; sends XMP message 0x70004"),
    0x825615A4: ("XMsgInProcessCall", "called by the XMP wrappers as (app 0xFA, message, buffer, 0)"),
    0x825616E4: ("XMsgStartIORequest", "called by the XMP wrappers as (app, message, overlapped, buffer, size)"),
}


def main():
    ret = Image(path("analysis", "retail.pe"))
    dev = Image(path("analysis", "default.pe"))
    rf = functions(ret, path("generated", "retail", "codegen.partition.json"))
    df = functions(dev, path("generated", "default", "codegen.partition.json"))
    rimp = imports(path("generated", "retail", "sf3_retail_init.cpp"))
    dimp = imports(path("generated", "default", "sf3_init.cpp"))

    # devkit matches: identical masked code first, then similar code of about the same length
    dkeys = collections.defaultdict(list)
    for a, s in df.items():
        if a not in dimp:
            dkeys[code_key(dev, a, s)].append(a)
    match = {}
    used = set()
    for a, s in rf.items():
        c = dkeys.get(code_key(ret, a, s))
        if c and len(c) == 1 and c[0] not in used:
            match[a] = (c[0], 1.0)
            used.add(c[0])
    by_len = collections.defaultdict(list)
    for b, s in df.items():
        if b not in used and b not in dimp:
            by_len[s // 4].append(b)
    for a, s in sorted(rf.items(), key=lambda x: -x[1]):
        if a in match or a in rimp or s < 16:
            continue
        n = s // 4
        span = max(2, n // 10)
        best = (0.0, None)
        for L in range(n - span, n + span + 1):
            for b in by_len.get(L, ()):
                if b in used:
                    continue
                sim = similarity(ret, a, s, dev, b, df[b])
                if sim > best[0]:
                    best = (sim, b)
        if best[0] >= 0.75:
            match[a] = (best[1], round(best[0], 2))
            used.add(best[1])

    labels = {}
    lpath = path("labels", "retail_labels.tsv")
    if os.path.exists(lpath):
        with open(lpath) as f:
            for row in csv.DictReader(f, delimiter="\t"):
                labels[int(row["address"], 16)] = row
    for a, name in rimp.items():
        labels.setdefault(a, {"name": name, "status": "confirmed",
                              "evidence": "import thunk in codegen's import table", "source": "codegen"})
    for a, (name, ev) in KNOWN.items():
        labels.setdefault(a, {"name": name, "status": "confirmed", "evidence": ev, "source": "sf3"})
    for a, (name, ev) in PROBABLE.items():
        labels.setdefault(a, {"name": name, "status": "probable", "evidence": ev, "source": "sf3"})

    # Virtual function tables: runs of 3+ words in .rdata that are all function starts.
    vtables = collections.defaultdict(list)
    for name, lo, hi in ret.sections:
        if name != ".rdata":
            continue
        run = []
        for o in range(lo, hi, 4):
            v = struct.unpack_from(">I", ret.d, o - B)[0]
            if v in rf:
                run.append((o, v))
                continue
            if len(run) >= 3:
                for slot, (_, f) in enumerate(run):
                    vtables[f].append(f"{run[0][0]:08X}[{slot}]")
            run = []

    callers = collections.Counter()
    rows = []
    for a in sorted(rf):
        s = rf[a]
        strings, calls = scan(ret, a, s) if a not in rimp else ([], [])
        for c in calls:
            callers[c] += 1
        rows.append((a, s, strings, calls))

    os.makedirs(path("labels"), exist_ok=True)
    with open(path("analysis", "retail_functions.tsv"), "w", newline="") as f:
        w = csv.writer(f, delimiter="\t", lineterminator="\n")
        w.writerow(["address", "size", "section", "name", "status", "callers", "calls_named",
                    "devkit_address", "devkit_similarity", "source_file", "vtables", "strings",
                    "devkit_only_strings"])
        for a, s, strings, calls in rows:
            lab = labels.get(a, {})
            named = sorted({labels[c]["name"] for c in calls if c in labels})
            dm = match.get(a)
            dstr = []
            if dm:
                d_strings, _ = scan(dev, dm[0], df[dm[0]])
                dstr = [x for x in d_strings if x not in strings]
            w.writerow([f"{a:08X}", s, ret.section(a) or "", lab.get("name", ""),
                        lab.get("status", "unknown"), callers[a], " ".join(named),
                        f"{dm[0]:08X}" if dm else "", dm[1] if dm else "",
                        next((x for x in strings + dstr if x.endswith((".cpp", ".h"))), ""),
                        " ".join(vtables.get(a, [])[:4]),
                        " | ".join(x.replace("\t", " ").replace("\n", "\\n") for x in strings),
                        " | ".join(x.replace("\t", " ").replace("\n", "\\n") for x in dstr)])

    with open(lpath, "w", newline="") as f:
        w = csv.DictWriter(f, LABEL_FIELDS, delimiter="\t", lineterminator="\n")
        w.writeheader()
        for a in sorted(labels):
            row = labels[a]
            w.writerow({"address": f"{a:08X}", **{k: row.get(k, "") for k in LABEL_FIELDS[1:]}})

    st = collections.Counter(labels[a]["status"] for a in labels)
    print(f"{len(rf)} functions, {len(match)} matched to devkit "
          f"({sum(1 for v in match.values() if v[1] == 1.0)} identical), "
          f"{sum(1 for r in rows if r[2])} reference strings")
    print("labels:", dict(st))


if __name__ == "__main__":
    sys.exit(main())
