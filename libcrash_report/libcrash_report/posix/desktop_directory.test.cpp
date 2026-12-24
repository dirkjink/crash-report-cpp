#include <libcrash_report/private/platform.hpp>

#include <filesystem>
#include <fstream>
#include <stdexcept>

// setenv() and unsetenv() are POSIX: <cstdlib> does not promise them.
#include <stdlib.h>  // NOLINT(modernize-deprecated-headers)

namespace {
void write_config(const std::filesystem::path& directory,
                  const char* assignment) {
  std::filesystem::create_directories(directory);
  std::ofstream(directory / "user-dirs.dirs") << assignment << '\n';
}

bool throws_without_home() {
  try {
    static_cast<void>(crash_report::details::desktop_directory());
  } catch (const std::runtime_error&) {
    return true;
  }
  return false;
}
}  // namespace

// The exception of a file system that fails ends the test, as it should.
// NOLINTNEXTLINE(bugprone-exception-escape)
int main() {
  // What is tested: where the desktop directory comes from: HOME, the file
  //   user-dirs.dirs in ~/.config, and the one in XDG_CONFIG_HOME.
  // Success criteria: <HOME>/Desktop without a file; the directory of the
  //   file in ~/.config, also with an empty XDG_CONFIG_HOME; that of the file
  //   in XDG_CONFIG_HOME if it is set; std::runtime_error with HOME empty or
  //   not set.
  // Why it matters: logs go there if the program names no directory. In the
  //   wrong place nobody finds them, and without HOME they would end up in
  //   the root directory.
  using crash_report::details::desktop_directory;
  const std::filesystem::path home =
      std::filesystem::current_path() / "desktop_directory.test-home";
  std::filesystem::remove_all(home);
  if (setenv("HOME", home.c_str(), 1) != 0 ||
      unsetenv("XDG_CONFIG_HOME") != 0) {
    return 1;
  }
  if (desktop_directory() != home / "Desktop") {
    return 2;
  }
  write_config(home / ".config", "XDG_DESKTOP_DIR=\"$HOME/Schreibtisch\"");
  if (desktop_directory() != home / "Schreibtisch") {
    return 3;
  }
  if (setenv("XDG_CONFIG_HOME", "", 1) != 0 ||
      desktop_directory() != home / "Schreibtisch") {
    return 4;
  }
  const std::filesystem::path config = home / "other-config";
  write_config(config, "XDG_DESKTOP_DIR=\"$HOME/Bureau\"");
  if (setenv("XDG_CONFIG_HOME", config.c_str(), 1) != 0 ||
      desktop_directory() != home / "Bureau") {
    return 5;
  }
  std::filesystem::remove_all(home);
  if (setenv("HOME", "", 1) != 0 || !throws_without_home()) {
    return 6;
  }
  if (unsetenv("HOME") != 0 || !throws_without_home()) {
    return 7;
  }
  return 0;
}
