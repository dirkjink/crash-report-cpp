#pragma once

#include <crash_report/crash.hpp>

#include <filesystem>
#include <optional>
#include <span>
#include <string>

namespace crash_report_app {
struct Arguments {
  CrashKind kind = CrashKind::divide_by_zero;
  // Empty: the library's default.
  std::filesystem::path directory;
};

// `[<kind> [<directory>]]` after the program name; nothing if there are more
// arguments or the kind is unknown.
std::optional<Arguments> parse_arguments(std::span<char* const> args);

std::string usage();
}  // namespace crash_report_app
