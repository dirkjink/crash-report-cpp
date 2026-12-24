#include <libcrash_report/private/platform.hpp>

#include <libcrash_report/private/platform_config.hpp>
#include <libcrash_report/private/report.hpp>
#include <libcrash_report/private/signal_code.hpp>
#include <libcrash_report/private/stack_trace.hpp>
#include <libcrash_report/private/user_dirs.hpp>

#include <array>
#include <atomic>
#include <cerrno>
#include <cstddef>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>

#include <pthread.h>
// sigaction() and its types are POSIX: <csignal> does not promise them.
#include <signal.h>  // NOLINT(modernize-deprecated-headers)
#include <unistd.h>

static_assert(_POSIX_VERSION > 0,
              "libcrash_report/posix requires a POSIX system");

namespace crash_report::details {
namespace {
constexpr std::array handled_signals{SIGSEGV, SIGFPE,  SIGINT,
                                     SIGILL,  SIGTERM, SIGABRT};

// A signal handler gets no argument of ours: what it needs is global.
// <pthread.h> declares pthread_t; glibc defines it in a header of its own.
// NOLINTBEGIN(cppcoreguidelines-avoid-non-const-global-variables,misc-include-cleaner)
std::atomic<CrashHandler> crash_handler = nullptr;
std::atomic<bool> crashing = false;
std::atomic<pthread_t> crashing_thread{};
// NOLINTEND(cppcoreguidelines-avoid-non-const-global-variables,misc-include-cleaner)

// The first crash writes the log. One of another thread waits for the end of
// the program; one inside the handler itself ends it.
void enter_once() {
  if (!crashing.exchange(true)) {
    crashing_thread = pthread_self();
    return;
  }
  if (pthread_equal(crashing_thread.load(), pthread_self()) != 0) {
    _exit(EXIT_FAILURE);
  }
  while (true) {
    pause();
  }
}

// <signal.h> declares siginfo_t; glibc defines it in a header of its own.
// NOLINTNEXTLINE(misc-include-cleaner)
extern "C" [[noreturn]] void handle_signal(int signal, siginfo_t* info,
                                           void* /*context*/) {
  enter_once();
  // A crash inside malloc() leaves its lock held, and the handler would wait
  // for it forever: SIGALRM then ends the program without a log.
  constexpr unsigned int longest_seconds = 60;
  ::signal(SIGALRM, SIG_DFL);
  alarm(longest_seconds);
  try {
    Crash crash{.reason = describe_signal_code(signal, info->si_code),
                .frames = {}};
    for (const StackFrame& frame : capture_stack()) {
      crash.frames.push_back(describe_frame(crash.frames.size(), frame));
    }
    // The handler may wait for the user, who gets all the time.
    alarm(0);
    crash_handler.load()(crash);
  } catch (...) {
    // Out of memory at worst; the exit code is all that is left to say.
    _exit(EXIT_FAILURE);
  }
  _exit(EXIT_FAILURE);
}

// After a stack overflow, the handler needs a stack of its own.
void use_alternate_stack() {
  // SIGSTKSZ is too small for the handler, which reads debug
  // information and allocates.
  constexpr std::size_t stack_size = std::size_t{256} * 1024;
  // NOLINTNEXTLINE(cppcoreguidelines-avoid-non-const-global-variables)
  static std::array<std::byte, stack_size> stack;
  // As siginfo_t above.
  // NOLINTNEXTLINE(misc-include-cleaner)
  stack_t alternate{};
  alternate.ss_sp = stack.data();
  alternate.ss_size = stack.size();
  if (sigaltstack(&alternate, nullptr) != 0) {
    throw std::system_error(errno, std::generic_category(), "sigaltstack");
  }
}
}  // namespace

void install_crash_handler(CrashHandler handler) {
  crash_handler = handler;
  use_alternate_stack();

  struct sigaction action{};
  // sigaction holds both kinds of handler in a union.
  // NOLINTNEXTLINE(cppcoreguidelines-pro-type-union-access)
  action.sa_sigaction = handle_signal;
  // Nothing else interrupts the handler, except the time limit.
  sigfillset(&action.sa_mask);
  sigdelset(&action.sa_mask, SIGALRM);
#if LIBCRASH_REPORT_IS(OS_MACOS)
  // The unwinder of macOS does not get past an alternate stack; so a stack
  // overflow leaves no log there.
  action.sa_flags = SA_SIGINFO;
#else
  action.sa_flags = SA_SIGINFO | SA_ONSTACK;
#endif
  for (const int signal : handled_signals) {
    if (sigaction(signal, &action, nullptr) != 0) {
      throw std::system_error(errno, std::generic_category(), "sigaction");
    }
  }
}

std::filesystem::path desktop_directory() {
  const char* const home_variable = std::getenv("HOME");
  if (home_variable == nullptr || *home_variable == '\0') {
    throw std::runtime_error(
        "crash_report: HOME is not set, name a directory for the logs");
  }
  const std::filesystem::path home = home_variable;
#if !LIBCRASH_REPORT_IS(OS_MACOS)
  const char* const config = std::getenv("XDG_CONFIG_HOME");
  std::ifstream file((config != nullptr && *config != '\0'
                          ? std::filesystem::path(config)
                          : home / ".config") /
                     "user-dirs.dirs");
  const std::string content{std::istreambuf_iterator<char>(file), {}};
  if (const auto directory = parse_desktop_directory(content, home)) {
    return *directory;
  }
#endif
  return home / "Desktop";
}

std::string_view platform_name() { return "posix"; }
}  // namespace crash_report::details
