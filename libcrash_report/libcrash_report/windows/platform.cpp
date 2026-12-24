#include <libcrash_report/private/platform.hpp>

#include <libcrash_report/private/platform_config.hpp>
#include <libcrash_report/private/report.hpp>
#include <libcrash_report/private/symbols.hpp>

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <format>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

// windows.h first: the others need its types.
// clang-format off
#include <windows.h>
#include <dbghelp.h>
#include <knownfolders.h>
#include <shlobj.h>
// clang-format on

// Not tested: no supported platform builds this directory (TOOL-2). It keeps
// the way the Qt version of this library worked with MinGW.
namespace crash_report::details {
namespace {
// An exception filter gets no argument of ours: what it needs is global.
// NOLINTNEXTLINE(cppcoreguidelines-avoid-non-const-global-variables)
std::atomic<CrashHandler> crash_handler = nullptr;

class Handle {
 public:
  explicit Handle(HANDLE handle) : handle_(handle) {}
  ~Handle() { reset(); }
  Handle(const Handle&) = delete;
  Handle& operator=(const Handle&) = delete;
  Handle(Handle&&) = delete;
  Handle& operator=(Handle&&) = delete;

  [[nodiscard]] HANDLE get() const { return handle_; }
  void reset() {
    if (handle_ != nullptr && handle_ != INVALID_HANDLE_VALUE) {
      CloseHandle(handle_);
    }
    handle_ = nullptr;
  }

