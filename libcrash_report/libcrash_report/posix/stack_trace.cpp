#include <libcrash_report/private/stack_trace.hpp>

#include <libcrash_report/private/platform_config.hpp>
#include <libcrash_report/private/symbols.hpp>

#include <array>
#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <format>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

#include <dlfcn.h>
#include <fcntl.h>
// sigset_t and its functions are POSIX: <csignal> does not promise them.
#include <signal.h>  // NOLINT(modernize-deprecated-headers)
#include <spawn.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <unwind.h>
#if LIBCRASH_REPORT_IS(OS_MACOS)
#  include <crt_externs.h>
#else
#  include <link.h>
#endif

namespace crash_report::details {
namespace {
constexpr std::size_t max_frames = 64;

struct Trace {
  std::vector<StackFrame> frames;
  bool found_interrupted = false;
};

_Unwind_Reason_Code add_frame(_Unwind_Context* context, void* argument) {
  Trace& trace = *static_cast<Trace*>(argument);
  // Set for a frame that a signal interrupted. The frames before the first
  // one belong to the signal handler, not to the crash.
  int interrupted = 0;
  const std::uintptr_t address = _Unwind_GetIPInfo(context, &interrupted);
  if (interrupted != 0 && !trace.found_interrupted) {
    trace.frames.clear();
    trace.found_interrupted = true;
  }
  // The outermost frame may have no address: nothing called it.
  if (address == 0 && interrupted == 0) {
    return _URC_END_OF_STACK;
  }
  if (trace.frames.size() == max_frames) {
    return _URC_END_OF_STACK;
  }
  trace.frames.push_back({.address = address, .interrupted = interrupted != 0});
  return _URC_NO_REASON;
}

// The environment of the program, but with messages in English: addr2line
// translates the "at" between function and file, which clean_location() reads.
std::vector<char*> tool_environment(std::string& locale) {
#if LIBCRASH_REPORT_IS(OS_MACOS)
  char* const* variable = *_NSGetEnviron();
#else
  char* const* variable = environ;
#endif
  std::vector<char*> result;
  // An array that ends with a null pointer; its size is not known.
  // NOLINTNEXTLINE(cppcoreguidelines-pro-bounds-pointer-arithmetic)
  for (; variable != nullptr && *variable != nullptr; ++variable) {
    if (!std::string_view(*variable).starts_with("LC_ALL=")) {
      result.push_back(*variable);
    }
  }
  result.push_back(locale.data());
  result.push_back(nullptr);
  return result;
}

class SpawnActions {
 public:
  SpawnActions() : valid_(posix_spawn_file_actions_init(&actions_) == 0) {}
  ~SpawnActions() {
    if (valid_) {
      posix_spawn_file_actions_destroy(&actions_);
    }
  }
  SpawnActions(const SpawnActions&) = delete;
  SpawnActions& operator=(const SpawnActions&) = delete;
  SpawnActions(SpawnActions&&) = delete;
  SpawnActions& operator=(SpawnActions&&) = delete;

  // Standard output to the write end of the pipe, errors discarded.
  bool redirect(int read_end, int write_end) {
    return valid_ &&
           posix_spawn_file_actions_adddup2(&actions_, write_end,
                                            STDOUT_FILENO) == 0 &&
           posix_spawn_file_actions_addopen(&actions_, STDERR_FILENO,
                                            "/dev/null", O_WRONLY, 0) == 0 &&
           posix_spawn_file_actions_addclose(&actions_, read_end) == 0 &&
           posix_spawn_file_actions_addclose(&actions_, write_end) == 0;
  }
  [[nodiscard]] const posix_spawn_file_actions_t* get() const {
    return &actions_;
  }

 private:
  posix_spawn_file_actions_t actions_{};
  bool valid_;
};

class SpawnAttributes {
 public:
  SpawnAttributes() : valid_(posix_spawnattr_init(&attributes_) == 0) {}
  ~SpawnAttributes() {
    if (valid_) {
      posix_spawnattr_destroy(&attributes_);
    }
  }
  SpawnAttributes(const SpawnAttributes&) = delete;
  SpawnAttributes& operator=(const SpawnAttributes&) = delete;
  SpawnAttributes(SpawnAttributes&&) = delete;
  SpawnAttributes& operator=(SpawnAttributes&&) = delete;

  // The signal handler runs with signals blocked, which a child inherits.
  bool unblock_signals() {
    // <signal.h> declares it; glibc defines it in a header of its own.
    // NOLINTNEXTLINE(misc-include-cleaner)
    sigset_t none;
    sigemptyset(&none);
    return valid_ && posix_spawnattr_setsigmask(&attributes_, &none) == 0 &&
           posix_spawnattr_setflags(&attributes_, POSIX_SPAWN_SETSIGMASK) == 0;
  }
  [[nodiscard]] const posix_spawnattr_t* get() const { return &attributes_; }

