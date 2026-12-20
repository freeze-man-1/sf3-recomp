#!/usr/bin/env python3
"""Makes the build kit a release carries in tools/build: what spectralforce3 --prepare needs to
build the game's programs (sf3_retail, sf3) from the player's own default.xex, the same files as
ours.

    tools/make_build_kit.py <binary dir> <config> <kit dir>

Run by tools/package_release.sh after a build. It reads the commands our build ran (ninja -t
commands) and writes them as tools/build/<variant>.sh. The kit runs them in a copy of our folder
layout, and -ffile-prefix-map maps its folders back to the ones our build used, so the program it
makes is byte-identical to ours (tools/package_release.sh checks that). tools/build holds:

  rexglue/        ReXGlue's code generator and its libraries (the SDK's bin/ and lib/)
  llvm/           clang and ld.lld, the same LLVM our build compiled with, with the libraries
                  they need that glibc and libstdc++ don't provide, and clang's own headers
  sysroot/        the C and C++ headers and link files the compile and link read, as ninja's
                  dependency lists name them, copied from this system's packages
  sdk/include     the ReXGlue SDK's headers
  project/        what the code generator reads besides the XEX: the manifest, src/hooks, the
                  variant's src/sites, and codegen.partition.json (which functions go in which
                  file, so the generated files are ours)
  objects/        our own code, compiled: everything in the program but the generated code
  libs/           the static libraries the program links (FFmpeg, rex::xenos)
  licenses/       the licence of every package a file came from, and SOURCES.txt

Nothing of the game goes in: the generated code is made on the player's PC from their XEX.
"""
import os
import re
import shlex
import shutil
import subprocess
import sys

VARIANTS = {
    # variant: (executable, manifest)
    "retail": ("sf3_retail", "sf3_retail_manifest.toml"),
    "devkit": ("sf3", "sf3_manifest.toml"),
}
LEAF_OBJ = "/src/hooks/sf3_leaf.cpp.o"  # the short functions: tools/leafgen's output, compiled
LEAF_FILES = ("labels/retail_native.tsv", "labels/retail_labels.tsv")  # what leafgen reads
GLIBC_AND_RUNTIME = re.compile(r"^(libc|libm|libdl|librt|libpthread|libmvec|ld-linux.*|libstdc\+\+|libgcc_s)\.so")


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


