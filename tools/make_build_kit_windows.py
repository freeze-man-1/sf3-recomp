#!/usr/bin/env python3
"""Makes the build kit a Windows release carries in tools/build: what spectralforce3.exe --prepare
needs to build the game's programs (sf3_retail.exe, sf3.exe) from the player's own default.xex on
their Windows PC, byte-identical to ours.

    tools/make_build_kit_windows.py <binary dir> <config> <kit dir> <llvm-mingw for Windows>

Run by tools/package_windows.sh after a build of the win-amd64-mingw preset. That build is
cross-compiled on Linux with llvm-mingw; the kit runs the same compiler on Windows: llvm-mingw's
Windows-hosted build of the same release (github.com/mstorsjo/llvm-mingw,
llvm-mingw-<version>-ucrt-x86_64.zip, unpacked: the last argument). As tools/make_build_kit.py does
for Linux, it reads the commands our build ran (ninja -t commands) and writes them as
tools/build/<variant>.txt, which spectralforce3.exe runs (src/spectralforce3.cpp, "Windows").

The kit's programs (clang, lld) come from the Windows zip, but every file the compile and link
read (headers, the C runtime's and libc++'s libraries, compiler-rt) comes from the toolchain our
build used, at the same path under the toolchain's folder: the files are the same in both zips,
but the Windows one keeps the headers in another folder, and a path the compiler finds a header
by can end up in the program. -ffile-prefix-map maps the kit's folders back to ours. The program
the kit links is then ours but for the PDB GUID, which spectralforce3.exe sets as our build does
(tools/windows/pe_stamp.py), and tools/package_windows.sh checks that it is byte-identical.

tools/build holds:

  llvm/           clang and lld for Windows, with the files the compile and link read
  rexglue/        ReXGlue's code generator for Windows (rexglue*.exe; it finds the SDK's DLLs
                  in the release folder, which spectralforce3.exe puts first in PATH)
  sdk/include     the ReXGlue SDK's headers
  project/        what the code generator reads besides the XEX (as on Linux)
  pch/<variant>/  CMake's precompiled-header files, with $PROJ for the repository's folder
  objects/        our own code, compiled: everything in the program but the generated code
  libs/           the static and import libraries the program links (FFmpeg, rex::xenos, the
                  SDK's DLLs' import libraries)
  <variant>.txt   our build's commands (below)
  licenses/       the licences of all of it, and SOURCES.txt

<variant>.txt: "key value" lines (exe, manifest, gen, xex, build, config, objdir, pchdir, file,
source), then the sections [pch], [compile] and [link], one argument a line. In arguments,
spectralforce3.exe replaces $KIT (tools/build), $PROJ (the copy of our repository's layout it
builds in), $NAME (the generated file, in [compile]) and $OUT (the program, in [link]). Paths use
forward slashes. The compiles run in $PROJ/<build>, the code generator in $PROJ.

Nothing of the game goes in: the generated code is made on the player's PC from their XEX.
"""
import os
import re
import shlex
import shutil
import subprocess
import sys
import tarfile
import tempfile

VARIANTS = {
    # variant: (executable, manifest)
    "retail": ("sf3_retail", "sf3_retail_manifest.toml"),
    "devkit": ("sf3", "sf3_manifest.toml"),
}
TRIPLE = "x86_64-w64-mingw32"
LEAF_OBJ = "/src/hooks/sf3_leaf.cpp.obj"
LEAF_FILES = ("labels/retail_native.tsv", "labels/retail_labels.tsv")


def run(cmd, **kw):
    return subprocess.run(cmd, check=True, capture_output=True, text=True, **kw).stdout


def toml_value(text, key):
    m = re.search(r'^\s*%s\s*=\s*"([^"]*)"' % re.escape(key), text, re.M)
    return m.group(1) if m else None


def toml_list(text, key):
    m = re.search(r"^\s*%s\s*=\s*\[([^\]]*)\]" % re.escape(key), text, re.M)
    return re.findall(r'"([^"]*)"', m.group(1)) if m else []


