// spectralforce3 - the program a release ships: it builds the game from the player's own disc,
// then starts it.
//
// A release carries no game data. The game's programs (sf3_retail for the retail disc, sf3 for a
// devkit disc) are recompiled from the disc's default.xex, and the native renderer's shaders are
// translated from its effect files, so both are made on the player's PC:
//
//   spectralforce3 --prepare --game=<disc image or game folder>    build them (the setup step)
//   spectralforce3 [arguments]                                     play: starts the built game
//
// Building (recomplauncher.json "prepare"): the disc is read with ReXGlue's filesystem module, the
// one the game mounts it with. tools/build holds ReXGlue's code generator, the clang and headers
// our build compiled with, and our own code compiled, and makes the program as our build does:
// on Linux its build_game.sh runs the commands (tools/make_build_kit.py), on Windows this program
// runs them from tools/build/<variant>.txt (tools/make_build_kit_windows.py, "Windows" below). For
// the retail disc the effect files and the decoded executable then go through XenosRecomp's
// translator and DXC (tools/, as cmake/sf3_shaders.cmake does). Every file is checked against the
// hashes of ours (tools/build/expected.sha256, tools/shaders.sha256), so the player's game is the
// same files as ours, or the step fails and changes nothing.
//
// The retail build's short functions (src/hooks/sf3_leaf.cpp) are translated from the decoded
// executable after the code generator, by tools/leafgen, which this program carries: the kit's
// build calls it (spectralforce3 --leafgen on Linux, in this process on Windows) and compiles the
// result, as our build does (cmake/sf3_leaf.cmake).
//
// The game goes to <data>/game: <data> is RECOMPLAUNCHER_DATA under RecompLauncher, else this
// program's folder. It is built in <data>/game.partial, and each file is moved in when all of it
// is built and checked, so a run that was stopped never leaves half a game; a leftover .partial is
// removed at the start. Files the game itself wrote there (sf3.toml, logs/) stay. prepared.txt says
// a build finished (recomplauncher.json's "done"). When the game there is already this release's,
// it prints "progress 1 Already built". Lines "progress <0..1> <text>" report progress,
// "wrong-input game <reason>" a copy that is not the game.
//
// The game finds the release's libraries in the release folder: on Linux they are linked into the
// game folder, on Windows this program puts the release folder first in PATH when it starts the
// game (ReXGlue loads its modules from the folder of rexbase*.dll). Windows has no exec, so playing
// starts the game as a child process and returns its exit code.

#include <rex/filesystem/file.h>
#include <rex/filesystem/file_system.h>
#include <rex/filesystem/file_system_factory.h>
#include <rex/filesystem/xex.h>
#include <rex/logging/logger.h>
#include <rex/module.h>

#include "../tools/leafgen/leafgen.h"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <bcrypt.h>
#include <shellapi.h>
#include <rex/platform/file.h>
#include <rex/platform/process.h>
#else
#include <dlfcn.h>
#include <unistd.h>
#endif

#include <algorithm>
#include <cstdio>
#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace fs = std::filesystem;

