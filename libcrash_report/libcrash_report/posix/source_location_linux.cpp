#include <libcrash_report/private/source_location.hpp>
#include <libcrash_report/private/symbols.hpp>

#include <cstdint>
#include <filesystem>
#include <format>
#include <string>
#include <vector>

#include <backtrace-supported.h>
#include <backtrace.h>

// The handler may run after a crash inside malloc().
#if BACKTRACE_USES_MALLOC
#  error "libcrash_report: libbacktrace must be built to use mmap()"
#endif

namespace crash_report::details {
namespace {
struct Location {
  std::string function;
  std::string file;
  int line = 0;
  // Functions that share the instruction: more than one if it was inlined.
  int functions = 0;
};

// The callbacks are called by C code, which no exception may pass: without
// memory, the location stays unknown.
int add_function(void* data, std::uintptr_t /*address*/, const char* file,
                 int line, const char* function) noexcept {
  Location& location = *static_cast<Location*>(data);
  ++location.functions;
  // The innermost function comes first; the crash is there.
  if (location.functions > 1) {
    return 0;
  }
  try {
    location.function = function != nullptr ? function : "";
    location.file = file != nullptr ? file : "";
    location.line = line;
  } catch (...) {
    return 1;
  }
  return 0;
}

void set_symbol(void* data, std::uintptr_t /*address*/, const char* name,
                std::uintptr_t /*start*/, std::uintptr_t /*size*/) noexcept {
  try {
    *static_cast<std::string*>(data) = name != nullptr ? name : "";
  } catch (...) {
    return;
  }
}

// What libbacktrace does not find stays empty; the caller has a fallback.
void ignore_error(void* /*data*/, const char* /*message*/,
                  int /*number*/) noexcept {}

std::string find_source_location(std::uintptr_t address) {
  // libbacktrace never frees its state, so there is one. It reads the debug
  // information at the first address, not here, and only one thread writes a
  // log: no need for its support of threads.
  static backtrace_state* const state =
      backtrace_create_state(nullptr, 0, ignore_error, nullptr);
  if (state == nullptr) {
    return {};
  }
  Location location;
  backtrace_pcinfo(state, address, add_function, ignore_error, &location);
  // For a function in an unnamed namespace, GCC's debug information holds the
  // name without its scopes and parameters; the symbol has them. Of an inlined
  // function there is no symbol, only that of the function around it.
  if (location.functions <= 1) {
    std::string symbol;
    backtrace_syminfo(state, address, set_symbol, ignore_error, &symbol);
    if (!symbol.empty()) {
      location.function = symbol;
    }
  }
  if (location.function.empty()) {
    return {};
  }
  std::string result = demangle(location.function);
  if (!location.file.empty() && location.line > 0) {
    result += std::format(
        " at {}:{}", std::filesystem::path(location.file).filename().string(),
        location.line);
  }
  return result;
}
}  // namespace

std::vector<std::string> find_source_locations(
    const std::vector<std::uintptr_t>& addresses) {
  std::vector<std::string> locations;
  locations.reserve(addresses.size());
  for (const std::uintptr_t address : addresses) {
    locations.push_back(find_source_location(address));
  }
  return locations;
}
}  // namespace crash_report::details
