#include <libcrash_report/private/user_dirs.hpp>

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <string_view>

// libFuzzer's entry point; the name is fixed by libFuzzer.
// NOLINTNEXTLINE(readability-identifier-naming)
extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data,
                                      std::size_t size) {
  // What is tested: parse_desktop_directory() with arbitrary bytes as the
  //   content of user-dirs.dirs.
  // Success criteria: the result is empty or an absolute path without a
  //   line break or a zero byte.
  // Why it matters: the file is the user's, not the program's; whatever it
  //   holds, logs must not go to a path relative to the working directory.
  //
  // libFuzzer's interface takes unsigned bytes; the text is char.
  // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast)
  const std::string_view content(reinterpret_cast<const char*>(data), size);
  const auto directory =
      crash_report::details::parse_desktop_directory(content, "/home/ada");
  if (directory) {
    const std::string text = directory->string();
    if (!text.starts_with('/') || text.find('\n') != std::string::npos ||
        text.find('\0') != std::string::npos) {
      std::abort();
    }
  }
  return 0;
}