 private:
  posix_spawnattr_t attributes_{};
  bool valid_;
};

std::string read_all(int file) {
  constexpr std::size_t chunk = 512;
  std::array<char, chunk> buffer{};
  std::string output;
  while (true) {
    const ssize_t size = read(file, buffer.data(), buffer.size());
    if (size > 0) {
      output.append(buffer.data(), static_cast<std::size_t>(size));
    } else if (size == 0 || errno != EINTR) {
      return output;
    }
  }
}

// The standard output of a program, looked up in the PATH if its name has no
// '/'; nothing if it cannot be run.
std::optional<std::string> run(std::vector<std::string> command) {
  std::array<int, 2> ends{};
  if (pipe(ends.data()) != 0) {
    return std::nullopt;
  }
  const auto [read_end, write_end] = ends;
  std::vector<char*> arguments;
  arguments.reserve(command.size() + 1);
  for (std::string& argument : command) {
    arguments.push_back(argument.data());
  }
  arguments.push_back(nullptr);

  std::string locale = "LC_ALL=C";
  const std::vector<char*> variables = tool_environment(locale);
  SpawnActions actions;
  SpawnAttributes attributes;
  pid_t child = 0;
  const bool started =
      actions.redirect(read_end, write_end) && attributes.unblock_signals() &&
      posix_spawnp(&child, arguments.front(), actions.get(), attributes.get(),
                   arguments.data(), variables.data()) == 0;
  close(write_end);
  std::optional<std::string> output;
  if (started) {
    output = read_all(read_end);
    // The exit code does not matter: without output there is no location.
    while (waitpid(child, nullptr, 0) == -1 && errno == EINTR) {
    }
  }
  close(read_end);
  return output;
}

#if LIBCRASH_REPORT_IS(OS_MACOS)
std::optional<std::string> run_symbol_tool(const Dl_info& module,
                                           const void* address) {
  return run({"atos", "-o", module.dli_fname, "-l",
              std::format("{}", static_cast<const void*>(module.dli_fbase)),
              std::format("{}", address)});
}
#else
std::filesystem::path executable() {
  std::error_code error;
  return std::filesystem::read_symlink("/proc/self/exe", error);
}

// addr2line next to the program, in tools/, so that a program can ship it;
// otherwise the one in the PATH.
std::string addr2line(const std::filesystem::path& program) {
  const std::filesystem::path shipped =
      program.parent_path() / "tools" / "addr2line";
  std::error_code error;
  return std::filesystem::exists(shipped, error) ? shipped.string()
                                                 : "addr2line";
}

std::optional<std::string> run_symbol_tool(const Dl_info& module,
                                           const void* address) {
  // The file counts addresses from the load address on, except for a program
  // that is not position-independent: there, l_addr is 0.
  Dl_info unused{};
  void* extra = nullptr;
  if (dladdr1(address, &unused, &extra, RTLD_DL_LINKMAP) == 0 ||
      extra == nullptr) {
    return std::nullopt;
  }
  const link_map& map = *static_cast<const link_map*>(extra);
  const std::filesystem::path program = executable();
  // The name of the program itself is empty, or argv[0] in dli_fname, which
  // need not be a path.
  const std::string_view name = map.l_name;
  // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast)
  const auto offset = reinterpret_cast<std::uintptr_t>(address) - map.l_addr;
  return run({addr2line(program), "-f", "-p", "-s", "-e",
              name.empty() ? program.string() : module.dli_fname,
              std::format("{:#x}", offset)});
}
#endif

std::string locate(std::uintptr_t address) {
  // dladdr() asks for a pointer, the unwinder gives a number.
  // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast,performance-no-int-to-ptr)
  const void* const pointer = reinterpret_cast<const void*>(address);
  Dl_info module{};
  if (dladdr(pointer, &module) == 0 || module.dli_fname == nullptr) {
    return "??";
  }
  if (const auto output = run_symbol_tool(module, pointer)) {
    if (const std::string_view location = clean_location(*output);
        !location.empty()) {
      return demangle(location);
    }
  }
  const std::string file =
      std::filesystem::path(module.dli_fname).filename().string();
  if (module.dli_sname != nullptr) {
    return std::format("{} ({})", demangle(module.dli_sname), file);
  }
  // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast)
  const auto base = reinterpret_cast<std::uintptr_t>(module.dli_fbase);
  return std::format("?? ({}+{:#x})", file, address - base);
}
}  // namespace

std::vector<StackFrame> capture_stack() {
  Trace trace;
  trace.frames.reserve(max_frames);
  _Unwind_Backtrace(add_frame, &trace);
  return trace.frames;
}

std::string describe_frame(std::size_t number, const StackFrame& frame) {
  // A return address may already belong to the next line, or to the next
  // function after a call that does not return: the call is before it.
  const std::uintptr_t instruction =
      frame.interrupted ? frame.address : frame.address - 1;
  return std::format("[{}] {:#018x} {}", number, frame.address,
                     locate(instruction));
}
}  // namespace crash_report::details
