#include <crash_report/arguments.hpp>
#include <crash_report/crash.hpp>

#include <libcrash_report/libcrash_report.hpp>
#include <libcrash_report/version.hpp>

#include <cstddef>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <iostream>
#include <span>

namespace {
void show_result(const std::filesystem::path& log_file, bool success) {
  if (success) {
    std::cerr << "Sorry, crash_report has crashed. A log file was written to:\n"
              << log_file.string() << '\n';
  } else {
    std::cerr << "Sorry, crash_report has crashed and could not write a log "
                 "file to:\n"
              << log_file.string() << '\n';
  }
}
}  // namespace

// Crashes in the way the first argument names, to show the log the library
// writes. Exit code 1 is that of the crash, 2 a wrong command line, 3 any
// other failure.
int main(int argc, char** argv) {
  constexpr int exit_usage = 2;
  constexpr int exit_failure = 3;
  try {
    const std::span<char* const> args(argv, static_cast<std::size_t>(argc));
    const auto arguments = crash_report_app::parse_arguments(args);
    if (!arguments) {
      std::cerr << crash_report_app::usage();
      return exit_usage;
    }
    crash_report::set_signal_handler(
        {.name = "crash_report", .version = LIBCRASH_REPORT_VERSION_STR},
        arguments->directory, show_result);
    crash_report_app::crash(arguments->kind);
  } catch (const std::exception& error) {
    std::cerr << "crash_report: " << error.what() << '\n';
    return exit_failure;
  }
  std::cerr << "crash_report: this crash does not happen on this platform\n";
  return exit_failure;
}
