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
// one the game mounts it with. tools/build holds this project's sources, ReXGlue's SDK (its code
// generator, headers and libraries), FFmpeg, clang, CMake and Ninja (tools/release, run by the
// release's GitHub build), and the program is built from the disc's default.xex with CMake as any
// build of this project is: the code generator, the short functions (tools/leafgen), our code. For
// the retail disc the effect files and the decoded executable then go through XenosRecomp's
// translator and DXC (tools/, as cmake/sf3_shaders.cmake does).
//
// The game goes to <data>/game: <data> is RECOMPLAUNCHER_DATA under RecompLauncher, else this
// program's folder (from an AppImage, ~/.local/share/sf3-recomp). It is built in
// <data>/game.partial, and each file is moved in when all of it is built, so a run that was
// stopped never leaves half a game; a leftover .partial is removed at the start. Files the game
// itself wrote there (sf3.toml, logs/) stay. prepared.txt says a build finished
// (recomplauncher.json's "done") and of which release; when the game there is already this
// release's, it prints "progress 1 Already built". Lines "progress <0..1> <text>" report progress,
// "wrong-input game <reason>" a copy that is not the game.
//
// The game finds the release's libraries in the release folder: on Linux this program puts it in
// LD_LIBRARY_PATH when it starts the game, on Windows first in PATH (ReXGlue loads its modules
// from the folder of rexbase*.dll). Windows has no exec, so playing starts the game as a child
// process and returns its exit code.

#include <rex/filesystem/file.h>
#include <rex/filesystem/file_system.h>
#include <rex/filesystem/file_system_factory.h>
#include <rex/filesystem/xex.h>
#include <rex/logging/logger.h>
#include <rex/module.h>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shellapi.h>
#include <rex/platform/file.h>
#include <rex/platform/process.h>
#else
#include <dlfcn.h>
#include <sys/wait.h>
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

#ifndef SF3_VERSION
#define SF3_VERSION "dev"  // CMake sets the release's (SF3_VERSION)
#endif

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

// What a release's folder holds for building.
struct Release {
  fs::path dir;    // this program's folder: the libraries, tools/
  fs::path tools;  // tools/: the shader tools
  fs::path kit;    // tools/build: what the program is built with
  fs::path game;   // <data>/game
};

// ---- platform parts ----------------------------------------------------------------------------
// Jobs()                       compiles at once
// RunLines(...)                a program, each line of its output to a function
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

// Compiles at once: the processors, but no more than the memory holds (a generated file takes up
// to about 2 GB to compile).
int Jobs() {
  const long cpus = sysconf(_SC_NPROCESSORS_ONLN);
  const long long memory = static_cast<long long>(sysconf(_SC_PHYS_PAGES)) * sysconf(_SC_PAGESIZE);
  const long long by_memory = memory / (2LL << 30);
  return static_cast<int>(std::max(1LL, std::min<long long>(cpus > 0 ? cpus : 2, by_memory)));
}

