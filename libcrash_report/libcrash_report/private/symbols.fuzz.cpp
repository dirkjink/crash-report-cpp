#include <libcrash_report/private/symbols.hpp>

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <string_view>

// libFuzzer's entry point; the name is fixed by libFuzzer.
// NOLINTNEXTLINE(readability-identifier-naming)
extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data,
                                      std::size_t size) {
  // What is tested: find_mangled_name() and clean_location() with arbitrary
  //   bytes as the output of addr2line or atos.
  // Success criteria: each result is empty or a part of the input; a mangled
  //   name starts with "_Z", a location neither with "??" nor with a blank.
  // Why it matters: the output comes from another program and is read while
  //   the program is crashing, where an overrun loses the log. demangle() is
  //   left out: it would fuzz the demangler of the C++ runtime.
  //
  // libFuzzer's interface takes unsigned bytes; the text is char.
  // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast)
  const std::string_view input(reinterpret_cast<const char*>(data), size);

  const std::string_view name = crash_report::details::find_mangled_name(input);
  if (!name.empty() &&
      (!name.starts_with("_Z") || input.find(name) == std::string_view::npos)) {
    std::abort();
  }
  const std::string_view location =
      crash_report::details::clean_location(input);
  if (!location.empty() &&
      (location.starts_with("??") || location.front() == ' ' ||
       input.find(location) == std::string_view::npos)) {
    std::abort();
  }
  return 0;
}
