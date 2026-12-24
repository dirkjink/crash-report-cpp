#include <crash_report/arguments.hpp>

#include <crash_report/crash.hpp>

#include <array>
#include <string>

int main() {
  // What is tested: crash_report_app::parse_arguments() without arguments,
  //   with a kind, with a kind and a directory, and with a wrong command
  //   line.
  // Success criteria: the default is a division by zero in the library's
  //   directory; kind and directory are taken over; an unknown kind and a
  //   third argument give nothing.
  // Why it matters: a mistyped kind must not crash the program in another
  //   way than asked for, and write a log that misleads.
  using crash_report_app::CrashKind;
  using crash_report_app::parse_arguments;
  std::string program = "crash_report";
  std::string kind = "abort";
  std::string directory = "logs";
  std::string unknown = "abor";

  const auto none = parse_arguments(std::array<char*, 1>{program.data()});
  if (!none || none->kind != CrashKind::divide_by_zero ||
      !none->directory.empty()) {
    return 1;
  }
  const auto both = parse_arguments(
      std::array<char*, 3>{program.data(), kind.data(), directory.data()});
  if (!both || both->kind != CrashKind::abort || both->directory != "logs") {
    return 2;
  }
  if (parse_arguments(std::array<char*, 2>{program.data(), unknown.data()})) {
    return 3;
  }
  if (parse_arguments(std::array<char*, 4>{program.data(), kind.data(),
                                           directory.data(), kind.data()})) {
    return 4;
  }
  return 0;
}
