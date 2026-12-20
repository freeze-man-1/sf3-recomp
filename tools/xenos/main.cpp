// xenos_hlsl: finds Xbox 360 shader containers (0x102A11xx) in files, the way XenosRecomp does,
// and translates them to HLSL with XenosRecomp's ShaderRecompiler.
//   xenos_hlsl list <file>...                 one line per container: file, offset, size, stage,
//                                             and FNV-1a 64 of its bytes (the renderer's key)
//   xenos_hlsl one <file> <offset> <out.hlsl>  translate one (run per shader so a failure stays local)
#include "shader.h"
#include "shader_recompiler.h"
#include <fstream>
#include <iterator>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <shellapi.h>
#include <fcntl.h>
#include <io.h>
#endif

static std::vector<uint8_t> ReadAll(const std::filesystem::path& path) {
  std::ifstream f(path, std::ios::binary);
  return {std::istreambuf_iterator<char>(f), {}};
}

// XenosRecomp's shader_common.h: next to this program (a release's tools/, where sf3_prepare runs
// it), else in the XenosRecomp checkout it was built against.
static std::filesystem::path ProgramFolder(std::error_code& ec) {
#ifdef _WIN32
  wchar_t path[32768];
  const DWORD n = GetModuleFileNameW(nullptr, path, DWORD(std::size(path)));
  if (n == 0 || n >= std::size(path)) ec = std::make_error_code(std::errc::filename_too_long);
  return std::filesystem::path(path, path + n).parent_path();
#else
  return std::filesystem::read_symlink("/proc/self/exe", ec).parent_path();
#endif
}

static std::vector<uint8_t> CommonHeader() {
  std::error_code ec;
  const auto beside = ProgramFolder(ec) / "shader_common.h";
  if (!ec && std::filesystem::is_regular_file(beside, ec)) return ReadAll(beside);
  return ReadAll(XENOS_ROOT_DIR "/XenosRecomp/shader_common.h");
}

static std::string Common() {
  auto bytes = CommonHeader();
  std::string common(bytes.begin(), bytes.end());
  // SF3: vertex shaders scale their position (sf3.patch) so draws with the viewport transform
  // off, whose positions are render-target pixels, can be mapped to clip space by the renderer.
  const std::string after = "#define g_AlphaThreshold ";
  if (size_t at = common.find(after); at != std::string::npos) {
    at = common.find('\n', at) + 1;
    common.insert(at, "#define g_PositionScale            "
                      "vk::RawBufferLoad<float2>(g_PushConstants.SharedConstants + 280)\n");
  }
  return common;
}

static uint64_t Fnv1a(const uint8_t* p, size_t n) {
  uint64_t h = 0xCBF29CE484222325ull;
  for (size_t i = 0; i < n; ++i) h = (h ^ p[i]) * 0x100000001B3ull;
  return h;
}

// The arguments as paths: on Windows from the UTF-16 command line, so any folder name works.
static std::vector<std::filesystem::path> Arguments(int argc, char** argv) {
  std::vector<std::filesystem::path> args;
#ifdef _WIN32
  int n = 0;
  wchar_t** wide = CommandLineToArgvW(GetCommandLineW(), &n);
  for (int i = 0; i < n; ++i) args.emplace_back(wide[i]);
  LocalFree(wide);
#else
  for (int i = 0; i < argc; ++i) args.emplace_back(argv[i]);
#endif
  return args;
}

int main(int argc, char** argv) {
  const auto args = Arguments(argc, argv);
  argc = int(args.size());
#ifdef _WIN32
  _setmode(_fileno(stdout), _O_BINARY);  // "\n" line ends, as on Linux
  // A shader the translator can't handle stops it on an assert, which the build counts. On
  // Windows that must not open a dialog (abort's message box, Windows Error Reporting).
  _set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
  SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
#endif
  if (argc >= 3 && args[1] == "list") {
    for (int a = 2; a < argc; ++a) {
      auto data = ReadAll(args[a]);
      for (size_t i = 0; data.size() > sizeof(ShaderContainer) &&
                         i < data.size() - sizeof(ShaderContainer) - 1;) {
        auto* c = reinterpret_cast<const ShaderContainer*>(data.data() + i);
        size_t size = c->virtualSize + c->physicalSize;
        if ((c->flags & 0xFFFFFF00) == 0x102A1100 && size <= data.size() - i &&
            c->field1C == 0 && c->field20 == 0) {
          const auto name = args[a].u8string();
          fmt::println("{}\t{}\t{}\t{}\t{:016x}",
                       std::string_view(reinterpret_cast<const char*>(name.data()), name.size()),
                       i, size, (c->flags & 1) ? "vs" : "ps", Fnv1a(data.data() + i, size));
          i += size;
        } else {
          i += 4;
        }
      }
    }
    return 0;
  }
  if (argc == 5 && args[1] == "one") {
    auto data = ReadAll(args[2]);
    size_t offset = std::stoull(args[3].string());
    if (offset >= data.size()) return 2;
    ShaderRecompiler r;
    r.recompile(data.data() + offset, Common());
    std::ofstream(args[4], std::ios::binary) << r.out;
    return 0;
  }
  fmt::println(stderr, "usage: xenos_hlsl list <file>... | xenos_hlsl one <file> <offset> <out.hlsl>");
  return 1;
}
