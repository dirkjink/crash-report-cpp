#include <libcrash_report/private/source_location.hpp>

#include <cstdint>
#include <cstdlib>
#include <source_location>
#include <string>
#include <vector>

namespace crash_report_test {
namespace {
constexpr int hidden_line = std::source_location::current().line() + 2;
// In an unnamed namespace: the program does not export it.
[[gnu::noinline]] int hidden(int value) { return std::abs(value) + 1; }
}  // namespace
}  // namespace crash_report_test

int main() {
  // What is tested: from an address to the source code with libbacktrace, for
  //   a function in an unnamed namespace and for an address without code.
  // Success criteria: the first gives the full name with scopes and
  //   parameters, the file without its directory and the line; the second
  //   gives an empty text. The order is that of the addresses.
  // Why it matters: file and line are what the reader of a crash log looks
  //   for; an unknown address must lead to the fallback, not to a wrong name.
  using crash_report::details::find_source_locations;
  int (*volatile const function)(int) = crash_report_test::hidden;
  // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast)
  const auto address = reinterpret_cast<std::uintptr_t>(function);
  const std::string expected =
      "crash_report_test::(anonymous namespace)::hidden(int) at "
      "source_location_linux.test.cpp:" +
      std::to_string(crash_report_test::hidden_line);
  if (find_source_locations({address, 1}) !=
      std::vector<std::string>{expected, ""}) {
    return 1;
  }
  return function(1) == 2 ? 0 : 2;
}
