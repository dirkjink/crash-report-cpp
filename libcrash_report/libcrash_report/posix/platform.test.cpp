#include <libcrash_report/private/platform.hpp>

#include <libcrash_report/private/report.hpp>

#include <array>
#include <csignal>
#include <cstddef>
#include <cstdlib>
#include <limits>
#include <string>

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

struct Result {
  int exit_code = -1;
  std::string output;
};

// Runs crash in a child process with the crash handler installed.
Result crash_in_child(void (*crash)()) {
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
    crash_report::details::install_crash_handler(print_crash);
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
  //   its name, and the crash handler after SIGSEGV and after a stack
  //   overflow, each in a child process.
  // Success criteria: platform_name() is "posix"; each child exits with 1
  //   and reports SIGSEGV; the trace of the first names the function that
  //   crashed, that of the second the recursive one among its first five
  //   frames.
  // Why it matters: the function names are what the library is for, and
  //   without a stack of its own the handler would crash itself after a
  //   stack overflow, leaving no log.
  if (crash_report::details::platform_name() != "posix") {
    return 1;
  }
  const Result fault = crash_in_child(crash_report_test::crash_here);
  if (fault.exit_code != EXIT_FAILURE ||
      !fault.output.starts_with("Caught SIGSEGV: ") ||
      fault.output.find("crash_report_test::crash_here") == std::string::npos) {
    return 2;
  }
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
  return 0;
}
