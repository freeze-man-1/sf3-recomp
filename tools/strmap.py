"""Map XEX functions to the strings they reference and guess names/source files.
usage: strmap.py default.pe codegen.partition.json outdir"""
import json, re, struct, sys, csv, collections
pe, part, out = sys.argv[1:4]
img = open(pe, 'rb').read(); BASE = 0x82000000
starts = sorted(int(k, 16) for k in json.load(open(part))['assignments'])
TEXT_END = 0x82080000 + 0x453e54
def cstr(va):
    o = va - BASE
    if not (0 <= o < len(img)): return None
    e = img.find(b'\0', o, o + 512)
    if e <= o: return None
    s = img[o:e]
    if len(s) < 4 or any(c < 0x20 and c not in (9, 10, 13) or c > 0x7e for c in s): return None
    return s.decode('ascii')
D_LOADSTORE = set(range(32, 56)) | {48, 50, 52, 54}
rows, by_file = [], collections.defaultdict(list)
srcre = re.compile(r'(\.{1,2}\\|[A-Za-z]:\\)[^\s"]+\.(cpp|c|h|inl)$', re.I)
methre = re.compile(r'^([A-Za-z_][A-Za-z0-9_]*::~?[A-Za-z_][A-Za-z0-9_]*)')
for i, s in enumerate(starts):
    end = starts[i + 1] if i + 1 < len(starts) else s + 0x4000
    hi = {}; refs = []
    for va in range(s, min(end, s + 0x20000), 4):
        o = va - BASE
        if o + 4 > len(img): break
        w = struct.unpack('>I', img[o:o + 4])[0]; op = w >> 26
        rd, ra, imm = (w >> 21) & 31, (w >> 16) & 31, w & 0xffff
        simm = imm - 0x10000 if imm & 0x8000 else imm
        if op == 15 and ra == 0: hi[rd] = (simm << 16) & 0xffffffff; continue  # lis
        if op in (14, 24) and ra in hi:  # addi / ori
            refs.append((hi[ra] + (simm if op == 14 else imm)) & 0xffffffff)
        elif op in D_LOADSTORE and ra in hi:
            refs.append((hi[ra] + simm) & 0xffffffff)
        if op in (14, 24, 15) or op in range(32, 48): hi.pop(rd, None) if not (op in range(36, 48) or op in range(44,48)) else None
    strs = []
    for r in dict.fromkeys(refs):
        t = cstr(r)
        if t: strs.append((r, t))
    src = sorted({t for _, t in strs if srcre.search(t)})
    meth = [methre.match(t).group(1) for _, t in strs if methre.match(t)]
    name = meth[0] if meth else ''
    for f in src: by_file[f].append(s)
    rows.append((s, end - s, name, ';'.join(src), strs))
with open(f'{out}/functions_strings.csv', 'w', newline='') as fh:
    w = csv.writer(fh); w.writerow(['address', 'size', 'name_guess', 'source_files', 'strings'])
    for s, sz, n, src, strs in rows:
        w.writerow([f'0x{s:08X}', f'0x{sz:X}', n, src, ' | '.join(f'@{a:08X}:{t[:80]}' for a, t in strs)])
with open(f'{out}/functions_by_source.txt', 'w') as fh:
    for f in sorted(by_file, key=str.lower):
        fh.write(f'{f}\n' + ''.join(f'    sub_{a:08X}\n' for a in by_file[f]))
named = [(s, n) for s, _, n, _, _ in rows if n]
with open(f'{out}/symbols_guess.toml', 'w') as fh:
    fh.write('# Name guesses from Class::Method strings referenced by each function (verify before trusting)\n')
    for s, n in named: fh.write(f'0x{s:08X} = "{n}"\n')
print(f'functions={len(rows)} with_strings={sum(1 for r in rows if r[4])} with_srcfile={sum(1 for r in rows if r[3])} named={len(named)} source_files={len(by_file)}')
