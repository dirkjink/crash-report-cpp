#include <libcrash_report/private/platform.hpp>

#include <libcrash_report/private/platform_config.hpp>
#include <libcrash_report/private/report.hpp>

#include <array>
#include <atomic>
#include <chrono>
#include <csignal>
#include <cstddef>
#include <cstdlib>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <thread>

#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

namespace crash_report_test {
// Named in the stack trace, so with external linkage and never inlined.
// NOLINTBEGIN(misc-use-internal-linkage)
[[gnu::noinline]] void crash_here() {
  static_cast<void>(raise(SIGSEGV));
  // Not reached. Keeps the call above from replacing this stack frame.
  _exit(EXIT_SUCCESS);
}

// The recursion makes the stack deeper than a log shows.
// NOLINTNEXTLINE(misc-no-recursion)
[[gnu::noinline]] std::size_t crash_at_depth(std::size_t depth) {
  // volatile: the compiler must not make this a loop.
  const volatile std::size_t local = depth;
  // Through a pointer: seeing that crash_here() never returns, GCC would warn
  // about a recursion without end.
  void (*const volatile crash)() = crash_here;
  if (local == 0) {
    crash();
    return 0;
  }
  return crash_at_depth(local - 1) + local;
}

#if !LIBCRASH_REPORT_IS(OS_MACOS)
// The recursion without end is the crash.
// NOLINTNEXTLINE(misc-no-recursion)
[[gnu::noinline]] std::size_t overflow_stack(std::size_t depth) {
  // volatile: the compiler must neither see the end nor make this a loop.
  const volatile std::size_t local = depth;
  if (local == std::numeric_limits<std::size_t>::max()) {
    return 0;
  }
  return overflow_stack(local + 1) + local;
}

// Clang's -fsanitize=function reads the memory before the function, and so
// would crash here instead of at the address 0.
#  if LIBCRASH_REPORT_IS(COMPILER_CLANG)
[[clang::no_sanitize("function")]]
#  endif
[[gnu::noinline]] void
call_null() {
  // volatile: the compiler must not see the null pointer.
  void (*const volatile function)() = nullptr;
  // The analyzer is right: this is the crash.
  // NOLINTNEXTLINE(clang-analyzer-core.CallAndMessage)
  function();
}
#endif
// NOLINTEND(misc-use-internal-linkage)
}  // namespace crash_report_test

namespace {
// Called in the crashed child: standard output is the pipe to the test.
void print_crash(const crash_report::details::Crash& crash) {
  std::string text = crash.reason + '\n';
  for (const std::string& frame : crash.frames) {
    text.append(frame).append("\n");
  }
  if (write(STDOUT_FILENO, text.data(), text.size()) < 0) {
    _exit(EXIT_SUCCESS);
  }
}

void print_and_abort(const crash_report::details::Crash& crash) {
  print_crash(crash);
  std::abort();
}

void print_and_throw(const crash_report::details::Crash& crash) {
  print_crash(crash);
  throw std::runtime_error("the callback failed");
}

#if !LIBCRASH_REPORT_IS(OS_MACOS)
void print_and_install_again(const crash_report::details::Crash& crash) {
  print_crash(crash);
  try {
    crash_report::details::install_crash_handler(print_crash);
  } catch (const std::system_error&) {
    print_crash({.reason = "std::system_error", .frames = {}});
  }
}
#endif

// Set by the handler of the first crash; the second thread then crashes too.
// NOLINTNEXTLINE(cppcoreguidelines-avoid-non-const-global-variables)
std::atomic<bool> handler_runs = false;

void print_after_second_crash(const crash_report::details::Crash& crash) {
  handler_runs = true;
  // Time for the second thread to crash while this handler still runs. On a
  // machine too slow for that, the test passes without testing it.
  constexpr std::chrono::milliseconds pause(200);
  std::this_thread::sleep_for(pause);
  print_crash(crash);
}

void crash_in_two_threads() {
  std::thread second([] {
    while (!handler_runs) {
      std::this_thread::yield();
    }
    static_cast<void>(raise(SIGFPE));
  });
  crash_report_test::crash_here();
  second.join();
}

std::size_t count(std::string_view text, std::string_view part) {
  std::size_t found = 0;
  for (std::size_t at = text.find(part); at != std::string_view::npos;
       at = text.find(part, at + part.size())) {
    ++found;
  }
  return found;
}

struct Result {
  int exit_code = -1;
  std::string output;
};

// Runs crash in a child process with the crash handler installed.
Result crash_in_child(
    void (*crash)(),
    crash_report::details::CrashHandler handler = print_crash) {
  std::array<int, 2> ends{};
  if (pipe(ends.data()) != 0) {
    return {};
  }
  const auto [read_end, write_end] = ends;
  const pid_t child = fork();
  if (child == 0) {
    dup2(write_end, STDOUT_FILENO);
    close(read_end);
    close(write_end);
    crash_report::details::install_crash_handler(handler);
    crash();
    _exit(EXIT_SUCCESS);
  }
  close(write_end);
  Result result;
  constexpr std::size_t chunk = 512;
  std::array<char, chunk> buffer{};
  ssize_t size = 0;
  while ((size = read(read_end, buffer.data(), buffer.size())) > 0) {
    result.output.append(buffer.data(), static_cast<std::size_t>(size));
  }
  close(read_end);
  int status = 0;
  // glibc has the macros in <stdlib.h> as well, which hides <sys/wait.h>.
  // NOLINTBEGIN(misc-include-cleaner)
  if (child > 0 && waitpid(child, &status, 0) == child && WIFEXITED(status)) {
    result.exit_code = WEXITSTATUS(status);
  }
  // NOLINTEND(misc-include-cleaner)
  return result;
}
}  // namespace

