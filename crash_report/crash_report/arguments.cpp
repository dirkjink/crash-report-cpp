#include <crash_report/arguments.hpp>

#include <crash_report/crash.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>
#include <span>
#include <string>
#include <string_view>

namespace crash_report_app {
namespace {
struct NamedKind {
  std::string_view name;
  CrashKind kind;
};
constexpr std::array<NamedKind, 6> kinds{
    {{.name = "divide-by-zero", .kind = CrashKind::divide_by_zero},
     {.name = "access-violation", .kind = CrashKind::access_violation},
     {.name = "stack-overflow", .kind = CrashKind::stack_overflow},
     {.name = "uncaught-exception", .kind = CrashKind::uncaught_exception},
     {.name = "out-of-bounds", .kind = CrashKind::out_of_bounds},
     {.name = "abort", .kind = CrashKind::abort}}};
}  // namespace

std::optional<Arguments> parse_arguments(std::span<char* const> args) {
  constexpr std::size_t most_arguments = 3;
  if (args.size() > most_arguments) {
    return std::nullopt;
  }
  Arguments arguments;
  if (args.size() > 1) {
    const auto* const found =
        std::ranges::find(kinds, std::string_view(args[1]), &NamedKind::name);
    if (found == kinds.end()) {
      return std::nullopt;
    }
    arguments.kind = found->kind;
  }
  if (args.size() > 2) {
    arguments.directory = args[2];
  }
  return arguments;
}

std::string usage() {
  std::string text =
      "usage: crash_report [<kind> [<directory>]]\n"
      "Crashes and writes a log file to <directory>. <kind> is one of:\n";
  for (const NamedKind& kind : kinds) {
    text.append("  ").append(kind.name).append("\n");
  }
  return text;
}
}  // namespace crash_report_app