namespace {

constexpr rex::u32 kRetailImageSize = 0x6D0000;  // the retail default.xex (NOTES.md)
constexpr rex::u32 kDevkitImageSize = 0x610000;  // the devkit disc's
constexpr const char* kEffects[] = {"Basic",    "BasicEffect", "BasicOccluder", "BasicWorld",
                                    "Particle", "PostProcess", "Shadow"};
constexpr const char* kMount = "\\Device\\SF3Disc";
constexpr int kNotBuilt = 120;  // recomplauncher.json exit_codes: not a code the game exits with

#ifdef _WIN32
constexpr const char* kExe = ".exe";
#else
constexpr const char* kExe = "";
#endif

struct Variant {
  const char* name;  // tools/build/<name>.sh (Linux) or <name>.txt (Windows)
  const char* exe;   // without .exe
  bool shaders;      // the native renderer's shaders (retail only)
};
constexpr Variant kRetail{"retail", "sf3_retail", true};
constexpr Variant kDevkit{"devkit", "sf3", false};

std::string ExeName(const Variant& v) { return std::string(v.exe) + kExe; }

// Paths as UTF-8 text, for messages and the build's commands (any folder name works on Windows).
std::string Str(const fs::path& p) {
  const std::u8string s = p.u8string();
  return {s.begin(), s.end()};
}
std::string Generic(const fs::path& p) {  // with forward slashes
  const std::u8string s = p.generic_u8string();
  return {s.begin(), s.end()};
}
fs::path FromUtf8(std::string_view s) { return fs::path(std::u8string(s.begin(), s.end())); }

void Progress(double at, const std::string& text) {
  std::printf("progress %.2f %s\n", at, text.c_str());
  std::fflush(stdout);
}

// Prints the reason last, as the launcher shows the last lines, and returns the exit code.
int Fail(const std::string& why) {
  std::printf("%s\n", why.c_str());
  std::fflush(stdout);
  return 1;
}

int WrongInput(const std::string& why) {
  std::printf("wrong-input game %s\n", why.c_str());
  return Fail(why);
}

std::string ReadText(const fs::path& path) {
  std::ifstream f(path, std::ios::binary);
  return {std::istreambuf_iterator<char>(f), {}};
}

bool WriteFile(const fs::path& path, const void* bytes, size_t size) {
  std::ofstream f(path, std::ios::binary);
  f.write(static_cast<const char*>(bytes), static_cast<std::streamsize>(size));
  return static_cast<bool>(f);
}
bool WriteFile(const fs::path& path, const std::vector<rex::u8>& bytes) {
  return WriteFile(path, bytes.data(), bytes.size());
}
bool WriteFile(const fs::path& path, const std::string& text) {
  return WriteFile(path, text.data(), text.size());
}

// The lines of a "<sha256>  <name>" list whose name is one of names (all lines when names is
// empty), written to dir/list_name. False when a name has no line.
bool WriteHashList(const fs::path& from, const std::vector<std::string>& names, const fs::path& to) {
  std::ifstream in(from, std::ios::binary);
  std::ofstream out(to, std::ios::binary);
  size_t found = 0;
  for (std::string line; std::getline(in, line);) {
    if (!line.empty() && line.back() == '\r') line.pop_back();
    const auto gap = line.find("  ");
    if (gap == std::string::npos) continue;
    const std::string name = line.substr(gap + 2);
    if (names.empty() || std::find(names.begin(), names.end(), name) != names.end()) {
      out << line << "\n";
      ++found;
    }
  }
  return names.empty() ? found > 0 : found == names.size();
}

// What a release's folder holds for building.
struct Release {
  fs::path dir;    // this program's folder: the libraries, tools/
  fs::path tools;  // tools/: the shader tools
  fs::path kit;    // tools/build: the program build
  fs::path game;   // <data>/game
};

// ---- platform parts ----------------------------------------------------------------------------
// HashesMatch(dir, list)       the files a hash list names in dir all have those hashes
// ListMismatches(dir, list)    prints the first ones that don't
// Jobs()                       compiles at once
// BuildProgram(...)            the program, from the XEX, with the kit (progress up to 0.92)
// TranslateShaders, CompileShaders   the shaders (tools/, as cmake/sf3_shaders.cmake)
// LinkLibraries(r, partial)    what the game folder needs of the release folder

#ifndef _WIN32

std::string Quote(const fs::path& p) {
  std::string out = "'";
  for (char c : p.string()) {
    if (c == '\'') out += "'\\''";
    else out += c;
  }
  return out + "'";
}

bool HashesMatch(const fs::path& dir, const fs::path& list) {
  const std::string cmd = "cd " + Quote(dir) + " && sha256sum -c --quiet --status " + Quote(list);
  return std::system(cmd.c_str()) == 0;
}

void ListMismatches(const fs::path& dir, const fs::path& list) {
  const std::string cmd = "cd " + Quote(dir) + " && sha256sum -c --quiet " + Quote(list) +
                          " 2>&1 | head -n 8";
  std::system(cmd.c_str());
}

// Compiles at once: the processors, but no more than the memory holds (a generated file takes up
// to about 2 GB to compile).
int Jobs() {
  const long cpus = sysconf(_SC_NPROCESSORS_ONLN);
  const long long memory = static_cast<long long>(sysconf(_SC_PHYS_PAGES)) * sysconf(_SC_PAGESIZE);
  const long long by_memory = memory / (2LL << 30);
  return static_cast<int>(std::max(1LL, std::min<long long>(cpus > 0 ? cpus : 2, by_memory)));
}

// tools/build/build_game.sh prints progress up to 0.92.
bool BuildProgram(const Release& r, const Variant& v, const fs::path& xex, const fs::path& pe,
                  const fs::path& out, const fs::path& work) {
  const std::string build = "SF3_PE=" + Quote(pe) + " LIBDIR=" + Quote(r.dir) + " JOBS=" + std::to_string(Jobs()) + " sh " +
                            Quote(r.kit / "build_game.sh") + " " + v.name + " " + Quote(xex) +
                            " " + Quote(out) + " " + Quote(work);
  return std::system(build.c_str()) == 0;
}

bool TranslateShaders(const Release& r, const fs::path& fx, const fs::path& hlsl, const fs::path& pe) {
  const std::string translate = "sh " + Quote(r.tools / "translate.sh") + " " +
                                Quote(r.tools / "xenos_hlsl") + " " + Quote(fx) + " " +
                                Quote(hlsl) + " " + Quote(pe);
  return std::system(translate.c_str()) == 0;
}

bool CompileShaders(const Release& r, const fs::path& hlsl, const fs::path& out) {
  const std::string compile = "sh " + Quote(r.tools / "compile_spirv.sh") + " " +
                              Quote(r.tools / "dxc") + " " + Quote(hlsl) + " " + Quote(out) + " " +
                              Quote(r.tools / "native_shaders");
  return std::system(compile.c_str()) == 0;
}

// The release's libraries, linked by relative path so the game finds them and its modules next
// to itself wherever the game folder moves along with the release.
std::string LinkLibraries(const Release& r, const fs::path& partial) {
  std::error_code ec;
  for (const auto& entry : fs::directory_iterator(r.dir, ec)) {
    const std::string name = entry.path().filename().string();
    if (name.find(".so") == std::string::npos || !entry.is_regular_file()) continue;
    fs::create_symlink(fs::relative(entry.path(), r.game), partial / name, ec);
    if (ec) return "Could not link " + name + ": " + ec.message();
  }
  return {};
}

#else  // _WIN32
// ---- Windows -----------------------------------------------------------------------------------
// The kit's commands (tools/build/<variant>.txt) run here: the code generator, then the
// precompiled header, the generated files (Jobs() at once) and the link, each clang command from a
// response file. The children run without a window, in a job that ends them if this program ends,
// and write to this program's output (RecompLauncher reads it) or to a log file.

std::wstring Wide(std::string_view text) {
  if (text.empty()) return {};
  const int size = MultiByteToWideChar(CP_UTF8, 0, text.data(), int(text.size()), nullptr, 0);
  std::wstring out(size_t(size), L'\0');
  MultiByteToWideChar(CP_UTF8, 0, text.data(), int(text.size()), out.data(), size);
  return out;
}

std::string Utf8(std::wstring_view text) {
  if (text.empty()) return {};
  const int size = WideCharToMultiByte(CP_UTF8, 0, text.data(), int(text.size()), nullptr, 0,
                                       nullptr, nullptr);
  std::string out(size_t(size), '\0');
  WideCharToMultiByte(CP_UTF8, 0, text.data(), int(text.size()), out.data(), size, nullptr, nullptr);
  return out;
}

// SHA-256 with Windows' own (bcrypt), as lowercase hex or raw bytes.
class Sha256 {
 public:
  Sha256() {
    if (BCryptOpenAlgorithmProvider(&alg_, BCRYPT_SHA256_ALGORITHM, nullptr, 0) == 0)
      BCryptCreateHash(alg_, &hash_, nullptr, 0, nullptr, 0, 0);
  }
  ~Sha256() {
    if (hash_) BCryptDestroyHash(hash_);
    if (alg_) BCryptCloseAlgorithmProvider(alg_, 0);
  }
  bool Update(const void* data, size_t size) {
    return hash_ && BCryptHashData(hash_, static_cast<PUCHAR>(const_cast<void*>(data)), ULONG(size), 0) == 0;
  }
  std::optional<std::vector<rex::u8>> Finish() {
    std::vector<rex::u8> digest(32);
    if (!hash_ || BCryptFinishHash(hash_, digest.data(), ULONG(digest.size()), 0) != 0) return std::nullopt;
    return digest;
  }

