#include <libcrash_report/libcrash_report.hpp>

#include <cstddef>
#include <cstdlib>
#include <filesystem>

#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

// The exception of a file system that fails ends the test, as it should.
// NOLINTNEXTLINE(bugprone-exception-escape)
int main() {
  // What is tested: a crash of a program that gives no callback, names a
  //   relative directory and changes its working directory afterwards.
  // Success criteria: the program exits with 1 and leaves exactly one log,
  //   below the directory it was in when it installed the handler.
  // Why it matters: the callback is optional, and calling a null pointer
  //   would be a second crash; a daemon changes to "/" after its start,
  //   where its logs would be lost.
  const std::filesystem::path root =
      std::filesystem::current_path() / "write_log.test-root";
  std::filesystem::remove_all(root);
  std::filesystem::create_directories(root / "elsewhere");
  const pid_t child = fork();
  if (child == 0) {
    std::filesystem::current_path(root);
    crash_report::set_signal_handler({.name = "demo", .version = "1.0.0"},
                                     "logs");
    std::filesystem::current_path(root / "elsewhere");
    std::abort();
  }
  int status = 0;
  // glibc has the macros in <stdlib.h> as well, which hides <sys/wait.h>.
  // NOLINTBEGIN(misc-include-cleaner)
  if (child < 0 || waitpid(child, &status, 0) != child || !WIFEXITED(status) ||
      WEXITSTATUS(status) != EXIT_FAILURE) {
    return 1;
  }
  // NOLINTEND(misc-include-cleaner)
  if (!std::filesystem::is_directory(root / "logs")) {
    return 2;
  }
  std::size_t logs = 0;
  for (const auto& entry : std::filesystem::directory_iterator(root / "logs")) {
    logs += entry.file_size() > 0 ? 1U : 0U;
  }
  if (logs != 1 || !std::filesystem::is_empty(root / "elsewhere")) {
    return 3;
  }
  std::filesystem::remove_all(root);
  return 0;
}
