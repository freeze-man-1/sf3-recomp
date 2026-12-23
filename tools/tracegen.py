#!/usr/bin/env python3
"""tracegen.py: write the traced copies of recompiled functions that src/hooks/sf3_trace.h checks
native code against.

Usage: python3 tools/tracegen.py            (then build; see NOTES.md, "Battle combat")
       python3 tools/tracegen.py --sites GROUP --out FILE   (one group's, for tools/tracecheck)

Reads generated/retail (codegen) and the functions listed in src/sites/retail/battlecombat_*_sites.h;
writes generated/retail/sf3_trace_orig.inc. That file is made from the game's code: never commit it.
A build without it works; only SF3_NATIVE_BATTLECOMBAT=check needs it.

Each copy is the recompiled function with its loads, stores and calls turned into trace calls. The
tables at the end give, for each function it calls, the argument registers that function reads and
whether it reads arguments from the stack, and for each copy the constants it compares with (the
offline tool, tools/tracecheck, makes those values up more often) and its branch points.
"""
import argparse
import glob
import io
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SITES = "src/sites/retail/battlecombat_%s_sites.h"
GROUPS = ("ai", "plan", "actions", "effects")
OUT = "generated/retail/sf3_trace_orig.inc"


def bodies():
    out = {}
    for f in glob.glob(os.path.join(ROOT, "generated/retail/sf3_retail_recomp.*.cpp")):
        text = open(f).read()
        for m in re.finditer(r"^DEFINE_REX_FUNC\((\w+)\) \{\n(.*?)^\}\n", text, re.M | re.S):
            out[m[1]] = m[2]
    return out


# Functions that save every argument register because they take any number of arguments (sprintf ...):
# only their fixed ones are arguments a caller must pass.
CALL = re.compile(r"^\t(?:REX_MUSTTAIL return )?(\w+)\(ctx, base\);", re.M)
FIXED_ARGUMENTS = {"sub_82209E00": 2, "sub_820C8758": 2}
# A function's own saving and restoring of the registers it must keep, below the stack pointer.
KEPT = r"(?:r12|[rf]1[4-9]|[rf]2\d|[rf]3[01])\.u(?:32|64)"
SAVED = re.compile(r"REX_STACK_STORE_U(?:32|64)\(ctx\.r1\.u32 \+ -\d+, ctx\." + KEPT + r"\);$|"
                   r"ctx\." + KEPT + r" = REX_STACK_LOAD_U(?:32|64)\(ctx\.r1\.u32 \+ -\d+\);$")
CHECK_STACK = "sub_8220B8B4"  # chkstk
SCRATCH = {f"r{i}" for i in [0, *range(3, 13)]} | {f"f{i}" for i in range(14)}


class Changes:
    """The scratch registers a function or one it calls may change. The compiler knew them for functions
    in the same source file, and callers rely on the others."""

    def __init__(self, funcs):
        self.funcs, self.memo = funcs, {}

    def of(self, name, depth=0):
        if name in self.memo:
            return self.memo[name]
        body = self.funcs.get(name)
        if body is None or depth > 6 or "INDIRECT_FUNC" in body:
            return SCRATCH
        self.memo[name] = SCRATCH  # recursion
        out = set(re.findall(r"^\tctx\.([rf]\d+)\.\w+ =", body, re.M)) & SCRATCH
        for callee in set(CALL.findall(body)):
            if not callee.startswith(("__save", "__rest")):
                out |= self.of(callee, depth + 1)
        self.memo[name] = out
        return out


class Arguments:
    """The argument registers a function reads before it writes them (in code order), calls included."""

    def __init__(self, funcs):
        self.funcs, self.memo = funcs, {}

    def of(self, name, depth=0):
        if name in self.memo:
            return self.memo[name]
        if name in FIXED_ARGUMENTS:
            return ({f"r{i + 3}" for i in range(FIXED_ARGUMENTS[name])}, False)
        body = self.funcs.get(name)
        if body is None or depth > 12:
            return (set(), False)
        self.memo[name] = (set(), False)  # recursion
        used, written = set(), set()
        frame, stack = None, False
        for line in body.splitlines():
            s = line.strip()
            if s.startswith("//") or not s:
                continue
            m = re.match(r"(?:REX_MUSTTAIL return )?(\w+)\(ctx, base\);", s)
            if m:
                if m[1].startswith("__"):
                    continue
                used |= self.of(m[1], depth + 1)[0] - written
                written |= {f"r{i}" for i in range(3, 13)} | {f"f{i}" for i in range(14)}
                continue
            if "INDIRECT_FUNC" in s:
                written |= {f"r{i}" for i in range(3, 13)} | {f"f{i}" for i in range(14)}
                continue
            m = re.match(r"ea = -(\d+) \+ ctx\.r1\.u32", s)
            if m and frame is None:
                frame = int(m[1])
            m = re.search(r"REX_STACK_LOAD_U\d+\(ctx\.r1\.u32 \+ (\d+)\)", s)
            if m and int(m[1]) >= (frame or 0) + 0x54:
                stack = True
            m = re.match(r"ctx\.([rf]\d+)\.\w+ = (.*)", s)
            reads = m[2] if m else s
            for r in re.findall(r"ctx\.([rf]\d+)\b", reads):
                if r not in written:
                    used.add(r)
            if m:
                written.add(m[1])
        used = {r for r in used
                if (r[0] == "r" and 3 <= int(r[1:]) <= 10) or (r[0] == "f" and 1 <= int(r[1:]) <= 8)}
        self.memo[name] = (used, stack)
        return self.memo[name]