// Runs exe with args in cwd, its output and errors line by line to line; its exit code, or -1.
int RunLines(const fs::path& exe, const std::vector<std::string>& args, const fs::path& cwd,
             const std::function<void(const std::string&)>& line) {
  std::string cmd = "cd " + Quote(cwd) + " && " + Quote(exe);
  for (const std::string& a : args) cmd += " " + Quote(a);
  cmd += " 2>&1";
  FILE* pipe = popen(cmd.c_str(), "r");
  if (!pipe) return -1;
  std::string text;
  for (int c; (c = std::fgetc(pipe)) != EOF;) {
    if (c == '\n') {
      line(text);
      text.clear();
    } else if (c != '\r') {
      text += char(c);
    }
  }
  if (!text.empty()) line(text);
  const int status = pclose(pipe);
  return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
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
  if (std::getenv("APPIMAGE")) return {};  // the release folder moves at every start: LD_LIBRARY_PATH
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

// Runs exe with args in cwd, its output and errors line by line to line; its exit code, or -1.
int RunLines(const fs::path& exe, const std::vector<std::string>& args, const fs::path& cwd,
             const std::function<void(const std::string&)>& line) {
  SECURITY_ATTRIBUTES sa{sizeof(sa), nullptr, TRUE};
  HANDLE read = nullptr, write = nullptr;
  if (!CreatePipe(&read, &write, &sa, 0)) return -1;
  SetHandleInformation(read, HANDLE_FLAG_INHERIT, 0);
  static HANDLE in = Inheritable(STD_INPUT_HANDLE);
  HANDLE handles[] = {in, write};
  SIZE_T size = 0;
  InitializeProcThreadAttributeList(nullptr, 1, 0, &size);
  std::vector<char> buffer(size);
  auto* attributes = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(buffer.data());
  const bool have_list = InitializeProcThreadAttributeList(attributes, 1, 0, &size) &&
                         UpdateProcThreadAttribute(attributes, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST,
                                                   handles, sizeof(handles), nullptr, nullptr);
  STARTUPINFOEXW startup{};
  startup.StartupInfo.cb = sizeof(startup);
  startup.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
  startup.StartupInfo.hStdInput = in;
  startup.StartupInfo.hStdOutput = write;
  startup.StartupInfo.hStdError = write;
  if (have_list) startup.lpAttributeList = attributes;
  std::wstring command = rex::platform::detail::BuildCommandLine(exe.wstring(), args);
  PROCESS_INFORMATION process{};
  const DWORD flags = CREATE_NO_WINDOW | CREATE_SUSPENDED | (have_list ? EXTENDED_STARTUPINFO_PRESENT : 0);
  const BOOL started = CreateProcessW(exe.c_str(), command.data(), nullptr, nullptr, TRUE, flags, nullptr,
                                      cwd.empty() ? nullptr : cwd.c_str(), &startup.StartupInfo, &process);
  if (have_list) DeleteProcThreadAttributeList(attributes);
  CloseHandle(write);  // the child holds the only write end: the pipe ends when it ends
  if (!started) {
    CloseHandle(read);
    std::printf("Could not start %s (error %lu).\n", Str(exe).c_str(), GetLastError());
    return -1;
  }
  if (HANDLE job = ChildJob()) AssignProcessToJobObject(job, process.hProcess);
  ResumeThread(process.hThread);
  CloseHandle(process.hThread);
  std::string text;
  char chunk[4096];
  DWORD got = 0;
  while (ReadFile(read, chunk, sizeof(chunk), &got, nullptr) && got) {
    for (DWORD i = 0; i < got; ++i) {
      if (chunk[i] == '\n') {
        line(text);
        text.clear();
      } else if (chunk[i] != '\r') {
        text += chunk[i];
      }
    }
  }
  if (!text.empty()) line(text);
  CloseHandle(read);
  WaitForSingleObject(process.hProcess, INFINITE);
  DWORD code = 1;
  GetExitCodeProcess(process.hProcess, &code);
  CloseHandle(process.hProcess);
  return int(code);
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

// What prepared.txt says of a finished build: the variant and the release that built it.
std::string Prepared(const Variant& v) { return std::string(v.name) + "\n" + SF3_VERSION + "\n"; }

// True when game holds this release's build of the variant, shaders included.
bool AlreadyBuilt(const Variant& v, const fs::path& game) {
  std::error_code ec;
  return ReadText(game / "prepared.txt") == Prepared(v) && fs::is_regular_file(game / ExeName(v), ec) &&
         (!v.shaders || fs::is_regular_file(game / "shaders" / "index.tsv", ec));
}

// The value of a line key = "value" in a TOML file (the manifests' file_path), or "".
std::string TomlValue(const std::string& text, std::string_view key) {
  size_t at = 0;
  while (at < text.size()) {
    size_t end = text.find('\n', at);
    if (end == std::string::npos) end = text.size();
    std::string_view line(text.data() + at, end - at);
    at = end + 1;
    while (!line.empty() && (line.front() == ' ' || line.front() == '\t')) line.remove_prefix(1);
    if (!line.starts_with(key)) continue;
    line.remove_prefix(key.size());
    while (!line.empty() && line.front() == ' ') line.remove_prefix(1);
    if (line.empty() || line.front() != '=') continue;
    const size_t open = line.find('"'), close = line.rfind('"');
    if (open != std::string_view::npos && close > open) return std::string(line.substr(open + 1, close - open - 1));
  }
  return {};
}

// The program, built with CMake from the release's copy of this project (tools/build/source), as
// any build of it is: in work/s, the disc's default.xex where the manifest names it, built in
// work/b with tools/build/toolchain.cmake (the release's clang, ReXGlue SDK and FFmpeg). pe: the
// decoded executable, for the short functions (retail). Progress up to 0.92; the last lines of the
// build's output when it fails.
bool BuildProgram(const Release& r, const Variant& v, const fs::path& xex, const fs::path& pe,
                  const fs::path& out, const fs::path& work) {
  std::error_code ec;
  const std::string exe = ExeName(v);
  const fs::path src = work / "s", build = work / "b";
  std::vector<std::string> tail;  // the last lines of output, for a failure
  auto keep = [&](const std::string& line) {
    tail.push_back(line);
    if (tail.size() > 40) tail.erase(tail.begin());
  };
  auto failed = [&](const std::string& what) {
    for (const std::string& line : tail) std::printf("%s\n", line.c_str());
    std::printf("failed: %s\n", what.c_str());
    std::fflush(stdout);
    return false;
  };

  fs::create_directories(work, ec);
  fs::copy(r.kit / "source", src, fs::copy_options::recursive | fs::copy_options::copy_symlinks, ec);
  if (ec) return failed("copying the sources: " + ec.message());
  const std::string manifest = std::string(v.exe) + "_manifest.toml";
  const std::string xex_at = TomlValue(ReadText(src / manifest), "file_path");
  if (xex_at.empty()) return failed(manifest + " names no file_path");
  fs::create_directories((src / FromUtf8(xex_at)).parent_path(), ec);
  fs::copy_file(xex, src / FromUtf8(xex_at), fs::copy_options::overwrite_existing, ec);
  if (ec) return failed("copying default.xex: " + ec.message());

  const fs::path cmake = r.kit / "cmake" / "bin" / (std::string("cmake") + kExe);
  std::vector<std::string> configure = {
      "-S", Generic(src), "-B", Generic(build), "-G", "Ninja",
      "-DCMAKE_MAKE_PROGRAM=" + Generic(r.kit / "ninja" / (std::string("ninja") + kExe)),
      "-DCMAKE_TOOLCHAIN_FILE=" + Generic(r.kit / "toolchain.cmake"),
      "-DCMAKE_BUILD_TYPE=RelWithDebInfo", std::string("-DSF3_PROGRAMS=") + v.exe};
  if (!pe.empty()) configure.push_back("-DSF3_RETAIL_PE=" + Generic(pe));
  Progress(0.04, "Setting up the build of " + exe);
  if (RunLines(cmake, configure, work, keep) != 0) return failed("setting up the build (CMake)");

  Progress(0.06, "Generating the code of " + exe);
  tail.clear();
  int shown = -1;
  auto step = [&](const std::string& line) {
    // Ninja's "[done/total] what": the share done, in whole percents.
    size_t slash = line.find('/'), close = line.find(']');
    if (line.size() > 1 && line[0] == '[' && slash != std::string::npos && close != std::string::npos &&
        slash < close) {
      const double done = std::atof(line.c_str() + 1), total = std::atof(line.c_str() + slash + 1);
      if (total > 0) {
        const int percent = int(100 * done / total);
        if (percent != shown) {
          shown = percent;
          std::printf("progress %.2f Compiling %s (%d%%)\n", 0.08 + 0.84 * done / total, exe.c_str(), percent);
          std::fflush(stdout);
        }
      }
    }
    keep(line);
  };
  const std::vector<std::string> build_args = {"--build", Generic(build), "--target", v.exe, "--parallel",
                                               std::to_string(Jobs())};
  if (RunLines(cmake, build_args, work, step) != 0) return failed("building " + exe);

  // Ninja puts the program in the build folder (or a configuration's folder in it).
  fs::path built;
  for (const fs::path& at : {build / exe, build / "RelWithDebInfo" / exe})
    if (built.empty() && fs::is_regular_file(at, ec)) built = at;
  if (built.empty()) return failed("the build made no " + exe);
  fs::copy_file(built, out, fs::copy_options::overwrite_existing, ec);
  if (ec) return failed("copying " + exe + ": " + ec.message());
#ifdef _WIN32
  const fs::path pdb = fs::path(built).replace_extension(".pdb");
  if (fs::is_regular_file(pdb, ec))
    fs::copy_file(pdb, fs::path(out).replace_extension(".pdb"), fs::copy_options::overwrite_existing, ec);
#endif
  return true;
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

  if (!fs::is_regular_file(r.kit / "toolchain.cmake", ec))
    return Fail("No tools/ folder next to spectralforce3: this is not a release folder. A source "
                "build makes the game with CMake.");

  if (game_copy.empty()) {
    for (const Variant* v : {&kRetail, &kDevkit}) {
      if (AlreadyBuilt(*v, r.game)) {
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
                      "the retail disc, Spectral Force 3 [North America], AT-2003 (415407D3).");
  if (AlreadyBuilt(*variant, r.game)) {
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
  if (variant->shaders) {
    Progress(0.93, "Translating the game's shaders");
    if (!TranslateShaders(r, work / "fx", work / "hlsl", work / "retail.pe"))
      return Fail("Translating the shaders failed. Send the lines above with a bug report.");
    Progress(0.97, "Compiling the shaders");
    if (!CompileShaders(r, work / "hlsl", partial / "shaders"))
      return Fail("Compiling the shaders failed. Send the lines above with a bug report.");
    fs::remove_all(partial / "shaders.log", ec);
  }
  fs::remove_all(work, ec);

  Progress(0.99, "Putting it in place");
  fs::create_directories(r.game, ec);
  if (const std::string err = LinkLibraries(r, partial); !err.empty()) return Fail(err);
  std::ofstream(partial / "prepared.txt", std::ios::binary) << Prepared(*variant);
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
bool prepare_mode(int argc, char** argv) {
  for (int i = 1; i < argc; ++i)
    if (std::string_view(argv[i]) == "--prepare") return true;
  return false;
}

int main(int argc, char** argv) {
  std::error_code ec;
  Release r;
  r.dir = fs::read_symlink("/proc/self/exe", ec).parent_path();
  r.tools = r.dir / "tools";
  r.kit = r.tools / "build";
  const char* data = std::getenv("RECOMPLAUNCHER_DATA");
  const char* xdg = std::getenv("XDG_DATA_HOME");
  const char* home = std::getenv("HOME");
  if (data && *data) r.game = fs::path(data) / "game";
  else if (!std::getenv("APPIMAGE")) r.game = r.dir / "game";
  else if (xdg && *xdg) r.game = fs::path(xdg) / "sf3-recomp" / "game";  // an AppImage's folder can't be written
  else r.game = fs::path(home ? home : ".") / ".local" / "share" / "sf3-recomp" / "game";

  // The release's tools find their libraries (clang's, ReXGlue's) and the game the release's.
  std::string libs = (r.kit / "llvm" / "lib").string() + ":" + (r.kit / "sdk" / "lib").string();
  if (!prepare_mode(argc, argv)) libs = r.dir.string();
  if (const char* old = std::getenv("LD_LIBRARY_PATH"); old && *old) libs += std::string(":") + old;
  setenv("LD_LIBRARY_PATH", libs.c_str(), 1);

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
