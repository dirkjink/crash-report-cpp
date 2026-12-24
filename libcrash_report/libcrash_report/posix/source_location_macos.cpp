#include <libcrash_report/private/source_location.hpp>
#include <libcrash_report/private/symbols.hpp>

#include <array>
#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <format>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <crt_externs.h>
#include <dlfcn.h>
#include <fcntl.h>
// sigset_t and its functions are POSIX: <csignal> does not promise them.
#include <signal.h>  // NOLINT(modernize-deprecated-headers)
#include <spawn.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

namespace crash_report::details {
namespace {
// The environment of the program, but with messages in English, which
// clean_location() reads.
std::vector<char*> tool_environment(std::string& locale) {
  char* const* variable = *_NSGetEnviron();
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
}  // namespace

// macOS keeps the debug information apart from the program, where atos finds
// it.
std::string find_source_location(std::uintptr_t address) {
  // dladdr() asks for a pointer, the unwinder gives a number.
  // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast,performance-no-int-to-ptr)
  const void* const pointer = reinterpret_cast<const void*>(address);
  Dl_info module{};
  if (dladdr(pointer, &module) == 0 || module.dli_fname == nullptr) {
    return {};
  }
  const auto output =
      run({"atos", "-o", module.dli_fname, "-l",
           std::format("{}", static_cast<const void*>(module.dli_fbase)),
           std::format("{}", pointer)});
  return output ? demangle(clean_location(*output)) : std::string();
}
}  // namespace crash_report::details