 private:
  BCRYPT_ALG_HANDLE alg_ = nullptr;
  BCRYPT_HASH_HANDLE hash_ = nullptr;
};

std::string Hex(const std::vector<rex::u8>& bytes) {
  static const char* digits = "0123456789abcdef";
  std::string out;
  for (rex::u8 b : bytes) out += {digits[b >> 4], digits[b & 15]};
  return out;
}

std::optional<std::string> HashFile(const fs::path& path) {
  std::ifstream f(path, std::ios::binary);
  if (!f) return std::nullopt;
  Sha256 hash;
  std::vector<char> buffer(1 << 20);
  while (f) {
    f.read(buffer.data(), std::streamsize(buffer.size()));
    if (f.gcount() > 0 && !hash.Update(buffer.data(), size_t(f.gcount()))) return std::nullopt;
  }
  auto digest = hash.Finish();
  if (!digest) return std::nullopt;
  return Hex(*digest);
}

// The names in a "<sha256>  <name>" list whose file in dir has another hash (all of them when the
// list can't be read).
std::vector<std::string> Mismatches(const fs::path& dir, const fs::path& list) {
  std::vector<std::string> bad;
  std::ifstream in(list, std::ios::binary);
  size_t lines = 0;
  for (std::string line; std::getline(in, line);) {
    if (!line.empty() && line.back() == '\r') line.pop_back();
    const auto gap = line.find("  ");
    if (gap == std::string::npos) continue;
    ++lines;
    const std::string name = line.substr(gap + 2);
    const auto actual = HashFile(dir / FromUtf8(name));
    if (!actual || *actual != line.substr(0, gap)) bad.push_back(name);
  }
  if (lines == 0) bad.push_back(Str(list.filename()));
  return bad;
}

bool HashesMatch(const fs::path& dir, const fs::path& list) {
  return Mismatches(dir, list.is_absolute() ? list : dir / list).empty();
}

void ListMismatches(const fs::path& dir, const fs::path& list) {
  const auto bad = Mismatches(dir, list.is_absolute() ? list : dir / list);
  for (size_t i = 0; i < bad.size() && i < 8; ++i) std::printf("%s: FAILED\n", bad[i].c_str());
}

int Jobs() {
  MEMORYSTATUSEX memory{sizeof(memory)};
  const long long by_memory =
      GlobalMemoryStatusEx(&memory) ? (long long)(memory.ullTotalPhys / (2ULL << 30)) : 1;
  const long long cpus = GetActiveProcessorCount(ALL_PROCESSOR_GROUPS);
  return int(std::clamp<long long>(std::min(cpus > 0 ? cpus : 2, by_memory), 1, 64));
}

// The children's job: they end when this program ends, as a stopped setup step expects.
HANDLE ChildJob() {
  static HANDLE job = [] {
    HANDLE j = CreateJobObjectW(nullptr, nullptr);
    if (j) {
      JOBOBJECT_EXTENDED_LIMIT_INFORMATION info{};
      info.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
      SetInformationJobObject(j, JobObjectExtendedLimitInformation, &info, sizeof(info));
    }
    return j;
  }();
  return job;
}

// An inheritable copy of one of this program's standard handles, or NUL when it has none (started
// from Explorer: it is a GUI program).
HANDLE Inheritable(DWORD which) {
  HANDLE h = which == STD_INPUT_HANDLE ? nullptr : GetStdHandle(which);
  HANDLE copy = nullptr;
  if (h && h != INVALID_HANDLE_VALUE &&
      DuplicateHandle(GetCurrentProcess(), h, GetCurrentProcess(), &copy, 0, TRUE, DUPLICATE_SAME_ACCESS))
    return copy;
  SECURITY_ATTRIBUTES sa{sizeof(sa), nullptr, TRUE};
  return CreateFileW(L"NUL", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa,
                     OPEN_EXISTING, 0, nullptr);
}

struct Task {
  fs::path exe;
  std::vector<std::string> args;  // UTF-8
  fs::path cwd;                   // empty: this program's
  fs::path log;                   // empty: this program's output
  ULONGLONG timeout_ms = 0;       // 0: none
};

// Starts a task; the process handle, or nullptr.
HANDLE Start(const Task& t) {
  static HANDLE in = Inheritable(STD_INPUT_HANDLE), out = Inheritable(STD_OUTPUT_HANDLE),
                err = Inheritable(STD_ERROR_HANDLE);
  HANDLE child_out = out, child_err = err, log = nullptr;
  if (!t.log.empty()) {
    SECURITY_ATTRIBUTES sa{sizeof(sa), nullptr, TRUE};
    log = CreateFileW(t.log.c_str(), GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_DELETE, &sa,
                      CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (log == INVALID_HANDLE_VALUE) return nullptr;
    child_out = child_err = log;
  }
  // Only these handles go to the child, so tasks started side by side don't hold each other's logs.
  std::vector<HANDLE> handles;
  for (HANDLE h : {in, child_out, child_err})
    if (h && h != INVALID_HANDLE_VALUE && std::find(handles.begin(), handles.end(), h) == handles.end())
      handles.push_back(h);
  SIZE_T size = 0;
  InitializeProcThreadAttributeList(nullptr, 1, 0, &size);
  std::vector<char> buffer(size);
  auto* attributes = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(buffer.data());
  bool have_list = InitializeProcThreadAttributeList(attributes, 1, 0, &size) &&
                   UpdateProcThreadAttribute(attributes, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST,
                                             handles.data(), handles.size() * sizeof(HANDLE),
                                             nullptr, nullptr);
  STARTUPINFOEXW startup{};
  startup.StartupInfo.cb = sizeof(startup);
  startup.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
  startup.StartupInfo.hStdInput = in;
  startup.StartupInfo.hStdOutput = child_out;
  startup.StartupInfo.hStdError = child_err;
  if (have_list) startup.lpAttributeList = attributes;
  std::wstring command = rex::platform::detail::BuildCommandLine(t.exe.wstring(), t.args);
  PROCESS_INFORMATION process{};
  const DWORD flags = CREATE_NO_WINDOW | CREATE_SUSPENDED | (have_list ? EXTENDED_STARTUPINFO_PRESENT : 0);
  const BOOL started = CreateProcessW(t.exe.c_str(), command.data(), nullptr, nullptr, TRUE, flags,
                                      nullptr, t.cwd.empty() ? nullptr : t.cwd.c_str(),
                                      &startup.StartupInfo, &process);
  if (have_list) DeleteProcThreadAttributeList(attributes);
  if (log) CloseHandle(log);
  if (!started) {
    std::printf("Could not start %s (error %lu).\n", Str(t.exe).c_str(), GetLastError());
    return nullptr;
  }
  if (HANDLE job = ChildJob()) AssignProcessToJobObject(job, process.hProcess);
  ResumeThread(process.hThread);
  CloseHandle(process.hThread);
  return process.hProcess;
}

// Runs the tasks, jobs at once, in order; done(index, exit code) after each, with -1 for one that
// did not start or ran out of time. When done returns false the ones still running are stopped,
// no more start, and RunTasks returns false.
bool RunTasks(const std::vector<Task>& tasks, int jobs, const std::function<bool(size_t, long)>& done) {
  struct Running {
    HANDLE process;
    size_t index;
    ULONGLONG started;
  };
  std::vector<Running> running;
  size_t next = 0;
  bool ok = true;
  while (ok && (next < tasks.size() || !running.empty())) {
    while (ok && next < tasks.size() && running.size() < size_t(std::max(jobs, 1))) {
      if (HANDLE p = Start(tasks[next])) running.push_back({p, next, GetTickCount64()});
      else ok = done(next, -1);
      ++next;
    }
    if (running.empty()) continue;
    std::vector<HANDLE> handles;
    for (const Running& r : running) handles.push_back(r.process);
    WaitForMultipleObjects(DWORD(handles.size()), handles.data(), FALSE, 250);
    for (size_t i = 0; ok && i < running.size();) {
      const Running r = running[i];
      long code = -1;
      if (WaitForSingleObject(r.process, 0) == WAIT_OBJECT_0) {
        DWORD exit_code = 1;
        GetExitCodeProcess(r.process, &exit_code);
        code = long(exit_code);
      } else if (const ULONGLONG limit = tasks[r.index].timeout_ms;
                 limit && GetTickCount64() - r.started > limit) {
        TerminateProcess(r.process, 1);
        WaitForSingleObject(r.process, INFINITE);
      } else {
        ++i;
        continue;
      }
      CloseHandle(r.process);
      running.erase(running.begin() + long(i));
      ok = done(r.index, code);
    }
  }
  for (const Running& r : running) {
    TerminateProcess(r.process, 1);
    WaitForSingleObject(r.process, INFINITE);
    CloseHandle(r.process);
  }
  return ok;
}

long RunOne(const Task& task) {
  long result = -1;
  RunTasks({task}, 1, [&](size_t, long code) {
    result = code;
    return true;
  });
  return result;
}

// An argument as clang reads it from a response file on Windows (CommandLineToArgvW's rules).
std::string QuoteArgument(const std::string& arg) {
  std::string out = "\"";
  size_t backslashes = 0;
  for (char c : arg) {
    if (c == '\\') {
      ++backslashes;
      continue;
    }
    out.append(c == '"' ? backslashes * 2 + 1 : backslashes, '\\');
    out += c;
    backslashes = 0;
  }
  out.append(backslashes * 2, '\\');
  return out + "\"";
}

// tools/build/<variant>.txt (tools/make_build_kit_windows.py).
struct KitBuild {
  std::map<std::string, std::string> keys;
  std::vector<std::pair<std::string, std::string>> files;  // build-relative file, kit-relative template
  std::vector<std::string> sources;
  std::map<std::string, std::vector<std::string>> sections;  // pch, compile, link
};

std::optional<KitBuild> ReadKitBuild(const fs::path& path) {
  std::ifstream in(path, std::ios::binary);
  if (!in) return std::nullopt;
  KitBuild kit;
  std::vector<std::string>* section = nullptr;
  for (std::string line; std::getline(in, line);) {
    if (!line.empty() && line.back() == '\r') line.pop_back();
    if (line.size() > 2 && line.front() == '[' && line.back() == ']') {
      section = &kit.sections[line.substr(1, line.size() - 2)];
    } else if (section) {
      section->push_back(line);
    } else if (!line.empty() && line[0] != '#') {
      const auto space = line.find(' ');
      if (space == std::string::npos) return std::nullopt;
      const std::string key = line.substr(0, space), value = line.substr(space + 1);
      if (key == "source") {
        kit.sources.push_back(value);
      } else if (key == "file") {
        const auto gap = value.find(' ');
        if (gap == std::string::npos) return std::nullopt;
        kit.files.emplace_back(value.substr(0, gap), value.substr(gap + 1));
      } else {
        kit.keys[key] = value;
      }
    }
  }
  for (const char* key : {"exe", "manifest", "xex", "build", "config", "objdir", "pchdir"})
    if (!kit.keys.count(key)) return std::nullopt;
  for (const char* name : {"pch", "compile", "link"})
    if (kit.sections[name].empty()) return std::nullopt;
  return kit;
}

std::string Expand(std::string text, const std::vector<std::pair<std::string, std::string>>& vars) {
  for (const auto& [name, value] : vars) {
    for (size_t at = 0; (at = text.find(name, at)) != std::string::npos; at += value.size())
      text.replace(at, name.size(), value);
  }
  return text;
}

// A clang command of the kit: the program, and the rest in a response file (the link's command is
// longer than Windows takes).
Task ClangTask(const std::vector<std::string>& section, const std::vector<std::pair<std::string, std::string>>& vars,
               const fs::path& rsp, const fs::path& cwd) {
  std::string text;
  for (size_t i = 1; i < section.size(); ++i) text += QuoteArgument(Expand(section[i], vars)) + "\n";
  WriteFile(rsp, text);
  return Task{FromUtf8(Expand(section[0], vars)), {"@" + Generic(rsp)}, cwd};
}

// The PDB GUID of a program the kit linked, as our build sets it (tools/windows/pe_stamp.py: the
// first 16 bytes of the SHA-256 of the program with the GUID zeroed), in the program and its PDB.
std::string StampProgram(const fs::path& exe_path) {
  auto exe = ReadText(exe_path);
  auto u16 = [](const std::string& b, size_t o) -> rex::u32 {
    return o + 2 <= b.size() ? rex::u32(rex::u8(b[o]) | rex::u8(b[o + 1]) << 8) : 0;
  };
  auto u32 = [](const std::string& b, size_t o) -> rex::u32 {
    return o + 4 <= b.size() ? rex::u32(rex::u8(b[o]) | rex::u8(b[o + 1]) << 8 |
                                        rex::u8(b[o + 2]) << 16 | rex::u32(rex::u8(b[o + 3])) << 24)
                             : 0;
  };
  const size_t pe = u32(exe, 0x3C);
  if (exe.compare(pe, 4, std::string("PE\0\0", 4)) != 0) return "not a PE file";
  const size_t coff = pe + 4, opt = coff + 20;
  const size_t sections = u16(exe, coff + 2), opt_size = u16(exe, coff + 16);
  if (u16(exe, opt) != 0x20B) return "not a 64-bit program";
  const rex::u32 debug_rva = u32(exe, opt + 112 + 6 * 8), debug_size = u32(exe, opt + 112 + 6 * 8 + 4);
  size_t table = 0;
  for (size_t i = 0; i < sections; ++i) {
    const size_t s = opt + opt_size + 40 * i;
    const rex::u32 va = u32(exe, s + 12), raw_size = u32(exe, s + 16), raw = u32(exe, s + 20);
    if (va <= debug_rva && debug_rva < va + raw_size) table = raw + debug_rva - va;
  }
  size_t at = 0;
  for (size_t i = 0; table && i < debug_size / 28; ++i) {
    const size_t entry = table + 28 * i;
    const size_t record = u32(exe, entry + 24);
    if (u32(exe, entry + 12) == 2 && exe.compare(record, 4, "RSDS") == 0) at = record + 4;
  }
  if (!at || at + 16 > exe.size()) return "no CodeView record";
  const std::string old = exe.substr(at, 16);
  std::fill_n(exe.begin() + long(at), 16, '\0');
  Sha256 hash;
  hash.Update(exe.data(), exe.size());
  const auto digest = hash.Finish();
  if (!digest) return "SHA-256 failed";
  const std::string guid(digest->begin(), digest->begin() + 16);
  exe.replace(at, 16, guid);

  fs::path pdb_path = exe_path;
  pdb_path.replace_extension(".pdb");
  std::error_code ec;
  if (fs::exists(pdb_path, ec)) {
    std::string pdb = ReadText(pdb_path);
    static const std::string kMagic("Microsoft C/C++ MSF 7.00\r\n\x1a" "DS\0\0\0", 32);
    if (pdb.compare(0, kMagic.size(), kMagic) != 0) return "the PDB is not an MSF 7.00 file";
    const size_t block = u32(pdb, 32), dir_bytes = u32(pdb, 44), map_addr = u32(pdb, 52);
    if (!block) return "the PDB has no block size";
    std::string directory;
    for (size_t i = 0; i < (dir_bytes + block - 1) / block; ++i)
      directory += pdb.substr(size_t(u32(pdb, map_addr * block + 4 * i)) * block, block);
    const size_t streams = u32(directory, 0);
    rex::u32 size0 = u32(directory, 4);
    if (size0 == 0xFFFFFFFF) size0 = 0;
    const size_t first_block = 4 + 4 * streams + 4 * ((size0 + block - 1) / block);
    const size_t p = size_t(u32(directory, first_block)) * block + 12;
    if (p + 16 > pdb.size() || (pdb.compare(p, 16, old) != 0 && pdb.compare(p, 16, guid) != 0))
      return "the PDB is not the program's";
    pdb.replace(p, 16, guid);
    if (!WriteFile(pdb_path, pdb)) return "could not write " + Str(pdb_path);
  }
  if (!WriteFile(exe_path, exe)) return "could not write " + Str(exe_path);
  return {};
}

// The kit's commands, run in work/p, a copy of our repository's layout; prints progress up to 0.92.
// pe: the decoded executable, for the short functions (retail).
bool BuildProgram(const Release& r, const Variant& v, const fs::path& xex, const fs::path& pe,
                  const fs::path& out, const fs::path& work) {
  std::error_code ec;
  const auto kit = ReadKitBuild(r.kit / (std::string(v.name) + ".txt"));
  if (!kit) {
    std::printf("tools/build/%s.txt can't be read.\n", v.name);
    return false;
  }
  const auto& keys = kit->keys;
  const fs::path proj = work / "p", rsp = work / "rsp";
  fs::remove_all(work, ec);
  fs::create_directories(rsp, ec);
  fs::copy(r.kit / "project", proj, fs::copy_options::recursive, ec);
  const fs::path proj_xex = proj / FromUtf8(keys.at("xex"));
  fs::create_directories(proj_xex.parent_path(), ec);
  fs::copy_file(xex, proj_xex, fs::copy_options::overwrite_existing, ec);
  if (ec) {
    std::printf("Could not set up %s: %s\n", Str(work).c_str(), ec.message().c_str());
    return false;
  }
  const std::string& exe = keys.at("exe");

  Progress(0.05, "Generating the code of " + exe);
  fs::path rexglue;
  for (const auto& entry : fs::directory_iterator(r.kit / "rexglue", ec))
    if (entry.path().extension() == ".exe") rexglue = entry.path();
  if (RunOne(Task{rexglue, {"--log-level", "warn", "codegen", keys.at("manifest")}, proj}) != 0) {
    std::printf("failed: generating the code\n");
    return false;
  }

  // Our build's commands, run in the same layout: proj is the repository, proj/<build> its
  // binary dir.
  const fs::path build = proj / FromUtf8(keys.at("build"));
  const std::vector<std::pair<std::string, std::string>> vars = {
      {"$KIT", Generic(r.kit)}, {"$PROJ", Generic(proj)}, {"$OUT", Generic(out)}};
  for (const char* dir : {"objdir", "pchdir", "config"})
    fs::create_directories(build / FromUtf8(keys.at(dir)), ec);
  for (const auto& [file, from] : kit->files) {
    if (!WriteFile(build / FromUtf8(file), Expand(ReadText(r.kit / FromUtf8(from)), {{"$PROJ", Generic(proj)}}))) {
      std::printf("Could not write %s.\n", file.c_str());
      return false;
    }
  }
  if (ec) {
    std::printf("Could not set up %s: %s\n", Str(build).c_str(), ec.message().c_str());
    return false;
  }

  // The short functions: translated from the executable by tools/leafgen, as our build does.
  const bool has_leaf = kit->sections.count("leaf") && !kit->sections.at("leaf").empty();
  if (has_leaf) {
    Progress(0.09, "Translating the short functions of " + exe);
    sf3::leafgen::Options leaf;
    leaf.root = proj;
    leaf.pe = pe;
    leaf.out = proj / FromUtf8(keys.at("gen")) / "sf3_leaf_gen.inc";
    if (const std::string err = sf3::leafgen::Run(leaf); !err.empty()) {
      std::printf("failed: the short functions: %s\n", err.c_str());
      return false;
    }
    if (kit->keys.count("leafdir")) fs::create_directories(build / FromUtf8(keys.at("leafdir")), ec);
    if (ec) {
      std::printf("Could not set up %s: %s\n", Str(build).c_str(), ec.message().c_str());
      return false;
    }
  }

  Progress(0.10, "Compiling " + exe);
  if (RunOne(ClangTask(kit->sections.at("pch"), vars, rsp / "pch.rsp", build)) != 0) {
    std::printf("failed: the precompiled header\n");
    return false;
  }
  std::vector<Task> compiles;
  std::vector<std::string> names;
  // The short functions, compiled first (the longest compile).
  if (has_leaf) {
    compiles.push_back(ClangTask(kit->sections.at("leaf"), vars, rsp / "leaf.rsp", build));
    names.push_back("the short functions");
  }
  for (const std::string& name : kit->sources) {
    auto file_vars = vars;
    file_vars.emplace_back("$NAME", name);
    compiles.push_back(ClangTask(kit->sections.at("compile"), file_vars, rsp / (name + ".rsp"), build));
    names.push_back(name);
  }
  size_t compiled = 0;
  const bool ok = RunTasks(compiles, Jobs(), [&](size_t i, long code) {
    if (code != 0) {
      std::printf("failed: %s\n", names[i].c_str());
      return false;
    }
    ++compiled;
    std::printf("progress %.2f Compiling (%zu of %zu)\n", 0.10 + 0.80 * double(compiled) / double(compiles.size()),
                compiled, compiles.size());
    std::fflush(stdout);
    return true;
  });
  if (!ok) return false;

  Progress(0.92, "Linking " + exe);
  fs::create_directories(out.parent_path(), ec);
  if (RunOne(ClangTask(kit->sections.at("link"), vars, rsp / "link.rsp", build)) != 0) {
    std::printf("failed: linking\n");
    return false;
  }
  if (const std::string err = StampProgram(out); !err.empty()) {
    std::printf("failed: stamping %s: %s\n", exe.c_str(), err.c_str());
    return false;
  }
  return true;
}

// The files of dir with extension, in byte order (the order of LC_ALL=C's shell globs).
std::vector<fs::path> Sorted(const fs::path& dir, std::string_view extension) {
  std::vector<fs::path> files;
  std::error_code ec;
  for (const auto& entry : fs::directory_iterator(dir, ec))
    if (entry.is_regular_file() && (extension.empty() || entry.path().extension() == extension))
      files.push_back(entry.path());
  std::sort(files.begin(), files.end(),
            [](const fs::path& a, const fs::path& b) { return Str(a.filename()) < Str(b.filename()); });
  return files;
}

// As tools/xenos/translate.sh: every shader container in the effect files, translated to HLSL,
// one process per shader so a failure stays with that shader, and hlsl/index.tsv (each shader's
// name and the FNV-1a 64 of its container). The decoded executable's shaders are translated too,
// but their failures do not fail the build.
bool TranslateShaders(const Release& r, const fs::path& fx, const fs::path& hlsl, const fs::path& pe) {
  std::error_code ec;
  fs::create_directories(hlsl, ec);
  const fs::path xenos = r.tools / "xenos_hlsl.exe";
  struct Shader {
    std::string name, hash;
    bool required;
  };
  std::vector<Shader> shaders;
  std::vector<Task> tasks;
  std::vector<std::pair<fs::path, bool>> inputs;
  for (const fs::path& f : Sorted(fx, "")) inputs.emplace_back(f, true);
  inputs.emplace_back(pe, false);
  for (size_t i = 0; i < inputs.size(); ++i) {
    const auto& [file, required] = inputs[i];
    const fs::path list = hlsl / ("list" + std::to_string(i) + ".tsv");
    if (RunOne(Task{xenos, {"list", Str(file)}, {}, list}) != 0) {
      std::printf("failed: listing the shaders of %s\n", Str(file.filename()).c_str());
      return false;
    }
    std::ifstream in(list, std::ios::binary);
    for (std::string line; std::getline(in, line);) {
      // file, offset, size, stage, hash; the file name may hold tabs no more than ours do.
      std::vector<std::string> fields;
      for (size_t at = 0, tab; ; at = tab + 1) {
        tab = line.find('\t', at);
        fields.push_back(line.substr(at, tab - at));
        if (tab == std::string::npos) break;
      }
      if (fields.size() != 5) continue;
      const std::string name = Str(file.stem()) + "_" + fields[1] + "_" + fields[3];
      shaders.push_back({name, fields[4], required});
      tasks.push_back(Task{xenos, {"one", Str(file), fields[1], Str(hlsl / FromUtf8(name + ".hlsl"))},
                           {}, hlsl / FromUtf8(name + ".err"), 20000});
    }
  }
  std::vector<long> codes(tasks.size(), -1);
  RunTasks(tasks, Jobs(), [&](size_t i, long code) {
    codes[i] = code;
    return true;
  });
  std::string index;
  int ok = 0, bad = 0, extra_bad = 0;
  for (size_t i = 0; i < shaders.size(); ++i) {
    const fs::path out = hlsl / FromUtf8(shaders[i].name);
    if (codes[i] == 0) {
      ++ok;
      fs::remove(fs::path(out).concat(".err"), ec);
      index += shaders[i].name + "\t" + shaders[i].hash + "\n";
    } else {
      fs::remove(fs::path(out).concat(".hlsl"), ec);
      if (shaders[i].required) {
        ++bad;
        std::printf("failed: %s (see %s.err)\n", shaders[i].name.c_str(), Str(out).c_str());
      } else {
        ++extra_bad;
      }
    }
  }
  WriteFile(hlsl / "index.tsv", index);
  std::printf("%d translated, %d failed, %d of the extra files' shaders not translated\n", ok, bad, extra_bad);
  std::fflush(stdout);
  return bad == 0 && ok > 0;
}

// As tools/xenos/compile_spirv.sh: the HLSL and the renderer's own shaders to SPIR-V with DXC,
// with the flags XenosRecomp uses for SPIR-V. Its messages go to <out>.log/.
bool CompileShaders(const Release& r, const fs::path& hlsl, const fs::path& out) {
  std::error_code ec;
  const fs::path log = fs::path(out).concat(".log");
  fs::create_directories(out, ec);
  fs::create_directories(log, ec);
  std::vector<fs::path> files = Sorted(hlsl, ".hlsl");
  for (const fs::path& f : Sorted(r.tools / "native_shaders", ".hlsl")) files.push_back(f);
  std::vector<Task> tasks;
  for (const fs::path& f : files) {
    const std::string name = Str(f.stem());
    std::vector<std::string> args = name.ends_with("_vs")
                                        ? std::vector<std::string>{"-T", "vs_6_0", "-fvk-invert-y"}
                                        : std::vector<std::string>{"-T", "ps_6_0"};
    for (const char* a : {"-HV", "2021", "-all-resources-bound", "-spirv", "-fvk-use-dx-layout",
                          "-Qstrip_debug", "-Fo"})
      args.push_back(a);
    args.push_back(Str(out / FromUtf8(name + ".spv")));
    args.push_back(Str(f));
    tasks.push_back(Task{r.tools / "dxc" / "dxc.exe", args, {}, log / FromUtf8(name + ".log")});
  }
  int ok = 0, bad = 0;
  RunTasks(tasks, Jobs(), [&](size_t i, long code) {
    const fs::path& file = tasks[i].log;
    if (code == 0) {
      ++ok;
      if (fs::file_size(file, ec) == 0) fs::remove(file, ec);
    } else {
      ++bad;
      std::printf("failed: %s (see %s)\n", Str(files[i].stem()).c_str(), Str(file).c_str());
    }
    return true;
  });
  fs::copy_file(hlsl / "index.tsv", out / "index.tsv", fs::copy_options::overwrite_existing, ec);
  std::printf("%d compiled, %d failed\n", ok, bad);
  std::fflush(stdout);
  return bad == 0 && ok > 0;
}

// Nothing: the game finds the release's DLLs through PATH (Play).
std::string LinkLibraries(const Release&, const fs::path&) { return {}; }

#endif  // _WIN32

// True when game holds this release's build of the variant, shaders included.
bool AlreadyBuilt(const Release& r, const Variant& v, const fs::path& game) {
  std::error_code ec;
  if (ReadText(game / "prepared.txt") != std::string(v.name) + "\n") return false;
  const fs::path list = game / ".expected.sha256";
  if (!WriteHashList(r.kit / "expected.sha256", {ExeName(v)}, list)) return false;
  bool ok = HashesMatch(game, list);
  fs::remove(list, ec);
  if (ok && v.shaders) {
    const fs::path shaders = game / "shaders";
    ok = fs::is_regular_file(shaders / "shaders.sha256", ec) &&
         ReadText(shaders / "shaders.sha256") == ReadText(r.tools / "shaders.sha256") &&
         HashesMatch(shaders, "shaders.sha256");
  }
  return ok;
}

// The interfaces the filesystem module asks for when it connects: only the process logger.
class HostInterfaces final : public rex::IInterfaceFactory {
 public:
  rex::IInterface* Find(std::string_view name, rex::u32 version) override {
    if (name == rex::ILogger::kInterface.name && version == rex::ILogger::kInterface.version)
      return static_cast<rex::ILogger*>(&rex::GetLogger());
    return nullptr;
  }
  std::vector<rex::IInterface*> FindAll(std::string_view name, rex::u32 version) override {
    if (rex::IInterface* found = Find(name, version)) return {found};
    return {};
  }
};

// ReXGlue's filesystem module, loaded from next to this program as the game loads it.
struct FileSystemModule {
  rex::IModule* module = nullptr;
  rex::filesystem::IFileSystemFactory* factory = nullptr;
  HostInterfaces host;

  std::string Load(const fs::path& dir) {
    std::error_code ec;
    rex::CreateInterfaceFn create = nullptr;
#ifdef _WIN32
    constexpr std::string_view kPrefix = "rexfilesystem", kExtension = ".dll";
#else
    constexpr std::string_view kPrefix = "librexfilesystem", kExtension = ".so";
#endif
    fs::path file;
    for (const auto& entry : fs::directory_iterator(dir, ec)) {
      if (Str(entry.path().filename()).starts_with(kPrefix) && entry.path().extension() == kExtension) {
        file = entry.path();
        break;
      }
    }
    if (file.empty())
      return std::string(kPrefix) + "*" + std::string(kExtension) + " is missing next to spectralforce3";
#ifdef _WIN32
    HMODULE library = LoadLibraryW(file.c_str());
    if (!library) return "could not load " + Str(file.filename()) + " (error " + std::to_string(GetLastError()) + ")";
    create = reinterpret_cast<rex::CreateInterfaceFn>(
        reinterpret_cast<void*>(GetProcAddress(library, rex::kCreateInterfaceSymbol)));
#else
    void* library = dlopen(file.c_str(), RTLD_NOW);
    if (!library) return dlerror();
    create = reinterpret_cast<rex::CreateInterfaceFn>(dlsym(library, rex::kCreateInterfaceSymbol));
#endif
    if (!create) return "the filesystem module has no interfaces";
    module = static_cast<rex::IModule*>(
        create(rex::IModule::kInterface.name, rex::IModule::kInterface.version));
    if (!module) return "the filesystem module did not answer";
    if (auto r = module->Connect(host); !r) return r.error().message;
    if (auto r = module->Init(); !r) return r.error().message;
    using Factory = rex::filesystem::IFileSystemFactory;
    factory = static_cast<Factory*>(create(Factory::kInterface.name, Factory::kInterface.version));
    if (!factory) return "the filesystem module has no file system factory";
    return {};
  }
};

std::optional<std::vector<rex::u8>> ReadDiscFile(rex::filesystem::IFileSystem& disc,
                                                 const std::string& path) {
  auto opened = disc.Open(std::string(kMount) + "\\" + path, {});
  if (!opened || !opened->file) return std::nullopt;
  std::vector<rex::u8> bytes(opened->file->GetInfo().size);
  auto read = opened->file->Read(bytes, 0);
  if (!read || *read != bytes.size()) return std::nullopt;
  return bytes;
}

// Scratch files: under RecompLauncher in the setup step's own temp folder, which it empties after
// every run (DEVELOPERS.md, "Temp is temp"); else beside the build.
fs::path WorkFolder(const fs::path& partial) {
#ifdef _WIN32
  const wchar_t* temp = _wgetenv(L"TEMP");
  if (_wgetenv(L"RECOMPLAUNCHER") && temp && *temp) return fs::path(temp) / "sf3-build";
  return partial / "w";  // short: Windows paths have a length limit, and the build's are long
#else
  const char* temp = std::getenv("TMPDIR");
  if (std::getenv("RECOMPLAUNCHER") && temp && *temp) return fs::path(temp) / "sf3-build";
  return partial / "work";
#endif
}

int Prepare(const Release& r, const fs::path& game_copy) {
  std::error_code ec;
  const fs::path partial = fs::path(r.game).concat(".partial");
  fs::remove_all(partial, ec);  // a run that was stopped

#ifdef _WIN32
  const fs::path kit_marker = r.kit / "retail.txt";
#else
  const fs::path kit_marker = r.kit / "build_game.sh";
#endif
  if (!fs::is_regular_file(kit_marker, ec) || !fs::is_regular_file(r.tools / "shaders.sha256", ec))
    return Fail("No tools/ folder next to spectralforce3: this is not a release folder. A source "
                "build makes the game with CMake.");

  if (game_copy.empty()) {
    for (const Variant* v : {&kRetail, &kDevkit}) {
      if (AlreadyBuilt(r, *v, r.game)) {
        Progress(1, "Already built");
        return 0;
      }
    }
    return Fail("Choose your disc image or game folder: spectralforce3 --prepare --game=<path>");
  }
  if (!fs::exists(game_copy, ec)) return WrongInput("There is nothing at " + Str(game_copy) + ".");

  Progress(0, "Reading your disc");
  FileSystemModule rex_fs;
  if (const std::string err = rex_fs.Load(r.dir); !err.empty())
    return Fail("The disc reader did not start: " + err);
  auto disc = rex_fs.factory->Create();
  rex::filesystem::MountEntry mount;
  mount.path = kMount;
  mount.type = fs::is_directory(game_copy, ec) ? rex::filesystem::ProviderType::kHostDirectory
                                               : rex::filesystem::ProviderType::kDiscImage;
  mount.source = game_copy;
  if (auto m = disc->Mount(mount); !m)
    return WrongInput("This isn't an Xbox 360 disc image or game folder (" + m.error().message + ").");

  auto xex = ReadDiscFile(*disc, "default.xex");
  if (!xex) return WrongInput("There is no default.xex on it: this isn't an Xbox 360 game.");
  auto image = rex_fs.factory->ParseXEX(*xex);
  if (!image) return WrongInput("Its default.xex can't be read.");
  const rex::u32 size = (*image)->GetImageSize();
  const Variant* variant = size == kRetailImageSize ? &kRetail
                           : size == kDevkitImageSize ? &kDevkit
                                                      : nullptr;
  if (!variant)
    return WrongInput("This is another game, or another release of Spectral Force 3. It needs "
                      "the retail disc, Spectral Force 3 (USA, Japan).");
  if (AlreadyBuilt(r, *variant, r.game)) {
    Progress(1, "Already built");
    return 0;
  }
  const std::string exe = ExeName(*variant);

  // Everything from the disc first, so the long build never stops on a bad copy.
  const fs::path work = WorkFolder(partial);
  fs::remove_all(work, ec);
  fs::create_directories(work / "fx", ec);
  if (ec) return Fail("Could not create " + Str(work) + ": " + ec.message());
  if (!WriteFile(work / "default.xex", *xex)) return Fail("Could not write to " + Str(work) + ".");
  if (variant->shaders) {
    for (const char* name : kEffects) {
      const std::string path = std::string("360ResourceEN\\") + name + ".obj";
      auto bytes = ReadDiscFile(*disc, path);
      if (!bytes) return WrongInput(path + " is missing from it: is the copy complete?");
      if (!WriteFile(work / "fx" / (std::string(name) + ".obj"), *bytes))
        return Fail("Could not write to " + Str(work) + ".");
    }
    std::vector<rex::u8> pe(size);
    if (auto d = (*image)->Decode(*xex, pe); !d)
      return WrongInput("Its default.xex can't be decoded (" + d.error().message + ").");
    if (!WriteFile(work / "retail.pe", pe)) return Fail("Could not write to " + Str(work) + ".");
  }
  disc.reset();

  // The program: progress up to 0.92.
  fs::create_directories(partial, ec);
  if (!BuildProgram(r, *variant, work / "default.xex", variant->shaders ? work / "retail.pe" : fs::path(),
                    partial / exe, work / "build")) {
    fs::remove_all(work, ec);
    fs::remove_all(partial, ec);
    return Fail("Building " + exe + " failed. Send the lines above with a bug report.");
  }
  const fs::path program_list = work / "program.sha256";
  if (!WriteHashList(r.kit / "expected.sha256", {exe}, program_list) ||
      !HashesMatch(partial, program_list)) {
    fs::remove_all(work, ec);
    fs::remove_all(partial, ec);
    return Fail("The " + exe + " built from your disc is not the one this release was made "
                "with. Is it the retail disc, Spectral Force 3 (USA, Japan)?");
  }

  if (variant->shaders) {
    Progress(0.93, "Translating the game's shaders");
    if (!TranslateShaders(r, work / "fx", work / "hlsl", work / "retail.pe"))
      return Fail("Translating the shaders failed. Send the lines above with a bug report.");
    Progress(0.97, "Compiling the shaders");
    if (!CompileShaders(r, work / "hlsl", partial / "shaders"))
      return Fail("Compiling the shaders failed. Send the lines above with a bug report.");
    fs::copy_file(r.tools / "shaders.sha256", partial / "shaders" / "shaders.sha256",
                  fs::copy_options::overwrite_existing, ec);
    if (ec || !HashesMatch(partial / "shaders", "shaders.sha256")) {
      ListMismatches(partial / "shaders", "shaders.sha256");
      fs::remove_all(work, ec);
      fs::remove_all(partial, ec);
      return Fail("The shaders built from your disc are not the ones this release was made with. "
                  "Is it the retail disc, Spectral Force 3 (USA, Japan)?");
    }
    fs::remove_all(partial / "shaders.log", ec);
  }
  fs::remove_all(work, ec);

  Progress(0.99, "Putting it in place");
  fs::create_directories(r.game, ec);
  if (const std::string err = LinkLibraries(r, partial); !err.empty()) return Fail(err);
  std::ofstream(partial / "prepared.txt", std::ios::binary) << variant->name << "\n";
  // Moved in one by one, prepared.txt last; what the game wrote in the folder stays.
  std::vector<fs::path> entries;
  for (const auto& entry : fs::directory_iterator(partial, ec))
    if (entry.path().filename() != "prepared.txt") entries.push_back(entry.path());
  entries.push_back(partial / "prepared.txt");
  for (const fs::path& from : entries) {
    const fs::path to = r.game / from.filename();
    fs::remove_all(to, ec);
    fs::rename(from, to, ec);
    if (ec)
      return Fail("Could not move " + Str(from.filename()) + " into " + Str(r.game) + ": " + ec.message());
  }
  fs::remove_all(partial, ec);
  Progress(1, exe + " built");
  return 0;
}

#ifndef _WIN32

// Starts the built game with this program's arguments, in this process.
int Play(const Release& r, char** argv) {
  std::error_code ec;
  for (const Variant* v : {&kRetail, &kDevkit}) {
    const fs::path program = r.game / v->exe;
    if (!fs::is_regular_file(program, ec)) continue;
    argv[0] = const_cast<char*>(program.c_str());
    execv(program.c_str(), argv);
    std::fprintf(stderr, "Could not start %s: %s\n", program.c_str(), std::strerror(errno));
    return 1;
  }
  std::fprintf(stderr,
               "The game isn't built yet. Build it from your disc first:\n"
               "  %s --prepare --game=<your disc image or game folder>\n",
               (r.dir / "spectralforce3").c_str());
  return kNotBuilt;
}

#else  // _WIN32

// Playing, a reason also goes to a message box: started from Explorer there is no console.
int ReportPlay(const std::string& text) {
  std::printf("%s\n", text.c_str());
  std::fflush(stdout);
  MessageBoxW(nullptr, Wide(text).c_str(), L"Spectral Force 3", MB_OK | MB_ICONERROR);
  return 1;
}

// The built game: in <data>/game, else next to this program (a build from source puts it there),
// started with this program's arguments and the release folder first in PATH, so it finds the
// release's DLLs (ReXGlue then loads its modules from beside rexbase*.dll).
int Play(const Release& r, const std::vector<std::string>& args) {
  std::error_code ec;
  std::optional<fs::path> game;
  for (const fs::path& folder : {r.game, r.dir})
    for (const Variant* v : {&kRetail, &kDevkit})
      if (!game && fs::is_regular_file(folder / ExeName(*v), ec)) game = folder / ExeName(*v);
  if (!game) {
    ReportPlay("The game isn't built yet. Build it from your disc first: spectralforce3.exe "
               "--prepare --game=<your disc image or game folder>");
    return kNotBuilt;
  }
  std::wstring path = r.dir.wstring();
  if (const DWORD n = GetEnvironmentVariableW(L"PATH", nullptr, 0)) {
    std::wstring old(n, L'\0');
    old.resize(GetEnvironmentVariableW(L"PATH", old.data(), n));
    path += L";" + old;
  }
  SetEnvironmentVariableW(L"PATH", path.c_str());
  std::wstring command = rex::platform::detail::BuildCommandLine(game->wstring(), args);
  STARTUPINFOW startup{sizeof(startup)};
  PROCESS_INFORMATION process{};
  if (!CreateProcessW(game->c_str(), command.data(), nullptr, nullptr, TRUE, 0, nullptr,
                      game->parent_path().c_str(), &startup, &process)) {
    return ReportPlay("Could not start " + Str(*game) + " (error " + std::to_string(GetLastError()) + ").");
  }
  CloseHandle(process.hThread);
  WaitForSingleObject(process.hProcess, INFINITE);
  DWORD code = 1;
  GetExitCodeProcess(process.hProcess, &code);
  CloseHandle(process.hProcess);
  return static_cast<int>(code);
}

#endif  // _WIN32

}  // namespace

#ifndef _WIN32
int main(int argc, char** argv) {
  // The kit's build_game.sh: the short functions' translator (tools/leafgen).
  if (argc > 1 && std::string_view(argv[1]) == "--leafgen") return sf3::leafgen::Main(argc - 1, argv + 1);
  std::error_code ec;
  Release r;
  r.dir = fs::read_symlink("/proc/self/exe", ec).parent_path();
  r.tools = r.dir / "tools";
  r.kit = r.tools / "build";
  const char* data = std::getenv("RECOMPLAUNCHER_DATA");
  r.game = (data && *data ? fs::path(data) : r.dir) / "game";

  bool prepare = false;
  fs::path game_copy;
  for (int i = 1; i < argc; ++i) {
    const std::string_view a = argv[i];
    if (a == "--prepare") prepare = true;
    else if (a.starts_with("--game=")) game_copy = std::string(a.substr(7));
    else if (a == "--game" && i + 1 < argc) game_copy = argv[++i];
  }
  if (!prepare) return Play(r, argv);
  return Prepare(r, game_copy);
}
#else
int main() {
  Release r;
  r.dir = rex::platform::GetExecutableFolder();
  r.tools = r.dir / "tools";
  r.kit = r.tools / "build";
  const wchar_t* data = _wgetenv(L"RECOMPLAUNCHER_DATA");
  r.game = (data && *data ? fs::path(data) : r.dir) / "game";

  int argc = 0;
  wchar_t** wargv = CommandLineToArgvW(GetCommandLineW(), &argc);
  std::vector<std::string> args;
  bool prepare = false;
  fs::path game_copy;
  for (int i = 1; i < argc; ++i) {
    const std::wstring_view a = wargv[i];
    args.push_back(Utf8(a));
    if (a == L"--prepare") prepare = true;
    else if (a.starts_with(L"--game=")) game_copy = fs::path(a.substr(7));
    else if (a == L"--game" && i + 1 < argc) game_copy = fs::path(wargv[i + 1]);
  }
  LocalFree(wargv);
  if (!prepare) return Play(r, args);

  // The kit's programs find the release's DLLs (rexglue*.exe: rexbase*.dll and its modules) in
  // the release folder; a child that fails shows no error dialog.
  std::wstring path = r.dir.wstring();
  if (const DWORD n = GetEnvironmentVariableW(L"PATH", nullptr, 0)) {
    std::wstring old(n, L'\0');
    old.resize(GetEnvironmentVariableW(L"PATH", old.data(), n));
    path += L";" + old;
  }
  SetEnvironmentVariableW(L"PATH", path.c_str());
  SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
  return Prepare(r, game_copy);
}
#endif