def main():
    funcs = bodies()
    ap = argparse.ArgumentParser()
    ap.add_argument("--sites", default="all", choices=GROUPS + ("all",))
    ap.add_argument("--out", default=OUT)
    opt = ap.parse_args()
    result = os.path.join(ROOT, opt.out)
    groups = GROUPS if opt.sites == "all" else (opt.sites,)
    sites = "".join(open(os.path.join(ROOT, SITES % g)).read() for g in groups)
    wanted = sorted(set(re.findall(r"^SF3_COMBAT\(\s*\w+,\s*sub_([0-9A-F]{8})", sites, re.M)))
    args, changes = Arguments(funcs), Changes(funcs)
    out, table, callees = [], [], set()
    for a in wanted:
        body = funcs[f"sub_{a}"]
        address = here = int(a, 16)
        consts, points = set(), []
        lines = []
        for line in body.splitlines():
            s = line.strip()
            if s.startswith("// "):
                m = re.match(r"// cmpl?[wd]i \w+,\w+,(-?\d+)", s)
                if m:
                    consts.add(int(m[1]) & 0xFFFFFFFF)
                here, address = address, address + 4
                continue
            if s == "REX_FUNC_PROLOGUE();":
                continue
            if SAVED.match(s):
                continue  # likewise
            m = re.match(r"(\w+)\(ctx, base\);$", s)
            tail = re.match(r"REX_MUSTTAIL return (\w+)\(ctx, base\);$", s)
            if m or tail:
                name = (m or tail)[1]
                if name.startswith("__save") or name.startswith("__rest"):
                    continue  # the caller of the copy keeps those registers
                if name == CHECK_STACK:
                    continue  # it only touches the stack's pages
                callees.add(name)
                lines.append(f"\tTRACE_CALL({name});")
                if tail:
                    lines.append("\treturn;")
                continue
            line = line.replace("REX_CALL_INDIRECT_FUNC", "TRACE_CALL_INDIRECT")
            if "REX_TAIL_INDIRECT_FUNC" in line:
                line = line.replace("REX_TAIL_INDIRECT_FUNC", "TRACE_CALL_INDIRECT") + "\n\treturn;"
            line = re.sub(r"simde_mm_store_si128\(\(simde__m128i\*\)REX_RAW_ADDR\((\w+)\), (.*)\);$",
                          r"TRACE_VSTORE(\1, \2);", line)
            line = re.sub(r"simde_mm_store_ps\((?:reinterpret_cast<float\*>|\(float\*\))\(?REX_RAW_ADDR\((\w+)\)\)?, (.*)\);$",
                          r"TRACE_VSTORE_PS(\1, \2);", line)
            if re.search(r"store\w*\([^;]*REX_RAW_ADDR", line.split(", ")[0]) or "memset(" in line:
                sys.exit(f"{a}: a store this tool does not know: {line}")
            lines.append(line)
            m = re.match(r"loc_([0-9A-F]{8}):$", s)
            if m:
                points.append(int(m[1], 16))
                lines.append(f"\tTRACE_POINT(0x{m[1]});")
            elif re.match(r"if \(.*\) (goto \w+|return);$", s):
                points.append(here + 4)
                lines.append(f"\tTRACE_POINT(0x{here + 4:08X});")
        out.append(f"void traced_{a}(PPCContext& __restrict ctx, u8* base) {{\n" + "\n".join(lines) + "\n}\n")
        cs = sorted(consts) or [0]
        ps = sorted(set(points)) or [0]
        out.append(f"const uint32_t consts_{a}[] = {{{', '.join(f'0x{c:X}' for c in cs)}}};")
        out.append(f"const uint32_t points_{a}[] = {{{', '.join(f'0x{p:X}' for p in ps)}}};")
        table.append(f"    {{0x{a}, traced_{a}, consts_{a}, {len(cs)}, points_{a}, {len(ps) if points else 0}}},")
    if not wanted:
        sys.exit("tracegen: no functions listed")
    f = io.StringIO()
    f.write("// Made by tools/tracegen.py from the game's code: never commit this file.\n")
    for c in sorted(callees):
        f.write(f'extern "C" void {c}(PPCContext& __restrict, u8*);\n')
    f.write("namespace {\n" + "\n".join(out) + "\n")
    f.write("const Original kOriginals[] = {\n" + "\n".join(table) + "\n};\n")
    f.write("const Callee kCallees[] = {\n")
    for c in sorted(callees):
        used, stack = args.of(c)
        changed = changes.of(c)
        changed = sum(1 << int(r[1:]) << (16 if r[0] == "f" else 0) for r in changed)
        ints = sum(1 << (int(r[1:]) - 3) for r in used if r[0] == "r")
        floats = sum(1 << (int(r[1:]) - 1) for r in used if r[0] == "f")
        f.write(f'    {{"{c}", {c}, 0x{ints:X}, 0x{floats:X}, {str(stack).lower()}, 0x{changed:X}}},\n')
    f.write("};\n}  // namespace\n")
    # Unchanged text keeps its file time, so nothing is compiled again.
    if not os.path.exists(result) or open(result).read() != f.getvalue():
        if not os.path.exists(result) and opt.out == OUT:
            os.utime(os.path.join(ROOT, "src/hooks/sf3_trace.cpp"))  # it looks for the file when compiled
        with open(result, "w") as file:
            file.write(f.getvalue())
    print(f"{opt.out}: {len(wanted)} functions, {len(callees)} functions called")


if __name__ == "__main__":
    main()
