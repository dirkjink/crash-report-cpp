#include <libcrash_report/private/stack_trace.hpp>

#include <cstdint>
#include <string>
#include <vector>

#include <dlfcn.h>

int main() {
  // What is tested: the lines for a function of the C library, which usually
  //   has no debug information, and for an address outside of every module.
  // Success criteria: one line for each frame, in their order, with number
  //   and address; the first names the function, the second is "??".
  // Why it matters: crashes often happen inside a system library, called
  //   with a wrong argument; its name then is the only hint in the log.
  using crash_report::details::describe_stack;
  // Not &getenv, which may be an address in the program itself.
  const void* const function = dlsym(RTLD_DEFAULT, "getenv");
  if (function == nullptr) {
    return 1;
  }
  // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast)
  const auto address = reinterpret_cast<std::uintptr_t>(function);
  const std::vector<std::string> lines =
      describe_stack({{.address = address, .interrupted = true},
                      {.address = 1, .interrupted = true}});
  if (lines.size() != 2) {
    return 2;
  }
  if (!lines[0].starts_with("[0] 0x") ||
      lines[0].find("getenv") == std::string::npos) {
    return 3;
  }
  return lines[1] == "[1] 0x0000000000000001 ??" ? 0 : 4;
}