class Kit:
    def __init__(self, binary_dir, config, kit):
        self.b = os.path.abspath(binary_dir)
        self.config = config
        self.kit = os.path.abspath(kit)
        self.repo = os.path.abspath(os.path.join(self.b, "..", "..", ".."))
        cache = open(os.path.join(self.b, "CMakeCache.txt")).read()
        self.sdk = None
        m = re.search(r"^rexglue_DIR:PATH=(.*)$", cache, re.M)
        if m:  # <sdk>/lib/cmake/rexglue
            self.sdk = os.path.abspath(os.path.join(m.group(1), "..", "..", ".."))
        if not self.sdk or not os.path.isdir(os.path.join(self.sdk, "include")):
            sys.exit("make_build_kit: the ReXGlue SDK folder is not in CMakeCache.txt")
        self.system_files = set()  # absolute paths copied into the sysroot or llvm/
        self.gcc_dir = None
        self.cxx = None
        self.lld = None

    # ---- commands -------------------------------------------------------------------------
    def commands(self, exe):
        out = run(["ninja", "-f", "build-%s.ninja" % self.config, "-t", "commands",
                   "%s/%s" % (self.config, exe)], cwd=self.b)
        return out.splitlines()

    def deps(self, target):
        out = run(["ninja", "-f", "build-%s.ninja" % self.config, "-t", "deps", target], cwd=self.b)
        return [l.strip() for l in out.splitlines()[1:] if l.startswith("    ")]

    def map_path(self, tok):
        """A token of our build's commands, as the kit's shell says it. The kit builds in a copy of
        our folder layout ($PROJ is the repository, $PROJ/<build dir> the binary dir, the commands'
        own relative paths unchanged), and -ffile-prefix-map maps each kit folder back to ours, so
        every path the compiler writes into the program is the one our build wrote."""
        if tok == self.cxx:
            return '"$CXX"'
        if tok.startswith("--gcc-install-dir="):
            self.gcc_dir = tok.split("=", 1)[1]
            return '"--sysroot=$SYSROOT" "--gcc-install-dir=$SYSROOT%s"' % self.gcc_dir
        if tok.startswith("--ld-path="):
            self.lld = tok.split("=", 1)[1]
            return '"--ld-path=$KIT/llvm/bin/ld.lld"'
        if tok.startswith("-Wl,-rpath,"):
            # ninja's command says "\$ORIGIN" for the shell; shlex keeps that backslash.
            return shlex.quote(tok.replace("\\$", "$"))
        sdk_include = os.path.join(self.sdk, "include")
        for prefix in ("-isystem", "-I", ""):
            if tok.startswith(prefix + sdk_include):
                return '"%s$KIT/sdk/include%s"' % (prefix, tok[len(prefix + sdk_include):])
            if tok.startswith(prefix + self.repo + "/") or tok == prefix + self.repo:
                return '"%s$PROJ%s"' % (prefix, tok[len(prefix + self.repo):])
        return None

    def prefix_maps(self):
        """The kit's folders, mapped back to where our build found the same files."""
        clang = os.path.realpath(self.cxx)
        version = re.search(r"clang version (\d+)", run([clang, "--version"])).group(1)
        resource = os.path.join(os.path.dirname(os.path.dirname(clang)), "lib", "clang", version)
        maps = [("$PROJ", self.repo),
                ("$KIT/sdk/include", os.path.join(self.sdk, "include")),
                ("$KIT/llvm/lib/clang/" + version, resource),
                ("$SYSROOT/usr", "/usr"),
                ("$SYSROOT/lib", "/lib")]
        return " ".join('"-ffile-prefix-map=%s=%s"' % m for m in maps)

    def command(self, cmd, drop_deps=True):
        """One of our build's commands with its paths mapped, as a shell command line."""
        toks = shlex.split(cmd)
        if toks[0] != self.cxx:
            sys.exit("make_build_kit: unexpected compiler in " + cmd[:120])
        out, i = [], 0
        while i < len(toks):
            t = toks[i]
            if drop_deps and t in ("-MT", "-MF"):  # ninja's dependency files: no effect on output
                i += 2
                continue
            if drop_deps and t == "-MD":
                i += 1
                continue
            if t == "-Xlinker" and toks[i + 1].startswith("--dependency-file"):
                i += 2
                continue
            mapped = self.map_path(t)
            out.append(mapped if mapped is not None else shlex.quote(t))
            i += 1
        return " ".join(out)

    @staticmethod
    def drop_unused_includes(cmd, deps):
        """cmd without the include folders outside the repository that the file doesn't read (the
        kit has only what it reads)."""
        deps = [os.path.normpath(d) for d in deps]
        toks, out, i = shlex.split(cmd), [], 0
        while i < len(toks):
            t = toks[i]
            n, folder = 1, None
            if t == "-isystem":
                n, folder = 2, toks[i + 1]
            elif t.startswith("-isystem"):
                folder = t[8:]
            elif t.startswith("-I") and len(t) > 2:
                folder = t[2:]
            if folder and os.path.isabs(folder) and not any(d == folder or d.startswith(folder + "/") for d in deps):
                i += n
                continue
            out += toks[i:i + n]
            i += n
        return shlex.join(out)

    # ---- one variant ----------------------------------------------------------------------
    def variant(self, variant):
        exe, manifest = VARIANTS[variant]
        manifest_text = open(os.path.join(self.repo, manifest)).read()
        gen_dir = toml_value(manifest_text, "out_directory_path")
        xex_path = toml_value(manifest_text, "file_path")
        build_rel = os.path.relpath(self.b, self.repo)
        lines = self.commands(exe)
        recompiled = "%s_recompiled.dir" % exe
        pch_cmd = next(l for l in lines if recompiled in l and "-emit-pch" in l)
        self.cxx = shlex.split(pch_cmd)[0]
        tu_cmds = [l for l in lines if recompiled in l and " -c " in l and "-emit-pch" not in l]
        link_line = next(l for l in lines if (" -o %s/%s " % (self.config, exe)) in l)

        # The generated files' commands differ only in the file name: one template.
        sources, template = [], None
        for l in tu_cmds:
            toks = shlex.split(l)
            src = toks[toks.index("-c") + 1]
            name = os.path.splitext(os.path.basename(src))[0]
            sources.append(name)
            t = self.command(l).replace(name + ".cpp", "$1.cpp")
            if template is None:
                template = t
            elif t != template:
                sys.exit("make_build_kit: the generated files of %s do not share one set of flags" % exe)
        pch = self.command(pch_cmd)
        obj_dir = "CMakeFiles/%s/%s/%s" % (recompiled, self.config, gen_dir)
        pch_dir = "CMakeFiles/%s/%s" % (recompiled, self.config)

        # The link, the part after "cd <binary dir> &&": host objects come from the kit.
        link = shlex.split(link_line.split("&&")[1])
        args, i, leaf_obj = [], 0, None
        objects_dir = os.path.join(self.kit, "objects", variant)
        while i < len(link):
            t = link[i]
            if t == "-Xlinker" and link[i + 1].startswith("--dependency-file"):
                i += 2
                continue
            mapped = self.map_path(t)
            if mapped is not None:
                args.append(mapped)
            elif t == "-o":
                args.append('-o "$1"')
                i += 1
            elif t.endswith(".o") and recompiled in t:
                args.append(shlex.quote(t))  # built here, at the same relative path
            elif t.endswith(LEAF_OBJ) and variant == "retail":
                leaf_obj = t  # translated from the player's executable and compiled by the kit
                args.append(shlex.quote(t))
            elif t.endswith(".o"):
                name = os.path.basename(t)  # unique: one object per source file name
                copy(os.path.join(self.b, t), os.path.join(objects_dir, name))
                args.append('"$KIT/objects/%s/%s"' % (variant, name))
            elif t.endswith(".a"):
                copy(os.path.join(self.b, t), os.path.join(self.kit, "libs", os.path.basename(t)))
                args.append('"$KIT/libs/%s"' % os.path.basename(t))
            elif ".so" in os.path.basename(t) and os.path.isabs(t):
                soname = re.search(r"Library soname: \[(.*)\]", run(["readelf", "-d", t]))
                args.append('"$LIBDIR/%s"' % (soname.group(1) if soname else os.path.basename(t)))
            else:
                args.append(shlex.quote(t))
            i += 1
        link_cmd = " ".join(args)

        # What the compile and link read from the system.
        targets = ["%s/cmake_pch.hxx.pch" % pch_dir]
        targets += ["%s/%s.cpp.o" % (obj_dir, s) for s in sources]
        leaf_cmd = None
        if leaf_obj:
            line = next(l for l in lines if (" -o %s " % leaf_obj) in l and " -c " in l)
            leaf_deps = self.deps(leaf_obj)
            for dep in leaf_deps:
                dep = os.path.normpath(dep)
                if not os.path.isabs(dep) or dep.startswith(("/usr/", "/lib")) or dep.startswith(self.sdk):
                    continue
                if not (dep.startswith(os.path.join(self.repo, "src") + "/")
                        or os.path.basename(dep) == "sf3_leaf_gen.inc"):
                    sys.exit("make_build_kit: the short functions read %s, which the kit doesn't have" % dep)
            leaf_cmd = self.command(self.drop_unused_includes(line, leaf_deps))
            targets.append(leaf_obj)
        for t in targets + ["%s/%s" % (self.config, exe)]:
            for dep in self.deps(t):
                if dep.startswith(("/usr/", "/lib")) and not dep.startswith(self.sdk):
                    self.system_files.add(dep)

        # The project files the code generator reads.
        proj = os.path.join(self.kit, "project")
        copy(os.path.join(self.repo, manifest), os.path.join(proj, manifest))
        for src in toml_list(manifest_text, "hook_sources"):
            shutil.copytree(os.path.join(self.repo, src), os.path.join(proj, src), dirs_exist_ok=True)
        copy(os.path.join(self.repo, gen_dir, "codegen.partition.json"),
             os.path.join(proj, gen_dir, "codegen.partition.json"))
        if leaf_cmd:
            # What tools/leafgen reads besides the executable and the generated code: our sources
            # (for the functions they already handle) and the labels.
            shutil.copytree(os.path.join(self.repo, "src"), os.path.join(proj, "src"), dirs_exist_ok=True)
            for f in LEAF_FILES:
                copy(os.path.join(self.repo, f), os.path.join(proj, f))
        # CMake's precompiled-header files, as CMake wrote them but for the repository's path.
        pch_hxx = open(os.path.join(self.b, pch_dir, "cmake_pch.hxx")).read()
        pch_cxx = open(os.path.join(self.b, "CMakeFiles", recompiled, "cmake_pch.hxx.cxx")).read()
        if self.repo not in pch_hxx:
            sys.exit("make_build_kit: cmake_pch.hxx does not name the repository")
        maps = self.prefix_maps()

        with open(os.path.join(self.kit, variant + ".sh"), "w") as f:
            f.write("# Generated by tools/make_build_kit.py from our build's commands: do not edit.\n")
            f.write("# The build of %s, sourced by build_game.sh; run in $PROJ/$SF3_BUILD.\n" % exe)
            f.write("SF3_EXE=%s\nSF3_MANIFEST=%s\nSF3_GEN=%s\nSF3_XEX=%s\n" % (exe, manifest, gen_dir, xex_path))
            f.write("SF3_BUILD=%s\nSF3_OBJ_DIR=%s\n" % (build_rel, obj_dir))
            f.write("SF3_SOURCES='%s'\n" % " ".join(sources))
            f.write("sf3_pch() {\n")
            f.write("  mkdir -p %s %s\n" % (pch_dir, obj_dir))
            f.write("  cat > %s/cmake_pch.hxx <<SF3_EOF\n%sSF3_EOF\n" % (pch_dir, pch_hxx.replace(self.repo, "$PROJ")))
            f.write("  cat > CMakeFiles/%s/cmake_pch.hxx.cxx <<'SF3_EOF'\n%sSF3_EOF\n" % (recompiled, pch_cxx))
            f.write("  %s %s\n}\n" % (pch, maps))
            f.write("sf3_compile() {\n  %s %s\n}\n" % (template, maps))
            f.write("sf3_link() {\n  %s\n}\n" % link_cmd)
            # The short functions: translated from the executable (SF3_PE) by the release's
            # spectralforce3 (tools/leafgen in it), then compiled.
            f.write("sf3_leaf() {\n")
            if leaf_cmd:
                f.write('  "$LIBDIR/spectralforce3" --leafgen --root "$PROJ" --pe "$SF3_PE" '
                        '--out "$PROJ/%s/sf3_leaf_gen.inc" >/dev/null || return 1\n' % gen_dir)
                f.write("  mkdir -p %s\n" % shlex.quote(os.path.dirname(leaf_obj)))
                f.write("  %s %s\n" % (leaf_cmd, maps))
            else:
                f.write("  :\n")
            f.write("}\n")

    # ---- toolchain ------------------------------------------------------------------------
    def toolchain(self):
        sysroot = os.path.join(self.kit, "sysroot")
        llvm = os.path.join(self.kit, "llvm")
        clang = os.path.realpath(self.cxx)
        llvm_root = os.path.dirname(os.path.dirname(clang))  # /usr/lib/llvm-20
        version = re.search(r"clang version (\d+)", run([clang, "--version"])).group(1)
        resource = os.path.join(llvm_root, "lib", "clang", version)
        for f in sorted(self.system_files):
            real = f
            if f.startswith(resource):
                copy(real, os.path.join(llvm, "lib", "clang", version, os.path.relpath(f, resource)))
            else:
                copy(real, sysroot + f)
        # Linker scripts name more files (libc.so: libc.so.6, libc_nonshared.a, ld-linux).
        for f in list(self.system_files):
            if f.endswith(".so") and os.path.getsize(f) < 4096:
                text = open(f, errors="replace").read()
                for ref in re.findall(r"(/[^\s()]+)", text):
                    if os.path.exists(ref) and not os.path.exists(sysroot + ref):
                        copy(ref, sysroot + ref)
                        self.system_files.add(ref)
        # clang's driver looks for the GCC installation's crtbegin.o and libstdc++ folder.
        for d in (self.gcc_dir, "/usr/include/c++/" + os.path.basename(self.gcc_dir)):
            os.makedirs(sysroot + d, exist_ok=True)
        for name in ("crtbegin.o", "crtend.o"):  # what it checks to accept --gcc-install-dir
            src = os.path.join(self.gcc_dir, name)
            copy(src, sysroot + src)
            self.system_files.add(src)

        bin_dir = os.path.join(llvm, "bin")
        os.makedirs(bin_dir, exist_ok=True)
        shutil.copy2(clang, os.path.join(bin_dir, "clang-" + version))
        for name in ("clang", "clang++"):
            os.symlink("clang-" + version, os.path.join(bin_dir, name))
        lld = os.path.realpath(self.lld)
        shutil.copy2(lld, os.path.join(bin_dir, "lld"))
        os.symlink("lld", os.path.join(bin_dir, "ld.lld"))
        self.system_files.update([clang, lld])
        for binary in (clang, lld):
            for line in run(["ldd", binary]).splitlines():
                m = re.match(r"\s*(\S+) => (\S+)", line)
                if m and not GLIBC_AND_RUNTIME.match(m.group(1)):
                    dst = os.path.join(llvm, "lib", m.group(1))
                    if not os.path.exists(dst):
                        copy(m.group(2), dst)
                        self.system_files.add(os.path.realpath(m.group(2)))

        # ReXGlue's code generator, as the SDK ships it.
        rexglue = os.path.join(self.kit, "rexglue")
        copy(os.path.join(self.sdk, "bin", "rexglue"), os.path.join(rexglue, "bin", "rexglue"))
        for line in run(["ldd", os.path.join(self.sdk, "bin", "rexglue")]).splitlines():
            m = re.match(r"\s*(\S+) => (\S+)", line)
            if m and m.group(2).startswith(self.sdk):
                copy(m.group(2), os.path.join(rexglue, "lib", m.group(1)))
        # The modules it loads at run time (it starts the app's core modules to read the XEX).
        for name in ("filesystem", "hid", "apu", "ui", "gpu", "xam", "xbdm"):
            copy(os.path.join(self.sdk, "lib", "librex%s.so" % name),
                 os.path.join(rexglue, "lib", "librex%s.so" % name))
        shutil.copytree(os.path.join(self.sdk, "include"), os.path.join(self.kit, "sdk", "include"))

    def licenses(self):
        lic = os.path.join(self.kit, "licenses")
        os.makedirs(lic, exist_ok=True)
        for name in ("rexglue-COPYING.txt", "rexglue-NOTICE.txt"):
            p = os.path.join(self.sdk, "bin", name)
            if os.path.exists(p):
                shutil.copy2(p, lic)
        # The SDK's third-party licences (FFmpeg, SDL3, imgui, ...): its libraries carry that code.
        if os.path.isdir(os.path.join(self.sdk, "licenses")):
            shutil.copytree(os.path.join(self.sdk, "licenses"), os.path.join(lic, "rexglue-sdk"))
        def owner_of(path):
            try:
                for line in run(["dpkg", "-S", path]).splitlines():
                    if not line.startswith("diversion"):  # "pkg[:arch][, pkg]: path"
                        return line.split(": ")[0].split(",")[0].split(":")[0].strip()
            except subprocess.CalledProcessError:
                pass
            return None

        packages = {}
        for f in sorted(self.system_files):
            # usrmerge: the package may own the /lib path or the /usr/lib one
            alt = f[4:] if f.startswith("/usr/lib") else "/usr" + f
            owner = owner_of(f) or owner_of(alt) or owner_of(os.path.realpath(f)) or "unknown"
            packages.setdefault(owner, []).append(f)
        with open(os.path.join(lic, "SOURCES.txt"), "w") as out:
            out.write("The toolchain files in tools/build come from these Ubuntu packages, unchanged.\n"
                      "Their source code: https://launchpad.net/ubuntu/+source/<source package>, or\n"
                      "apt-get source <package>=<version>. Their licences are next to this file.\n\n")
            for pkg in sorted(packages):
                if pkg == "unknown":
                    continue
                info = run(["dpkg-query", "-W", "-f", "${Package} ${Version} (source ${source:Package})\n", pkg])
                out.write(info.splitlines()[0] + "\n")  # one line for a package installed for two architectures
                copyright_file = "/usr/share/doc/%s/copyright" % pkg
                if os.path.exists(copyright_file):
                    shutil.copy2(copyright_file, os.path.join(lic, pkg + ".copyright"))
            if "unknown" in packages:
                out.write("\nNot from a package: " + ", ".join(packages["unknown"]) + "\n")


def main():
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    kit = Kit(*sys.argv[1:])
    if os.path.exists(kit.kit):
        shutil.rmtree(kit.kit)
    os.makedirs(kit.kit)
    for variant in VARIANTS:
        kit.variant(variant)
    kit.toolchain()
    kit.licenses()
    shutil.copy2(os.path.join(kit.repo, "tools", "build_game.sh"), kit.kit)


if __name__ == "__main__":
    main()