int main() {
  // What is tested: the posix implementation of the internal platform layer:
  //   its name, and the crash handler, each time in a child process: after
  //   SIGSEGV, on a deep stack, after a stack overflow and after a call of a
  //   null pointer (both not on macOS), with a callback that aborts, throws or
  //   installs the handler again (the last not on macOS), and with a second
  //   thread that crashes while the handler runs.
  // Success criteria: platform_name() is "posix"; each child exits with 1
  //   and reports SIGSEGV; the trace of the first names the function that
  //   crashed; that of the second has 64 frames, first the function that
  //   crashed, last the recursive one; that of the overflow has the recursive
  //   one among its first five frames; that of the null pointer starts with
  //   the address 0; installing again throws std::system_error, as the stack
  //   of the handler is in use; the others report one crash, the first.
  // Why it matters: the function names are what the library is for; a deep
  //   stack must not take the handler longer than its 60 seconds, and
  //   without a stack of its own the handler would crash itself after a
  //   stack overflow, leaving no log. A second crash must neither start the
  //   handler again without end nor stop it before the log is written.
  if (crash_report::details::platform_name() != "posix") {
    return 1;
  }
  const Result fault = crash_in_child(crash_report_test::crash_here);
  if (fault.exit_code != EXIT_FAILURE ||
      !fault.output.starts_with("Caught SIGSEGV: ") ||
      fault.output.find("crash_report_test::crash_here") == std::string::npos) {
    return 2;
  }
  const Result deep = crash_in_child([] {
    constexpr std::size_t depth = 100;
    static_cast<void>(crash_report_test::crash_at_depth(depth));
  });
  const std::size_t last = deep.output.find("\n[63] ");
  if (deep.exit_code != EXIT_FAILURE || last == std::string::npos ||
      count(deep.output, "\n[") != 64) {
    return 7;
  }
  if (deep.output.find("crash_report_test::crash_here") >
          deep.output.find("crash_report_test::crash_at_depth") ||
      deep.output.find("crash_report_test::crash_at_depth", last) ==
          std::string::npos) {
    return 8;
  }
#if !LIBCRASH_REPORT_IS(OS_MACOS)
  // The handler has no stack of its own on macOS (platform.cpp).
  const Result overflow = crash_in_child(
      [] { static_cast<void>(crash_report_test::overflow_stack(0)); });
  if (overflow.exit_code != EXIT_FAILURE ||
      !overflow.output.starts_with("Caught SIGSEGV: ")) {
    return 3;
  }
  // Not the first frame alone: the function that hits the end of the stack
  // may be one that the recursion calls, such as one of AddressSanitizer.
  const std::string top =
      overflow.output.substr(0, overflow.output.find("[5] "));
  if (top.find("crash_report_test::overflow_stack") == std::string::npos) {
    return 4;
  }
  const Result null_call = crash_in_child(crash_report_test::call_null);
  if (null_call.exit_code != EXIT_FAILURE ||
      !null_call.output.starts_with("Caught SIGSEGV: ") ||
      null_call.output.find("\n[0] 0x0000000000000000 ??\n") ==
          std::string::npos) {
    return 9;
  }
  const Result again =
      crash_in_child(crash_report_test::crash_here, print_and_install_again);
  if (again.exit_code != EXIT_FAILURE ||
      !again.output.ends_with("\nstd::system_error\n")) {
    return 10;
  }
#endif
  for (const auto handler : {print_and_abort, print_and_throw}) {
    const Result failed =
        crash_in_child(crash_report_test::crash_here, handler);
    if (failed.exit_code != EXIT_FAILURE ||
        count(failed.output, "Caught ") != 1) {
      return 5;
    }
  }
  const Result threads =
      crash_in_child(crash_in_two_threads, print_after_second_crash);
  if (threads.exit_code != EXIT_FAILURE ||
      !threads.output.starts_with("Caught SIGSEGV: ") ||
      count(threads.output, "Caught ") != 1) {
    return 6;
  }
  return 0;
}
