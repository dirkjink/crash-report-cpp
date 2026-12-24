#include <libcrash_report/private/symbols.hpp>

#include <cstddef>
#include <cstdlib>
#include <memory>
#include <string>
#include <string_view>

#include <cxxabi.h>

namespace crash_report::details {
namespace {
struct Free {
  void operator()(char* memory) const {
    // __cxa_demangle() allocates with malloc().
    // NOLINTNEXTLINE(cppcoreguidelines-no-malloc,cppcoreguidelines-owning-memory)
    std::free(memory);
  }
};
}  // namespace

std::string_view find_mangled_name(std::string_view text) {
  const std::size_t start = text.find("_Z");
  if (start == std::string_view::npos) {
    return {};
  }
  const std::string_view rest = text.substr(start);
  return rest.substr(
      0, rest.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZ"
                                "abcdefghijklmnopqrstuvwxyz0123456789_.$"));
}

std::string demangle(std::string_view text) {
  std::string result(text);
  const std::string_view name = find_mangled_name(text);
  if (name.empty()) {
    return result;
  }
  int status = 0;
  const std::unique_ptr<char, Free> readable(abi::__cxa_demangle(
      std::string(name).c_str(), nullptr, nullptr, &status));
  if (status == 0 && readable != nullptr) {
    result.replace(text.find(name), name.size(), readable.get());
  }
  return result;
}

std::string_view clean_location(std::string_view tool_output) {
  constexpr std::string_view blank = " \t\r\n";
  const std::size_t first = tool_output.find_first_not_of(blank);
  if (first == std::string_view::npos) {
    return {};
  }
  const std::string_view text = tool_output.substr(
      first, tool_output.find_last_not_of(blank) - first + 1);
  // addr2line prints "??" for a function it does not know, atos the address.
  if (text.starts_with("??") || text.starts_with("0x")) {
    return {};
  }
  return text.substr(0, text.find(" at ??:"));
}
}  // namespace crash_report::details