 private:
  HANDLE handle_;
};

std::filesystem::path executable() {
  constexpr std::size_t longest_path = 32768;
  std::wstring path(longest_path, L'\0');
  path.resize(GetModuleFileNameW(nullptr, path.data(),
                                 static_cast<DWORD>(path.size())));
  return path;
}

// The standard output and errors of a program; nothing if it cannot be run.
std::optional<std::string> run(std::wstring command) {
  SECURITY_ATTRIBUTES inheritable{};
  inheritable.nLength = sizeof(inheritable);
  inheritable.bInheritHandle = TRUE;
  HANDLE read_handle = nullptr;
  HANDLE write_handle = nullptr;
  if (CreatePipe(&read_handle, &write_handle, &inheritable, 0) == 0) {
    return std::nullopt;
  }
  const Handle read_end(read_handle);
  Handle write_end(write_handle);
  SetHandleInformation(read_end.get(), HANDLE_FLAG_INHERIT, 0);

  STARTUPINFOW startup{};
  startup.cb = sizeof(startup);
  startup.dwFlags = STARTF_USESTDHANDLES;
  startup.hStdOutput = write_end.get();
  startup.hStdError = write_end.get();
  PROCESS_INFORMATION information{};
  if (CreateProcessW(nullptr, command.data(), nullptr, nullptr, TRUE,
                     CREATE_NO_WINDOW, nullptr, nullptr, &startup,
                     &information) == 0) {
    return std::nullopt;
  }
  const Handle process(information.hProcess);
  const Handle thread(information.hThread);
  // Only the child holds the write end now: reading ends with the child.
  write_end.reset();

  constexpr std::size_t chunk = 512;
  std::array<char, chunk> buffer{};
  std::string output;
  DWORD size = 0;
  while (ReadFile(read_end.get(), buffer.data(),
                  static_cast<DWORD>(buffer.size()), &size, nullptr) != 0 &&
         size > 0) {
    output.append(buffer.data(), size);
  }
  WaitForSingleObject(process.get(), INFINITE);
  return output;
}

// addr2line finds the address only if the program is loaded where it was
// linked to be, so it is linked without ASLR (README, "Windows").
std::string locate(std::uint64_t address) {
  const std::filesystem::path program = executable();
  const auto output = run(
      std::format(LR"("{}" -f -p -s -e "{}" {:#x})",
                  (program.parent_path() / "tools" / "addr2line.exe").wstring(),
                  program.wstring(), address));
  if (!output) {
    return "?? (cannot run tools/addr2line.exe)";
  }
  const std::string_view location = clean_location(*output);
  return location.empty() ? "??" : demangle(location);
}

std::string describe_frame(std::size_t number, std::uint64_t address) {
  return std::format("[{}] {:#018x} {}", number, address, locate(address));
}

struct StackStart {
  DWORD machine;
  STACKFRAME64 frame;
};

StackStart stack_start(const CONTEXT& context) {
  StackStart start{};
  start.frame.AddrPC.Mode = AddrModeFlat;
  start.frame.AddrStack.Mode = AddrModeFlat;
  start.frame.AddrFrame.Mode = AddrModeFlat;
#if LIBCRASH_REPORT_IS(ARCH_X86_64)
  start.machine = IMAGE_FILE_MACHINE_AMD64;
  start.frame.AddrPC.Offset = context.Rip;
  start.frame.AddrStack.Offset = context.Rsp;
  start.frame.AddrFrame.Offset = context.Rsp;
#elif LIBCRASH_REPORT_IS(ARCH_X86)
  start.machine = IMAGE_FILE_MACHINE_I386;
  start.frame.AddrPC.Offset = context.Eip;
  start.frame.AddrStack.Offset = context.Esp;
  start.frame.AddrFrame.Offset = context.Ebp;
#else
#  error "libcrash_report/windows: no stack frame layout for this architecture"
#endif
  return start;
}

std::vector<std::string> stack_trace(const CONTEXT& crashed) {
  const HANDLE process = GetCurrentProcess();
  SymInitialize(process, nullptr, TRUE);
  // StackWalk64() changes the context.
  CONTEXT context = crashed;
  StackStart start = stack_start(context);
  std::vector<std::string> frames;
  constexpr std::size_t max_frames = 64;
  while (frames.size() < max_frames &&
         StackWalk64(start.machine, process, GetCurrentThread(), &start.frame,
                     &context, nullptr, SymFunctionTableAccess64,
                     SymGetModuleBase64, nullptr) != 0) {
    frames.push_back(describe_frame(frames.size(), start.frame.AddrPC.Offset));
  }
  SymCleanup(process);
  return frames;
}

std::string describe_exception(DWORD code) {
  switch (code) {
    case EXCEPTION_ACCESS_VIOLATION:
      return "EXCEPTION_ACCESS_VIOLATION";
    case EXCEPTION_ARRAY_BOUNDS_EXCEEDED:
      return "EXCEPTION_ARRAY_BOUNDS_EXCEEDED";
    case EXCEPTION_BREAKPOINT:
      return "EXCEPTION_BREAKPOINT";
    case EXCEPTION_DATATYPE_MISALIGNMENT:
      return "EXCEPTION_DATATYPE_MISALIGNMENT";
    case EXCEPTION_FLT_DENORMAL_OPERAND:
      return "EXCEPTION_FLT_DENORMAL_OPERAND";
    case EXCEPTION_FLT_DIVIDE_BY_ZERO:
      return "EXCEPTION_FLT_DIVIDE_BY_ZERO";
    case EXCEPTION_FLT_INEXACT_RESULT:
      return "EXCEPTION_FLT_INEXACT_RESULT";
    case EXCEPTION_FLT_INVALID_OPERATION:
      return "EXCEPTION_FLT_INVALID_OPERATION";
    case EXCEPTION_FLT_OVERFLOW:
      return "EXCEPTION_FLT_OVERFLOW";
    case EXCEPTION_FLT_STACK_CHECK:
      return "EXCEPTION_FLT_STACK_CHECK";
    case EXCEPTION_FLT_UNDERFLOW:
      return "EXCEPTION_FLT_UNDERFLOW";
    case EXCEPTION_ILLEGAL_INSTRUCTION:
      return "EXCEPTION_ILLEGAL_INSTRUCTION";
    case EXCEPTION_IN_PAGE_ERROR:
      return "EXCEPTION_IN_PAGE_ERROR";
    case EXCEPTION_INT_DIVIDE_BY_ZERO:
      return "EXCEPTION_INT_DIVIDE_BY_ZERO";
    case EXCEPTION_INT_OVERFLOW:
      return "EXCEPTION_INT_OVERFLOW";
    case EXCEPTION_INVALID_DISPOSITION:
      return "EXCEPTION_INVALID_DISPOSITION";
    case EXCEPTION_NONCONTINUABLE_EXCEPTION:
      return "EXCEPTION_NONCONTINUABLE_EXCEPTION";
    case EXCEPTION_PRIV_INSTRUCTION:
      return "EXCEPTION_PRIV_INSTRUCTION";
    case EXCEPTION_SINGLE_STEP:
      return "EXCEPTION_SINGLE_STEP";
    case EXCEPTION_STACK_OVERFLOW:
      return "EXCEPTION_STACK_OVERFLOW";
    default:
      return "Unrecognized Exception";
  }
}

LONG WINAPI handle_exception(EXCEPTION_POINTERS* exception) {
  try {
    const DWORD code = exception->ExceptionRecord->ExceptionCode;
    const CONTEXT& context = *exception->ContextRecord;
    Crash crash{.reason = describe_exception(code), .frames = {}};
    if (code == EXCEPTION_STACK_OVERFLOW) {
      // Too little stack is left to walk it: only where it happened
      // (https://stackoverflow.com/a/38019482).
      crash.frames.push_back(
          describe_frame(0, stack_start(context).frame.AddrPC.Offset));
    } else {
      crash.frames = stack_trace(context);
    }
    crash_handler.load()(crash);
  } catch (...) {
    std::_Exit(EXIT_FAILURE);
  }
  std::_Exit(EXIT_FAILURE);
}
}  // namespace

void install_crash_handler(CrashHandler handler) {
  crash_handler = handler;
  SetUnhandledExceptionFilter(handle_exception);
}

std::filesystem::path desktop_directory() {
  PWSTR path = nullptr;
  const HRESULT result =
      SHGetKnownFolderPath(FOLDERID_Desktop, 0, nullptr, &path);
  std::filesystem::path directory;
  if (SUCCEEDED(result)) {
    directory = path;
  }
  CoTaskMemFree(path);
  if (directory.empty()) {
    throw std::runtime_error(
        "crash_report: no desktop directory, name a directory for the logs");
  }
  return directory;
}

std::string_view platform_name() { return "windows"; }
}  // namespace crash_report::details