def copy(src, dst):
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    shutil.copy2(os.path.realpath(src), dst)


def under(path, root):
    return path == root or path.startswith(root + "/")


class Kit:
    def __init__(self, binary_dir, config, kit, llvm_windows):
        self.b = os.path.abspath(binary_dir)
        self.config = config
        self.kit = os.path.abspath(kit)
        self.llvm_windows = os.path.abspath(llvm_windows)
        self.repo = os.path.abspath(os.path.join(self.b, "..", "..", ".."))
        cache = open(os.path.join(self.b, "CMakeCache.txt")).read()
        m = re.search(r"^rexglue_DIR:PATH=(.*)$", cache, re.M)  # <sdk>/lib/cmake/rexglue
        self.sdk = os.path.abspath(os.path.join(m.group(1), "..", "..", "..")) if m else None
        if not self.sdk or not os.path.isdir(os.path.join(self.sdk, "include")):
            sys.exit("make_build_kit_windows: the ReXGlue SDK folder is not in CMakeCache.txt")
        m = re.search(r"^LLVM_MINGW:PATH=(.*)$", cache, re.M)
        if not m:
            sys.exit("make_build_kit_windows: not a build of the win-amd64-mingw preset (no LLVM_MINGW)")
        self.llvm = os.path.abspath(m.group(1))
        self.cxx = os.path.join(self.llvm, "bin", TRIPLE + "-clang++")
        self.version = re.search(r"clang version (\d+)", run([self.cxx, "--version"])).group(1)
        self.toolchain_files = set()  # paths under self.llvm the compile and link read

    # ---- commands -------------------------------------------------------------------------
    def ninja(self, *args):
        return run(["ninja", "-f", "build-%s.ninja" % self.config, "-t"] + list(args), cwd=self.b)

    def deps(self, target):
        return [l.strip() for l in self.ninja("deps", target).splitlines()[1:] if l.startswith("    ")]

    def map_path(self, tok):
        """A token of our build's commands as the kit says it, or None when it names no folder of
        ours. The kit builds in a copy of our folder layout ($PROJ is the repository, $PROJ/<build
        dir> the binary dir, the commands' own relative paths unchanged)."""
        if tok == self.cxx:
            return "$KIT/llvm/bin/%s-clang++.exe" % TRIPLE
        sdk_include = os.path.join(self.sdk, "include")
        for prefix in ("-isystem", "-I", ""):
            if tok.startswith(prefix + sdk_include):
                return "%s$KIT/sdk/include%s" % (prefix, tok[len(prefix + sdk_include):])
            if tok.startswith(prefix + self.repo + "/") or tok == prefix + self.repo:
                return "%s$PROJ%s" % (prefix, tok[len(prefix + self.repo):])
        return None

    def prefix_maps(self):
        """The kit's folders, mapped back to where our build found the same files."""
        return ["-ffile-prefix-map=%s=%s" % m for m in (
            ("$PROJ", self.repo),
            ("$KIT/sdk/include", os.path.join(self.sdk, "include")),
            ("$KIT/llvm", self.llvm))]

    def command(self, cmd):
        """One of our build's compile commands with its paths mapped, as a list of arguments."""
        toks = shlex.split(cmd)
        if toks[0] != self.cxx:
            sys.exit("make_build_kit_windows: unexpected compiler in " + cmd[:120])
        out, i = [], 0
        while i < len(toks):
            t = toks[i]
            if t in ("-MT", "-MF"):  # ninja's dependency files: no effect on the output
                i += 2
                continue
            if t == "-MD":
                i += 1
                continue
            mapped = self.map_path(t)
            out.append(mapped if mapped is not None else t)
            i += 1
        return out + self.prefix_maps()

    @staticmethod
    def check_args(args, what):
        for a in args:
            if "\n" in a or re.search(r"\$(?!KIT|PROJ|NAME|OUT)", a):
                sys.exit("make_build_kit_windows: an argument of %s can't be written: %r" % (what, a))
            if a.startswith("-ffile-prefix-map="):
                continue  # names our folders on purpose: the kit's paths are mapped back to them
            if re.search(r"(^|[=,])/(home|usr|tmp|opt)/", a):
                sys.exit("make_build_kit_windows: %s still names a folder of this PC: %r" % (what, a))

    # ---- one variant ----------------------------------------------------------------------
    def variant(self, variant):
        exe, manifest = VARIANTS[variant]
        manifest_text = open(os.path.join(self.repo, manifest)).read()
        gen_dir = toml_value(manifest_text, "out_directory_path")
        xex_path = toml_value(manifest_text, "file_path")
        build_rel = os.path.relpath(self.b, self.repo)
        target = "%s/%s.exe" % (self.config, exe)
        lines = self.ninja("commands", target).splitlines()
        recompiled = "%s_recompiled.dir" % exe
        pch_line = next(l for l in lines if recompiled in l and "-emit-pch" in l)
        tu_lines = [l for l in lines if recompiled in l and " -c " in l and "-emit-pch" not in l]
        link_line = next(l for l in lines if (" -o %s " % target) in l)

        # The generated files' commands differ only in the file name: one template.
        sources, template = [], None
        for l in tu_lines:
            toks = shlex.split(l)
            name = os.path.splitext(os.path.basename(toks[toks.index("-c") + 1]))[0]
            sources.append(name)
            t = [a.replace(name + ".cpp", "$NAME.cpp") for a in self.command(l)]
            if template is None:
                template = t
            elif t != template:
                sys.exit("make_build_kit_windows: the generated files of %s do not share one set of flags" % exe)
        pch = self.command(pch_line)
        pch_dir = "CMakeFiles/%s/%s" % (recompiled, self.config)
        obj_dir = "%s/%s" % (pch_dir, gen_dir)

        # The link, the part after ": &&": our own objects and the libraries come from the kit.
        link = shlex.split(link_line.split(" && ")[1])
        if link[0] != self.cxx:
            sys.exit("make_build_kit_windows: unexpected linker command for " + exe)
        args, i, objects, leaf_obj = ["$KIT/llvm/bin/%s-clang++.exe" % TRIPLE], 1, {}, None
        while i < len(link):
            t = link[i]
            mapped = self.map_path(t)
            if t == "-o":
                args += ["-o", "$OUT"]
                i += 1
            elif t.startswith("-"):
                # Options: kept, with any folder of ours mapped (--out-implib names a file in the
                # build folder, which the kit makes too).
                args.append(mapped if mapped is not None else t)
            elif t.endswith(".obj") and recompiled in t:
                args.append(t)  # built by the kit, at the same relative path
            elif t.endswith(LEAF_OBJ) and variant == "retail":
                # The short functions: translated from the player's executable and compiled by
                # the kit (spectralforce3.exe runs tools/leafgen), at the same relative path.
                leaf_obj = t
                args.append(t)
            elif t.endswith(".obj"):
                name = os.path.basename(t)
                if objects.setdefault(name, t) != t:
                    sys.exit("make_build_kit_windows: two objects named " + name)
                copy(os.path.join(self.b, t), os.path.join(self.kit, "objects", variant, name))
                args.append("$KIT/objects/%s/%s" % (variant, name))
            elif t.endswith(".a"):
                copy(os.path.join(self.b, t), os.path.join(self.kit, "libs", os.path.basename(t)))
                args.append("$KIT/libs/" + os.path.basename(t))
            elif mapped is not None:
                args.append(mapped)
            else:
                args.append(t)
            i += 1
        leaf = self.leaf(lines, leaf_obj) if leaf_obj else []
        for what, a in (("the precompiled header", pch), ("the compile", template), ("the link", args),
                        ("the short functions' compile", leaf)):
            self.check_args(a, what)

        # What the compile reads of the toolchain; nothing else of this PC.
        for dep_target in ["%s/cmake_pch.hxx.pch" % pch_dir] + ["%s/%s.cpp.obj" % (obj_dir, s) for s in sources]:
            for dep in self.deps(dep_target):
                dep = os.path.normpath(dep)
                if under(dep, self.llvm):
                    self.toolchain_files.add(dep)
                elif under(dep, os.path.join(self.sdk, "include")):
                    pass  # all of sdk/include goes in
                elif under(dep, os.path.join(self.repo, gen_dir)) or under(dep, self.b):
                    pass  # generated, or CMake's precompiled-header files: made by the kit
                elif any(under(dep, os.path.join(self.repo, src))
                         for src in toml_list(manifest_text, "hook_sources")):
                    pass  # in project/
                elif os.path.isabs(dep):
                    sys.exit("make_build_kit_windows: %s reads %s, which the kit doesn't have" % (dep_target, dep))
        # What the link reads of the toolchain: lld's --reproduce lists every file it opened.
        with tempfile.TemporaryDirectory() as tmp:
            probe = [t for t in link]
            probe[probe.index("-o") + 1] = os.path.join(tmp, exe + ".exe")
            probe = [re.sub(r"^-Wl,--out-implib,.*", "-Wl,--out-implib," + os.path.join(tmp, "implib.a"), t)
                     for t in probe]
            subprocess.run(probe + ["-Wl,--reproduce=" + os.path.join(tmp, "r.tar")], cwd=self.b,
                           check=True, capture_output=True)
            with tarfile.open(os.path.join(tmp, "r.tar")) as tar:
                for member in tar.getnames():
                    path = "/" + member.split("/", 1)[1] if "/" in member else member
                    if under(path, self.llvm):
                        self.toolchain_files.add(path)

        # The project files the code generator reads.
        proj = os.path.join(self.kit, "project")
        copy(os.path.join(self.repo, manifest), os.path.join(proj, manifest))
        for src in toml_list(manifest_text, "hook_sources"):
            shutil.copytree(os.path.join(self.repo, src), os.path.join(proj, src), dirs_exist_ok=True)
        copy(os.path.join(self.repo, gen_dir, "codegen.partition.json"),
             os.path.join(proj, gen_dir, "codegen.partition.json"))
        if leaf:
            # What tools/leafgen reads besides the executable and the generated code: our sources
            # (for the functions they already handle) and the labels.
            shutil.copytree(os.path.join(self.repo, "src"), os.path.join(proj, "src"), dirs_exist_ok=True)
            for f in LEAF_FILES:
                copy(os.path.join(self.repo, f), os.path.join(proj, f))
        # CMake's precompiled-header files, as CMake wrote them but for the repository's folder.
        pch_hxx = open(os.path.join(self.b, pch_dir, "cmake_pch.hxx")).read()
        if self.repo not in pch_hxx:
            sys.exit("make_build_kit_windows: cmake_pch.hxx does not name the repository")
        pch_files = os.path.join(self.kit, "pch", variant)
        os.makedirs(pch_files, exist_ok=True)
        with open(os.path.join(pch_files, "cmake_pch.hxx"), "w", newline="\n") as f:
            f.write(pch_hxx.replace(self.repo, "$PROJ"))
        copy(os.path.join(self.b, "CMakeFiles", recompiled, "cmake_pch.hxx.cxx"),
             os.path.join(pch_files, "cmake_pch.hxx.cxx"))

        with open(os.path.join(self.kit, variant + ".txt"), "w", newline="\n") as f:
            f.write("# Generated by tools/make_build_kit_windows.py from our build's commands: do not edit.\n")
            f.write("# The build of %s.exe, run by spectralforce3.exe --prepare.\n" % exe)
            for key, value in (("exe", exe + ".exe"), ("manifest", manifest), ("gen", gen_dir),
                               ("xex", xex_path), ("build", build_rel), ("config", self.config),
                               ("objdir", obj_dir), ("pchdir", pch_dir)):
                f.write("%s %s\n" % (key, value))
            if leaf:
                f.write("leafdir %s\n" % os.path.dirname(leaf_obj))
            f.write("file %s/cmake_pch.hxx pch/%s/cmake_pch.hxx\n" % (pch_dir, variant))
            f.write("file CMakeFiles/%s/cmake_pch.hxx.cxx pch/%s/cmake_pch.hxx.cxx\n" % (recompiled, variant))
            for s in sources:
                f.write("source %s\n" % s)
            for section, a in (("pch", pch), ("compile", template), ("link", args), ("leaf", leaf)):
                if not a:
                    continue
                f.write("[%s]\n" % section)
                f.write("".join(x + "\n" for x in a))

    # ---- the short functions -------------------------------------------------------------
    def leaf(self, lines, obj):
        """The compile of src/hooks/sf3_leaf.cpp, which includes the translator's output."""
        line = next(l for l in lines if (" -o %s " % obj) in l and " -c " in l)
        cmd = self.command(line)
        # The include folders the file doesn't read: dropped (some are outside what the kit has).
        deps = [os.path.normpath(d) for d in self.deps(obj)]
        out, i = [], 0
        while i < len(cmd):
            t = cmd[i]
            if t == "-isystem" or (t.startswith("-I") and len(t) > 2) or (t.startswith("-isystem") and len(t) > 8):
                folder = cmd[i + 1] if t == "-isystem" else t[2:] if t.startswith("-I") else t[8:]
                n = 2 if t == "-isystem" else 1
                if not folder.startswith("$") and not any(under(d, folder) for d in deps):
                    i += n
                    continue
                out += cmd[i:i + n]
                i += n
                continue
            out.append(t)
            i += 1
        for dep in deps:
            if under(dep, self.llvm):
                self.toolchain_files.add(dep)
            elif under(dep, os.path.join(self.sdk, "include")) or under(dep, os.path.join(self.repo, "src")):
                pass  # in the kit
            elif os.path.basename(dep) == "sf3_leaf_gen.inc":
                pass  # made by the kit
            elif os.path.isabs(dep):
                sys.exit("make_build_kit_windows: the short functions read %s, which the kit doesn't have" % dep)
        return out

    # ---- toolchain ------------------------------------------------------------------------
    def toolchain(self):
        llvm = os.path.join(self.kit, "llvm")
        for f in sorted(self.toolchain_files):
            copy(f, os.path.join(llvm, os.path.relpath(f, self.llvm)))
        # The Windows programs: the target wrapper runs clang-<version>.exe with the target, which
        # reads the target's .cfg (the same files as ours), and runs ld.lld.exe to link.
        win_bin = os.path.join(self.llvm_windows, "bin")
        wanted = ["%s-clang++.exe" % TRIPLE, "clang-%s.exe" % self.version, "ld.lld.exe",
                  "libLLVM-%s.dll" % self.version, "libclang-cpp.dll", "libc++.dll", "libunwind.dll"]
        configs = ["x86_64-w64-windows-gnu.cfg", "mingw32-common.cfg"]
        for name in wanted + configs:
            if not os.path.exists(os.path.join(win_bin, name)):
                sys.exit("make_build_kit_windows: no %s in %s" % (name, win_bin))
            copy(os.path.join(win_bin, name), os.path.join(llvm, "bin", name))
        for name in configs:
            if open(os.path.join(win_bin, name)).read() != open(os.path.join(self.llvm, "bin", name)).read():
                sys.exit("make_build_kit_windows: %s differs between the two llvm-mingw builds" % name)
        # Every DLL the programs import is in the kit or part of Windows.
        readobj = os.path.join(self.llvm, "bin", "llvm-readobj")
        have = {n.lower() for n in wanted}
        for name in wanted:
            out = run([readobj, "--coff-imports", os.path.join(llvm, "bin", name)])
            for dll in re.findall(r"^\s*Name: (\S+)", out, re.M):
                d = dll.lower()
                if d not in have and not re.match(r"(api-ms-win-.*|kernel32|advapi32|ntdll|ole32|shell32|ws2_32|version)\.dll$", d):
                    sys.exit("make_build_kit_windows: %s needs %s" % (name, dll))
        # The clang the Windows zip has is the one our build used (the same commit).
        ours = re.search(r"clang version \S+ \(\S+ (\w+)\)", run([self.cxx, "--version"])).group(1)
        with open(os.path.join(win_bin, "libclang-cpp.dll"), "rb") as f:
            if ours.encode() not in f.read():
                sys.exit("make_build_kit_windows: the Windows llvm-mingw is not clang " + ours)

        # ReXGlue's code generator for Windows, from the SDK built for MinGW.
        sdk_bin = os.path.join(self.sdk, "bin")
        # The one of this configuration, which loads the release's DLLs (rexbaserd.dll, ...).
        postfix = {"Debug": "d", "RelWithDebInfo": "rd"}.get(self.config, "")
        tool = "rexglue%s.exe" % postfix
        if not os.path.exists(os.path.join(sdk_bin, tool)):
            sys.exit("make_build_kit_windows: no %s in %s (tools/windows/build_sdk_mingw.sh)" % (tool, sdk_bin))
        copy(os.path.join(sdk_bin, tool), os.path.join(self.kit, "rexglue", tool))
        shutil.copytree(os.path.join(self.sdk, "include"), os.path.join(self.kit, "sdk", "include"))

    def licenses(self):
        lic = os.path.join(self.kit, "licenses")
        os.makedirs(lic, exist_ok=True)
        copy(os.path.join(self.llvm, "LICENSE.TXT"), os.path.join(lic, "llvm-mingw-LICENSE.txt"))
        for root, _, files in os.walk(os.path.join(self.llvm, TRIPLE, "share")):
            for name in files:
                if "COPYING" in name or "LICENSE" in name.upper():
                    copy(os.path.join(root, name), os.path.join(lic, "mingw-w64", name))
        for name in ("rexglue-COPYING.txt", "rexglue-NOTICE.txt"):
            p = os.path.join(self.sdk, "bin", name)
            if os.path.exists(p):
                shutil.copy2(p, lic)
        if os.path.isdir(os.path.join(self.sdk, "licenses")):
            shutil.copytree(os.path.join(self.sdk, "licenses"), os.path.join(lic, "rexglue-sdk"))
        patch = os.path.join(self.repo, "tools", "windows", "rexglue-sdk-0.14.0-mingw.patch")
        shutil.copy2(patch, lic)
        llvm_version = os.path.basename(self.llvm_windows.rstrip("/"))
        with open(os.path.join(lic, "SOURCES.txt"), "w", newline="\n") as out:
            out.write(
                "Where the files in tools/build come from, and their source code.\n\n"
                "llvm/: llvm-mingw (github.com/mstorsjo/llvm-mingw), %s: clang, lld and libc++\n"
                "  (LLVM, Apache-2.0 WITH LLVM-exception: llvm-mingw-LICENSE.txt) and mingw-w64's\n"
                "  headers and libraries (mingw-w64/). The programs are from the Windows zip, the\n"
                "  headers and libraries from the Linux one of the same release; both unchanged.\n"
                "  Source: https://github.com/mstorsjo/llvm-mingw/releases (the release's tag).\n\n"
                "rexglue/: ReXGlue SDK v0.14.0's code generator (github.com/rexglue/rexglue-sdk),\n"
                "  built for Windows with llvm-mingw. It contains the GNU binutils PowerPC\n"
                "  disassembler and is under the GPL, version 2 or later (rexglue-COPYING.txt,\n"
                "  rexglue-NOTICE.txt). Its source: the SDK's v0.14.0 tag with\n"
                "  rexglue-sdk-0.14.0-mingw.patch (next to this file) applied; the patch's own\n"
                "  changes are BSD-3-Clause, as the SDK. sdk/include: the SDK's headers\n"
                "  (rexglue-sdk/).\n\n"
                "objects/, libs/: the port's own code, compiled, and the SDK's and FFmpeg's\n"
                "  libraries (the release's licenses/ folder).\n" % llvm_version)


def main():
    if len(sys.argv) != 5:
        sys.exit(__doc__)
    kit = Kit(*sys.argv[1:])
    if os.path.exists(kit.kit):
        shutil.rmtree(kit.kit)
    os.makedirs(kit.kit)
    for variant in VARIANTS:
        kit.variant(variant)
    kit.toolchain()
    kit.licenses()


if __name__ == "__main__":
    main()
